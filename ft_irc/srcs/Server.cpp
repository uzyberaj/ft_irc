/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 14:01:48 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:47:59 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <utility>
#include <set>
#include <stdexcept>
#include <iostream>
#include <cstring>

#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "Server.hpp"
#include "Commands.hpp"
#include "Utils.hpp"

// Ulysse

/*
** Taille du buffer de lecture pour un recv().
** 512 octets = longueur maximale d'un message IRC (RFC 1459), \r\n compris.
** Un message plus long arrive simplement en plusieurs recv() et il est
** réassemblé dans le buffer d'entrée du client.
*/
static const size_t	READ_BUFFER_SIZE = 512;

/*
** Drapeau levé par le handler de signal. Il est `volatile sig_atomic_t` car c'est
** le seul type qu'un handler peut modifier sans comportement indéfini.
*/
volatile std::sig_atomic_t	Server::_stopRequested = 0;

/* ===================================================================== */
/*                       Construction / destruction                      */
/* ===================================================================== */

/*
** Le constructeur prépare tout ce qui peut échouer avant d'entrer dans la boucle :
** si le port est déjà pris par exemple, setupListener() lance une exception
** que main() attrape pour afficher l'erreur.
*/
Server::Server(int port, const std::string& password)
	: _listenFd(-1), _password(password), _name("ircserv")
{
	setupSignals();
	setupListener(port);
}

/*
** Ferme tous les sockets encore ouverts. Les Client et Channel sont stockés par
** valeur dans des std::map : ils sont détruits automatiquement, il n'y a aucun
** delete à faire, donc pas de fuite possible ici.
*/
Server::~Server()
{
	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it)
		close(it->first);
	if (_listenFd >= 0)
		close(_listenFd);
}

/* ===================================================================== */
/*                               Signaux                                 */
/* ===================================================================== */

/*
** Le handler ne fait QUE lever le drapeau : on n'a pas le droit d'appeler
** des fonctions non async-signal-safe ici (pas de cout, pas d'allocation...).
** La boucle de run() voit le drapeau et sort proprement, ce qui permet au
** destructeur de tout fermer (aucune fuite à la fin pour valgrind).
*/
void	Server::handleSignal(int signum)
{
	(void)signum;
	_stopRequested = 1;
}

/*
** - SIGINT (Ctrl+C) et SIGQUIT (Ctrl+\) : arrêt propre du serveur.
** - SIGPIPE : ignoré. Sans ça, un send() vers un client qui vient de se
**   déconnecter tuerait le serveur entier (et la grille met 0 en cas d'arrêt
**   inattendu). Avec SIG_IGN, send() renvoie simplement -1 et on déconnecte
**   ce client. On n'utilise pas MSG_NOSIGNAL car il n'existe pas sur macOS.
*/
void	Server::setupSignals()
{
	std::signal(SIGINT, Server::handleSignal);
	std::signal(SIGQUIT, Server::handleSignal);
	std::signal(SIGPIPE, SIG_IGN);
}

/* ===================================================================== */
/*                          Socket d'écoute                              */
/* ===================================================================== */

/*
** Crée le socket TCP d'écoute :
**  1. socket()      : socket IPv4 TCP
**  2. setsockopt()  : SO_REUSEADDR, pour pouvoir relancer le serveur tout de
**                     suite sur le même port sans attendre le TIME_WAIT
**  3. fcntl()       : non bloquant, juste après socket(). Sans ça, un
**                     accept() sans client en attente figerait le serveur.
**                     Forme imposée : fcntl(fd, F_SETFL, O_NONBLOCK).
**                     L'autre appel est dans acceptClient(), même forme.
**                     Il n'y en a pas d'autre dans le projet.
**  4. bind()        : sur INADDR_ANY = toutes les interfaces réseau (grille)
**  5. listen()      : prêt à accepter des connexions
** Le fd est ensuite ajouté à _pollFds : c'est poll() qui nous dira quand un
** nouveau client attend d'être accepté.
** En cas d'échec, on ferme le fd avant de lancer l'exception : le destructeur
** n'est pas appelé quand un constructeur échoue.
*/
void	Server::setupListener(int port)
{
	_listenFd = socket(AF_INET, SOCK_STREAM, 0);
	if (_listenFd < 0)
		throw std::runtime_error("socket() failed");

	int	reuse = 1;
	if (setsockopt(_listenFd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0
		|| fcntl(_listenFd, F_SETFL, O_NONBLOCK) < 0)
	{
		close(_listenFd);
		_listenFd = -1;
		throw std::runtime_error("cannot configure the listening socket");
	}

	struct sockaddr_in	addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(static_cast<unsigned short>(port));

	if (bind(_listenFd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0
		|| listen(_listenFd, SOMAXCONN) < 0)
	{
		close(_listenFd);
		_listenFd = -1;
		throw std::runtime_error("cannot listen on this port (already in use?)");
	}

	struct pollfd	pfd;
	pfd.fd = _listenFd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollFds.push_back(pfd);
}

/* ===================================================================== */
/*                           Boucle principale                           */
/* ===================================================================== */

/*
** Le seul poll() de tout le projet. Pas de select, pas d'epoll.
** La boucle l'appelle à chaque tour, et cet appel surveille tout le monde
** en même temps : le socket d'écoute, et un socket par client.
** Il s'endort (timeout -1) et ne revient que lorsqu'au moins un socket
** est prêt. revents est sa réponse : 0 veut dire qu'on ne touche pas ce fd.
**
** Chaque tour :
**  1. met à jour les événements (POLLOUT seulement s'il y a quelque chose
**     à envoyer, sinon poll() reviendrait en boucle) ;
**  2. poll() ;
**  3. pour chaque fd prêt, une seule opération, toujours après ce poll() :
**     accept, recv ou send ;
**  4. ferme les clients marqués dont le buffer de sortie est vide.
**
** On ne lit jamais errno après accept, recv ou send. La décision se fait
** sur la valeur renvoyée. On ne relance pas l'appel si ce serait EAGAIN.
**
** On mémorise la taille de _pollFds avant de parcourir : acceptClient() ajoute
** des entrées pendant le parcours, et les nouveaux clients n'ont de toute façon
** pas d'événement à traiter avant le prochain poll().
** Aucun close() pendant le parcours : on ne fait que marquer, et
** closeFinishedClients() nettoie à la fin. Les indices restent donc valides.
*/
void	Server::run()
{
	std::cout << "ircserv: listening on all interfaces" << std::endl;

	while (!_stopRequested)
	{
		updatePollEvents();

		int	ready = poll(&_pollFds[0], _pollFds.size(), -1);
		if (ready < 0)
		{
			// poll() interrompu par Ctrl+C : on sort normalement
			if (_stopRequested)
				break;
			throw std::runtime_error("poll() failed");
		}

		const size_t	count = _pollFds.size();
		for (size_t i = 0; i < count; ++i)
		{
			const int	fd = _pollFds[i].fd;
			const short	revents = _pollFds[i].revents;

			// 0 : poll() n'a rien signalé, on ne lit ni n'écrit sur ce socket
			if (revents == 0)
				continue;

			if (fd == _listenFd)
			{
				// socket d'écoute lisible : le seul accept() du projet
				if (revents & POLLIN)
					acceptClient();
				continue;
			}

			std::map<int, Client>::iterator	it = _clients.find(fd);
			if (it == _clients.end())
				continue;
			Client&	client = it->second;

			// Socket en erreur ou invalide : inutile d'essayer de lire ou d'écrire
			if (revents & (POLLERR | POLLNVAL))
			{
				connectionLost(client);
				continue;
			}
			// POLLHUP arrive souvent avec POLLIN : on lit d'abord, et c'est le
			// recv() qui renverra 0 et détectera la fermeture.
			// Client lisible : le seul recv() du projet.
			if (revents & (POLLIN | POLLHUP))
				readFrom(client);
			// POLLOUT : le seul send() du projet, et seulement si une ligne attend
			if ((revents & POLLOUT) && client.hasPendingOutput())
				writeTo(client);
		}
		closeFinishedClients();
	}
	std::cout << "\nircserv: shutting down" << std::endl;
}

/*
** Avant chaque poll() : on surveille toujours la lecture, et l'écriture
** seulement si le client a des données en attente.
** C'est ce qui rend sendTo() si simple : il remplit le buffer, et le client
** est automatiquement surveillé en écriture au tour suivant.
** Un client figé (^Z) qui ne lit plus garde POLLOUT activé, mais poll() ne
** le signale pas prêt tant que son socket est plein : rien ne bloque.
*/
void	Server::updatePollEvents()
{
	for (size_t i = 0; i < _pollFds.size(); ++i)
	{
		if (_pollFds[i].fd == _listenFd)
			continue;
		std::map<int, Client>::iterator	it = _clients.find(_pollFds[i].fd);
		_pollFds[i].events = POLLIN;
		if (it != _clients.end() && it->second.hasPendingOutput())
			_pollFds[i].events |= POLLOUT;
		_pollFds[i].revents = 0;
	}
}

/* ===================================================================== */
/*                     Accept / lecture / écriture                       */
/* ===================================================================== */

/*
** Le seul accept() du projet. Appelé uniquement parce que poll() a dit
** que le socket d'écoute était prêt (POLLIN).
** S'il échoue, on return : on ne regarde pas errno, on ne réessaie pas.
** Le fcntl juste après est le second et dernier du projet, même forme
** que sur le socket d'écoute : fcntl(fd, F_SETFL, O_NONBLOCK).
** inet_ntoa() donne l'IP du client, utilisée comme "host" dans le préfixe
** nick!user@host des messages relayés.
*/
void	Server::acceptClient()
{
	struct sockaddr_in	addr;
	socklen_t			len = sizeof(addr);

	int	fd = accept(_listenFd, reinterpret_cast<struct sockaddr*>(&addr), &len);
	if (fd < 0)
		return;
	if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
	{
		close(fd);
		return;
	}

	// insert() et non operator[] : Client n'a pas de constructeur par défaut
	_clients.insert(std::make_pair(fd, Client(fd, inet_ntoa(addr.sin_addr))));

	struct pollfd	pfd;
	pfd.fd = fd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollFds.push_back(pfd);
}

/*
** Le seul recv() du projet, un par tour. poll() a déjà dit que ce client
** était lisible : on ne relit pas dans la foulée.
**  - recv() == 0 : le client a raccroché.
**  - recv() == -1 : l'appel a échoué. On ne lit pas errno, donc on ne
**    refait pas un recv() dans le cas EAGAIN : la connexion est perdue.
**  - sinon on ajoute les octets au buffer d'entrée, puis on traite chaque
**    ligne COMPLÈTE. Une commande partielle ("com" puis "man" puis "d\n",
**    le test du sujet) reste dans le buffer jusqu'à l'arrivée du '\n'.
** On arrête de traiter les lignes dès que le client est marqué à fermer
** (QUIT ou mauvais mot de passe au milieu d'un paquet de commandes).
** Une ligne IRC tient dans 512 octets, CRLF compris. S'il reste davantage
** sans '\n', on coupe ce client : son buffer ne peut pas grossir jusqu'à
** épuiser la mémoire et arrêter le serveur. Le buffer de sortie, lui, n'est
** pas plafonné : un client figé doit pouvoir tout recevoir à la reprise.
*/
void	Server::readFrom(Client& client)
{
	char	buffer[READ_BUFFER_SIZE];

	ssize_t	received = recv(client.getFd(), buffer, sizeof(buffer), 0);
	if (received <= 0)
	{
		connectionLost(client);
		return;
	}
	// Un client en cours de fermeture n'a plus le droit d'envoyer de commandes
	if (client.isClosing())
		return;

	client.appendInput(buffer, static_cast<size_t>(received));

	std::string	line;
	while (!client.isClosing() && client.extractLine(line))
		handleLine(*this, client, line);
	if (!client.isClosing() && client.pendingInputSize() > READ_BUFFER_SIZE)
		disconnect(client, "Input line too long");
}

/*
** Le seul send() du projet. Appelé seulement si poll() a mis POLLOUT.
** send() < 0 : on déconnecte, sans consulter errno.
** send() peut n'envoyer qu'une partie (socket presque plein, client lent
** ou figé avec ^Z) : on retire ce qui est parti, le reste attend le
** prochain POLLOUT. C'est ce qui fait tenir le test du flood de la grille.
*/
void	Server::writeTo(Client& client)
{
	std::string&	out = client.getOutBuf();

	ssize_t	sent = send(client.getFd(), out.data(), out.size(), 0);
	if (sent < 0)
	{
		connectionLost(client);
		return;
	}
	out.erase(0, static_cast<size_t>(sent));
}

/*
** La connexion est morte (client tué, Ctrl+C dans nc, erreur réseau) :
**  - si ce n'est pas déjà fait, on passe par disconnect() pour prévenir les
**    autres membres des canaux et retirer le client partout ;
**  - on vide son buffer de sortie, puisqu'on ne pourra plus rien lui envoyer.
** Le client est alors "à fermer et sans sortie en attente" : il sera fermé
** par closeFinishedClients() à la fin du tour.
*/
void	Server::connectionLost(Client& client)
{
	if (!client.isClosing())
		disconnect(client, "Connection lost");
	client.getOutBuf().clear();
}

/* ===================================================================== */
/*                     API pour les commandes                            */
/* ===================================================================== */

/*
** Les commandes passent par ici. Aucun send() : on range la ligne, avec
** son "\r\n", dans la file du client. L'envoi réel se fera dans writeTo(),
** au prochain tour, quand poll() dira que ce client peut recevoir.
** On n'envoie plus rien à un client en cours de fermeture : le message
** ERROR est mis en file par disconnect() juste avant le markClosing().
*/
void	Server::sendTo(Client& client, const std::string& line)
{
	if (client.isClosing())
		return;
	client.queueOutput(line + "\r\n");
}

/*
** Réponse numérique au format IRC :
**   ":ircserv <code> <nick> <params>"
** Le nick vaut "*" tant que le client n'en a pas encore (avant NICK).
*/
void	Server::sendNumeric(Client& client, const std::string& code, const std::string& params)
{
	std::string	line = ":" + _name + " " + code + " " + client.getTargetName();

	if (!params.empty())
		line += " " + params;
	sendTo(client, line);
}

/* Envoie la ligne à chaque membre du canal, sauf `except` (l'émetteur d'un PRIVMSG par ex.). */
void	Server::sendToChannel(const Channel& channel, const std::string& line, Client* except)
{
	const std::set<Client*>&	members = channel.getMembers();

	for (std::set<Client*>::const_iterator it = members.begin(); it != members.end(); ++it)
	{
		if (*it != except)
			sendTo(**it, line);
	}
}

/*
** Envoie la ligne une seule fois à chaque client qui partage au moins un canal
** avec `client`. Utile pour NICK et QUIT : si Alice et Bob sont ensemble dans
** 3 canaux, Bob ne doit recevoir le message qu'une fois.
** On rassemble donc les destinataires dans un std::set, qui supprime les doublons.
*/
void	Server::sendToNeighbours(Client& client, const std::string& line, bool includeSelf)
{
	std::set<Client*>	targets;

	for (std::map<std::string, Channel>::iterator it = _channels.begin(); it != _channels.end(); ++it)
	{
		if (!it->second.isMember(&client))
			continue;
		const std::set<Client*>&	members = it->second.getMembers();
		targets.insert(members.begin(), members.end());
	}

	if (includeSelf)
		targets.insert(&client);
	else
		targets.erase(&client);

	for (std::set<Client*>::iterator it = targets.begin(); it != targets.end(); ++it)
		sendTo(**it, line);
}

/*
** Seule façon de couper un client, quelle que soit la raison.
** L'ordre compte :
**  1. QUIT aux voisins tant que le client est encore dans ses canaux
**     (sinon sendToNeighbours ne trouverait plus personne) ;
**  2. retrait de tous les canaux et invitations, suppression des canaux vides,
**     pour qu'aucun Channel ne garde un pointeur vers un client fermé ;
**  3. ERROR au client, puis markClosing().
** Le close() n'est PAS fait ici : le Client& reste valide jusqu'à la fin de
** la commande qui a appelé disconnect(), et la boucle ferme le fd une fois
** le message ERROR envoyé.
** Appeler disconnect() deux fois sur le même client ne fait rien.
*/
void	Server::disconnect(Client& client, const std::string& reason)
{
	if (client.isClosing())
		return;

	if (client.isRegistered())
		sendToNeighbours(client, ":" + client.getPrefix() + " QUIT :" + reason, false);
	removeFromAllChannels(client);
	sendTo(client, "ERROR :Closing Link: " + client.getHost() + " (" + reason + ")");
	client.markClosing();
}

/*
** Recherche insensible à la casse ("Alice" et "alice" sont le même nick).
** Les clients en cours de fermeture sont ignorés : on ne doit plus pouvoir
** leur envoyer de PRIVMSG ni les inviter.
*/
Client*	Server::findClientByNick(const std::string& nick)
{
	const std::string	wanted = ircLower(nick);

	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it)
	{
		Client&	client = it->second;
		if (!client.isClosing() && !client.getNick().empty() && ircLower(client.getNick()) == wanted)
			return &client;
	}
	return NULL;
}

/* La clé de _channels est le nom en minuscules : "#Salon" et "#salon" sont le même canal. */
Channel*	Server::findChannel(const std::string& name)
{
	std::map<std::string, Channel>::iterator	it = _channels.find(ircLower(name));

	if (it == _channels.end())
		return NULL;
	return &it->second;
}

/* Renvoie le canal existant, ou le crée en gardant le nom tel qu'il a été tapé pour l'affichage. */
Channel&	Server::createChannel(const std::string& name)
{
	std::string									key = ircLower(name);
	std::map<std::string, Channel>::iterator	it = _channels.find(key);

	if (it == _channels.end())
		it = _channels.insert(std::make_pair(key, Channel(name))).first;
	return it->second;
}

/*
** Supprime le canal s'il n'a plus de membre. Attention : après cet appel,
** tout Channel* ou Channel& vers ce canal est invalide.
*/
void	Server::removeChannelIfEmpty(const std::string& name)
{
	std::map<std::string, Channel>::iterator	it = _channels.find(ircLower(name));

	if (it != _channels.end() && it->second.empty())
		_channels.erase(it);
}

const std::string&	Server::getPassword() const
{
	return _password;
}

const std::string&	Server::getName() const
{
	return _name;
}

/* ===================================================================== */
/*                               Nettoyage                               */
/* ===================================================================== */

/*
** Retire le client de tous les canaux (membre, opérateur, invité) et supprime
** les canaux devenus vides.
** Pendant un parcours de std::map, erase(it) invalide `it` : on avance donc
** l'itérateur AVANT d'effacer (it++ renvoie l'ancienne position).
*/
void	Server::removeFromAllChannels(Client& client)
{
	std::map<std::string, Channel>::iterator	it = _channels.begin();

	while (it != _channels.end())
	{
		it->second.removeMember(&client);
		it->second.removeInvite(&client);
		if (it->second.empty())
			_channels.erase(it++);
		else
			++it;
	}
}

/*
** Fin de chaque tour : ferme les clients marqués à fermer dont tout le buffer
** de sortie est parti (pour qu'ils reçoivent bien leur message ERROR).
** On collecte d'abord les fds, puis on ferme : closeClient() efface des
** entrées de _clients, ce qui invaliderait l'itérateur en plein parcours.
*/
void	Server::closeFinishedClients()
{
	std::vector<int>	toClose;

	for (std::map<int, Client>::iterator it = _clients.begin(); it != _clients.end(); ++it)
	{
		if (it->second.isClosing() && !it->second.hasPendingOutput())
			toClose.push_back(it->first);
	}
	for (size_t i = 0; i < toClose.size(); ++i)
		closeClient(toClose[i]);
}

/*
** Le SEUL close() d'un client dans tout le projet.
** Par sécurité, on retire encore le client de tous les canaux avant d'effacer
** l'objet : aucun Channel ne doit garder un pointeur vers un Client détruit.
*/
void	Server::closeClient(int fd)
{
	std::map<int, Client>::iterator	it = _clients.find(fd);
	if (it != _clients.end())
	{
		removeFromAllChannels(it->second);
		_clients.erase(it);
	}

	for (std::vector<struct pollfd>::iterator pit = _pollFds.begin(); pit != _pollFds.end(); ++pit)
	{
		if (pit->fd == fd)
		{
			_pollFds.erase(pit);
			break;
		}
	}
	close(fd);
}
