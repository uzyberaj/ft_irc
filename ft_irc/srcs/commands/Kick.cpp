/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Kick.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fio <fio@student.42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:40 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/18 17:41:24 by fio              ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include <string>

// Andrea — KICK <canal> <nick> [:<raison>]

void	cmdKick(Server& server, Client& client, const Message& msg)
{
	if (msg.params.size() < 2)
	{
		server.sendNumeric(client, "461", msg.command + " :Not enough parameters");
		return ;
	}

	Channel*	chan = server.findChannel(msg.params[0]);
	if (!chan)
	{
		server.sendNumeric(client, "403", msg.params[0] + " :No such channel");
		return ;
	}
	if (!chan->isMember(&client))
	{
		server.sendNumeric(client, "442", chan->getName() + " :You're not on that channel");
		return ;
	}
	if (!chan->isOperator(&client))
	{
		server.sendNumeric(client, "482", chan->getName() + " :You're not channel operator");
		return ;
	}

	Client*	target = server.findClientByNick(msg.params[1]);
	if (!target)
	{
		server.sendNumeric(client, "401", msg.params[1] + " :No such nick/channel");
		return ;
	}
	if (!chan->isMember(target))
	{
		server.sendNumeric(client, "441", target->getNick() + " " + chan->getName()
			+ " :They aren't on that channel");
		return ;
	}

	std::string	reason = client.getNick();
	if (msg.params.size() > 2 && !msg.params[2].empty())
		reason = msg.params[2];

	server.sendToChannel(*chan, ":" + client.getPrefix() + " KICK " + chan->getName()
		+ " " + target->getNick() + " :" + reason, NULL);

	std::string	chanName = chan->getName();
	chan->removeMember(target);
	server.removeChannelIfEmpty(chanName);
}