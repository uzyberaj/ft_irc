/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 14:02:59 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:50:25 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVER_HPP
#define SERVER_HPP

#include <string>
#include <vector>
#include <map>
#include <cstddef>
#include <csignal>
#include <poll.h>

#include "Client.hpp"
#include "Channel.hpp"

/*
** Ulysse.
**
** Règles réseau (liées aux cas de 0 de la grille) :
**  - un seul poll() dans tout le projet, dans run() ;
**  - accept / recv / send uniquement sur un fd que poll() a signalé prêt ;
**  - jamais d'errno après recv / send : -1 ou 0 = on déconnecte ;
**  - fcntl uniquement sous la forme fcntl(fd, F_SETFL, O_NONBLOCK) ;
**  - écoute sur toutes les interfaces (INADDR_ANY) sur le port reçu en argument.
**
** POLLOUT : avant chaque poll(), events = POLLIN | (hasPendingOutput() ? POLLOUT : 0).
** sendTo() n'a donc qu'à remplir le buffer : POLLOUT s'active tout seul au tour suivant.
** Un client figé (^Z) voit juste son buffer grossir, le serveur ne bloque jamais.
*/
class Server
{
public:
	Server(int port, const std::string& password);
	~Server();

	void				run();	// boucle poll() ; retourne proprement sur SIGINT (pas de fuite)

	/* =============== API pour les commandes : la seule à utiliser =============== */

	/* Ajoute "\r\n" et met en file d'attente. JAMAIS de send() en dehors de la partie réseau. */
	void				sendTo(Client& client, const std::string& line);

	/*
	** ":ircserv <code> <nick ou *> <params>\r\n"
	** ex. sendNumeric(c, "461", msg.command + " :Not enough parameters");
	*/
	void				sendNumeric(Client& client, const std::string& code, const std::string& params);

	/* À tous les membres du canal, sauf `except` (NULL = tout le monde). */
	void				sendToChannel(const Channel& channel, const std::string& line, Client* except = NULL);

	/* Une seule fois à chaque client qui partage au moins un canal (pour NICK et QUIT). */
	void				sendToNeighbours(Client& client, const std::string& line, bool includeSelf);

	/*
	** SEULE façon de couper un client (QUIT, mauvais mot de passe, erreur réseau) :
	**  - QUIT envoyé aux voisins, retrait de tous les canaux (canaux vides supprimés),
	**    retrait de toutes les invitations ;
	**  - "ERROR :<reason>" envoyé au client, puis markClosing() ;
	**  - close() fait plus tard par la boucle. Le Client& reste donc valide
	**    jusqu'à la fin de la commande en cours.
	** JAMAIS de close() ailleurs.
	*/
	void				disconnect(Client& client, const std::string& reason);

	Client*				findClientByNick(const std::string& nick);	// insensible à la casse, NULL si absent
	Channel*			findChannel(const std::string& name);		// insensible à la casse, NULL si absent
	Channel&			createChannel(const std::string& name);
	void				removeChannelIfEmpty(const std::string& name);	// à appeler après PART, KICK, QUIT

	const std::string&	getPassword() const;
	const std::string&	getName() const;	// "ircserv"

private:
	Server(const Server& other);
	Server&				operator=(const Server& other);

	/* Signaux : le handler ne fait que lever ce drapeau, run() le lit à chaque tour */
	static volatile std::sig_atomic_t	_stopRequested;
	static void			handleSignal(int signum);
	static void			setupSignals();

	/* Boucle réseau */
	void				setupListener(int port);
	void				updatePollEvents();
	void				acceptClient();
	void				readFrom(Client& client);
	void				writeTo(Client& client);
	void				connectionLost(Client& client);

	/* Nettoyage */
	void				removeFromAllChannels(Client& client);
	void				closeFinishedClients();
	void				closeClient(int fd);

	int								_listenFd;
	std::string						_password;
	std::string						_name;
	std::vector<struct pollfd>		_pollFds;
	std::map<int, Client>			_clients;	// clé = fd
	std::map<std::string, Channel>	_channels;	// clé = nom en minuscules
};

#endif
