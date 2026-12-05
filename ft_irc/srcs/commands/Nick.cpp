/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Nick.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ulyssezyberaj <ulyssezyberaj@student.42    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:45 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/23 22:40:53 by sbouhali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <cctype>

#include "Commands.hpp"
#include "Server.hpp"

// Saphir — NICK <nickname>

static bool	isSpecial(char c)
{
	return c == '[' || c == ']' || c == '\\' || c == '`' || c == '_'
		|| c == '^' || c == '{' || c == '|' || c == '}';
}

static bool	isValidNick(const std::string& nick)
{
	if (nick.empty() || nick.size() > 30)
		return false;
	if (!std::isalpha(static_cast<unsigned char>(nick[0])) && !isSpecial(nick[0]))
		return false;
	for (std::string::size_type i = 1; i < nick.size(); ++i)
	{
		if (!std::isalnum(static_cast<unsigned char>(nick[i]))
			&& !isSpecial(nick[i]) && nick[i] != '-')
			return false;
	}
	return true;
}

void	cmdNick(Server& server, Client& client, const Message& msg)
{
	if (msg.params.empty() || msg.params[0].empty())
	{
		server.sendNumeric(client, "431", ":No nickname given");
		return;
	}

	const std::string&	nick = msg.params[0];
	Client*				owner;

	if (!isValidNick(nick))
	{
		server.sendNumeric(client, "432", nick + " :Erroneous nickname");
		return;
	}
	owner = server.findClientByNick(nick);
	if (owner != NULL && owner != &client)
	{
		server.sendNumeric(client, "433", nick + " :Nickname is already in use");
		return;
	}
	if (nick == client.getNick())
		return;
	if (client.isRegistered())
		server.sendToNeighbours(client, ":" + client.getPrefix() + " NICK " + nick, true);
	client.setNick(nick);
}
