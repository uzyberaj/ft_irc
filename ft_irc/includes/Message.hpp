/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Message.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:17 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:50:21 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MESSAGE_HPP
#define MESSAGE_HPP

#include <string>
#include <vector>

/*
** Une ligne IRC parsée, SANS le "\r\n" final.
**
**   ":nick!user@host PRIVMSG #chan :salut a tous"
**     prefix  = "nick!user@host"       (vide si absent : les clients n'en envoient pas)
**     command = "PRIVMSG"              (toujours convertie en MAJUSCULES)
**     params  = ["#chan", "salut a tous"]
**
** Le paramètre final (après " :") est le DERNIER élément de params, espaces compris.
**   "PRIVMSG bob :"  -> params = ["bob", ""]   (présent mais vide)
**   "PRIVMSG bob"    -> params = ["bob"]       (absent -> 412 ERR_NOTEXTTOSEND)
*/
struct Message
{
	std::string					prefix;
	std::string					command;
	std::vector<std::string>	params;
};

/*
** Saphir.
** Remplit `out` à partir d'une ligne déjà découpée par la partie réseau.
** Retourne false si la ligne est vide ou sans commande : on l'ignore sans répondre.
*/
bool	parseMessage(const std::string& line, Message& out);

#endif
