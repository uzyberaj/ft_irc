/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Cap.cpp                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 14:02:45 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:48:27 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"
#include "Utils.hpp"

// Ulysse — CAP <sous-commande> [...]

/*
** CAP sert à négocier des extensions IRCv3. irssi l'envoie en tout premier
** ("CAP LS 302") et attend une réponse avant PASS / NICK / USER.
** Le sujet n'en demande aucune : on annonce une liste vide, puis on refuse
** toute demande. irssi envoie alors CAP END et poursuit l'enregistrement.
** CAP est autorisé avant l'enregistrement (voir handleLine), donc pas de 451.
*/
void	cmdCap(Server& server, Client& client, const Message& msg)
{
	std::string	sub;

	if (msg.params.empty())
		return;
	sub = ircLower(msg.params[0]);
	if (sub == "ls" || sub == "list")
		server.sendTo(client, ":" + server.getName() + " CAP * LS :");
	else if (sub == "req")
	{
		std::string	requested;

		if (msg.params.size() > 1)
			requested = msg.params[1];
		server.sendTo(client, ":" + server.getName() + " CAP * NAK :" + requested);
	}
}
