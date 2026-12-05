/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Ping.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 14:02:38 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:49:02 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"

// Ulysse — PING <token>

/*
** Le client vérifie que la connexion est vivante : on renvoie le même token.
**   "PING abc"  ->  ":ircserv PONG ircserv :abc"
** Sans paramètre : 409 ERR_NOORIGIN.
** irssi envoie des PING régulièrement : sans réponse, il finit par se
** déconnecter (timeout), donc cette commande est indispensable en correction.
*/
void	cmdPing(Server& server, Client& client, const Message& msg)
{
	if (msg.params.empty() || msg.params[0].empty())
	{
		server.sendNumeric(client, "409", ":No origin specified");
		return;
	}
	server.sendTo(client, ":" + server.getName() + " PONG " + server.getName() + " :" + msg.params[0]);
}
