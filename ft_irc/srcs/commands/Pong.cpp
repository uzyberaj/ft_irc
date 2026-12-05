/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Pong.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 14:02:33 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:49:07 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"

// Ulysse — PONG <token>

/*
** Réponse d'un client à un PING du serveur. Notre serveur n'envoie pas de PING
** (pas de détection d'inactivité demandée par le sujet), donc il n'y a rien à
** faire. La commande existe quand même pour ne pas répondre 421 si un client
** en envoie une.
*/
void	cmdPong(Server& server, Client& client, const Message& msg)
{
	(void)server;
	(void)client;
	(void)msg;
}
