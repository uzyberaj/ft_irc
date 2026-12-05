/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 14:02:18 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:49:43 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Client.hpp"

// Ulysse

/*
** Un client vient d'être accepté : pas encore de nick, pas de mot de passe
** validé, pas enregistré. `host` est son adresse IP (donnée par accept()).
*/
Client::Client(int fd, const std::string& host)
	: _fd(fd), _host(host), _passed(false), _registered(false), _closing(false)
{
}

/*
** Ne ferme PAS le fd : Client est copié dans la std::map du serveur, et une
** copie détruite fermerait le socket du vrai client. Seul Server::closeClient()
** fait close().
*/
Client::~Client()
{
}

/* ===================================================================== */
/*                           Identité                                    */
/* ===================================================================== */

int					Client::getFd() const				{ return _fd; }
const std::string&	Client::getHost() const				{ return _host; }
const std::string&	Client::getNick() const				{ return _nick; }
const std::string&	Client::getUser() const				{ return _user; }
const std::string&	Client::getRealname() const			{ return _realname; }
void				Client::setNick(const std::string& nick)			{ _nick = nick; }
void				Client::setUser(const std::string& user)			{ _user = user; }
void				Client::setRealname(const std::string& realname)	{ _realname = realname; }

bool				Client::hasPassed() const			{ return _passed; }
void				Client::setPassed(bool value)		{ _passed = value; }
bool				Client::isRegistered() const		{ return _registered; }
void				Client::setRegistered(bool value)	{ _registered = value; }

/* Préfixe placé devant les messages relayés : ":alice!alice@127.0.0.1 PRIVMSG #salon :salut" */
std::string	Client::getPrefix() const
{
	return _nick + "!" + _user + "@" + _host;
}

/* Cible des réponses numériques : "*" tant que le client n'a pas de nick (convention IRC). */
std::string	Client::getTargetName() const
{
	if (_nick.empty())
		return "*";
	return _nick;
}

/* ===================================================================== */
/*                     Buffers (partie réseau uniquement)                */
/* ===================================================================== */

/* Ajoute les octets reçus par recv() à la fin du buffer d'entrée. */
void	Client::appendInput(const char* data, size_t len)
{
	_inBuf.append(data, len);
}

size_t	Client::pendingInputSize() const
{
	return _inBuf.size();
}

/*
** Extrait la première ligne complète du buffer d'entrée.
** Une ligne se termine par '\n'. Le '\r' qui le précède (IRC envoie "\r\n",
** comme nc -C) est retiré, mais on accepte aussi un '\n' seul (nc sans -C).
** Pas de '\n' dans le buffer = commande partielle : on renvoie false et les
** octets restent là jusqu'au prochain recv(). C'est ce qui fait passer le
** test "com^Dman^Dd" du sujet.
** Une ligne vide est renvoyée telle quelle : parseMessage() la rejettera.
*/
bool	Client::extractLine(std::string& line)
{
	std::string::size_type	pos = _inBuf.find('\n');

	if (pos == std::string::npos)
		return false;

	line = _inBuf.substr(0, pos);
	_inBuf.erase(0, pos + 1);
	if (!line.empty() && line[line.size() - 1] == '\r')
		line.erase(line.size() - 1);
	return true;
}

/* Ajoute des données à envoyer. Appelé uniquement par Server::sendTo(). */
void	Client::queueOutput(const std::string& data)
{
	_outBuf += data;
}

std::string&	Client::getOutBuf()				{ return _outBuf; }
bool			Client::hasPendingOutput() const	{ return !_outBuf.empty(); }

/* ===================================================================== */
/*                           Fermeture différée                          */
/* ===================================================================== */

bool			Client::isClosing() const			{ return _closing; }
void			Client::markClosing()				{ _closing = true; }
