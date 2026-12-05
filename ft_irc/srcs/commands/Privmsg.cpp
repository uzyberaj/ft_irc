/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Privmsg.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ulyssezyberaj <ulyssezyberaj@student.42    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:41:01 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/22 16:14:50 by sbouhali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"

// Saphir — PRIVMSG <cible> :<texte>

static void	privmsgToChannel(Server& server, Client& client, const Message& msg)
{
	Channel*	channel = server.findChannel(msg.params[0]);
	std::string	line;

	if (channel == NULL)
	{
		server.sendNumeric(client, "403", msg.params[0] + " :No such channel");
		return;
	}
	if (!channel->isMember(&client))
	{
		server.sendNumeric(client, "404", channel->getName() + " :Cannot send to channel");
		return;
	}
	line = ":" + client.getPrefix() + " PRIVMSG " + channel->getName() + " :" + msg.params[1];
	server.sendToChannel(*channel, line, &client);
}

static void	privmsgToUser(Server& server, Client& client, const Message& msg)
{
	Client*		recipient = server.findClientByNick(msg.params[0]);
	std::string	line;

	if (recipient == NULL || !recipient->isRegistered())
	{
		server.sendNumeric(client, "401", msg.params[0] + " :No such nick/channel");
		return;
	}
	line = ":" + client.getPrefix() + " PRIVMSG " + recipient->getNick() + " :" + msg.params[1];
	server.sendTo(*recipient, line);
}

void	cmdPrivmsg(Server& server, Client& client, const Message& msg)
{
	if (msg.params.empty() || msg.params[0].empty())
	{
		server.sendNumeric(client, "411", ":No recipient given (PRIVMSG)");
		return;
	}
	if (msg.params.size() < 2 || msg.params[1].empty())
	{
		server.sendNumeric(client, "412", ":No text to send");
		return;
	}
	if (msg.params[0][0] == '#' || msg.params[0][0] == '&')
		privmsgToChannel(server, client, msg);
	else
		privmsgToUser(server, client, msg);
}
