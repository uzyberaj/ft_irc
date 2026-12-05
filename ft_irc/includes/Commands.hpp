/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Commands.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:14 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:50:15 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef COMMANDS_HPP
#define COMMANDS_HPP

#include <string>
#include "Message.hpp"

class Server;
class Client;

/*
** Signature commune : chaque commande est une fonction libre dans son propre fichier
** (srcs/commands/Join.cpp, etc.), ce qui évite les conflits git sur Server.cpp.
*/
typedef void	(*CommandHandler)(Server& server, Client& client, const Message& msg);

/*
** Saphir. Appelé par la boucle réseau pour CHAQUE ligne complète d'un client.
** parseMessage -> vérifie l'enregistrement (451) -> appelle le handler -> commande inconnue = 421.
** La boucle s'arrête de passer des lignes dès que client.isClosing() est vrai.
*/
void	handleLine(Server& server, Client& client, const std::string& line);

/* ----- Ulysse ----- */
void	cmdCap(Server& server, Client& client, const Message& msg);		// ignoré, aucune réponse
void	cmdPing(Server& server, Client& client, const Message& msg);
void	cmdPong(Server& server, Client& client, const Message& msg);
void	cmdQuit(Server& server, Client& client, const Message& msg);		// -> server.disconnect()

/* ----- Saphir ----- */
void	cmdPass(Server& server, Client& client, const Message& msg);		// mauvais mdp : 464 puis disconnect()
void	cmdNick(Server& server, Client& client, const Message& msg);		// changement annoncé via sendToNeighbours
void	cmdUser(Server& server, Client& client, const Message& msg);
void	cmdPrivmsg(Server& server, Client& client, const Message& msg);	// vers un nick ou un canal
void	cmdTopic(Server& server, Client& client, const Message& msg);		// +t
void	cmdInvite(Server& server, Client& client, const Message& msg);	// +i

/* ----- Andrea ----- */
void	cmdJoin(Server& server, Client& client, const Message& msg);		// clé, invitation, limite, plusieurs canaux
void	cmdPart(Server& server, Client& client, const Message& msg);
void	cmdKick(Server& server, Client& client, const Message& msg);
void	cmdMode(Server& server, Client& client, const Message& msg);		// i t k o l ; sans paramètre -> 324

#endif
