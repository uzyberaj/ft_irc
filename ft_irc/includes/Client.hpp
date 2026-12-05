/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:11 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:50:11 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <cstddef>

/*
** Ulysse.
** Un client connecté. Les Client vivent dans Server::_clients (std::map<int, Client>) :
** un Client* reste valide tant que le client n'est pas fermé par la boucle réseau.
**
** La classe est copiable (nécessaire pour std::map) : le destructeur NE ferme PAS le fd.
** Seule la boucle réseau fait close().
*/
class Client
{
public:
	Client(int fd, const std::string& host);
	~Client();

	int					getFd() const;
	const std::string&	getHost() const;

	const std::string&	getNick() const;		// "" tant qu'aucun NICK n'a été accepté
	const std::string&	getUser() const;
	const std::string&	getRealname() const;
	void				setNick(const std::string& nick);
	void				setUser(const std::string& user);
	void				setRealname(const std::string& realname);

	/*
	** Enregistrement : PASS correct + NICK + USER -> registered, puis envoi de 001 à 004.
	** Tant que isRegistered() est faux, seules PASS NICK USER CAP PING PONG QUIT sont acceptées
	** (les autres reçoivent 451 ERR_NOTREGISTERED).
	*/
	bool				hasPassed() const;
	void				setPassed(bool value);
	bool				isRegistered() const;
	void				setRegistered(bool value);

	std::string			getPrefix() const;		// "nick!user@host" : préfixe des messages relayés
	std::string			getTargetName() const;	// le nick, ou "*" s'il n'existe pas encore (réponses numériques)

	/*
	** Buffers : RÉSERVÉS à la partie réseau.
	** Dans les commandes, on n'y touche jamais : on passe par Server::sendTo().
	*/
	void				appendInput(const char* data, size_t len);
	size_t				pendingInputSize() const;		// octets reçus, encore sans '\n'
	bool				extractLine(std::string& line);	// ligne complète sans "\r\n" (accepte aussi "\n" seul)
	void				queueOutput(const std::string& data);
	std::string&		getOutBuf();
	bool				hasPendingOutput() const;

	/*
	** Fermeture différée : Server::disconnect() appelle markClosing().
	** La boucle ferme le fd une fois le buffer de sortie vidé (ou en cas d'erreur).
	** Après markClosing(), on ne traite plus aucune ligne de ce client.
	*/
	bool				isClosing() const;
	void				markClosing();

private:
	int			_fd;
	std::string	_host;
	std::string	_nick;
	std::string	_user;
	std::string	_realname;
	bool		_passed;
	bool		_registered;
	bool		_closing;
	std::string	_inBuf;
	std::string	_outBuf;
};

#endif
