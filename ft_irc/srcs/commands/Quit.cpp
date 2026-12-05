/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Quit.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 14:02:28 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:49:23 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"

// Ulysse — QUIT [:<raison>]

/*
** Le client quitte le serveur. Tout le travail est fait par disconnect() :
** QUIT relayé aux membres de ses canaux, retrait des canaux, message ERROR,
** puis fermeture par la boucle réseau.
** La raison est préfixée par "Quit: " comme sur les serveurs IRC classiques,
** pour qu'on ne puisse pas se faire passer pour une erreur du serveur.
*/
void	cmdQuit(Server& server, Client& client, const Message& msg)
{
	std::string	reason = "Client Quit";

	if (!msg.params.empty() && !msg.params[0].empty())
		reason = "Quit: " + msg.params[0];
	server.disconnect(client, reason);
}
