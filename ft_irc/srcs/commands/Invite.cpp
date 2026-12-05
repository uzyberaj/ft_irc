/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Invite.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ulyssezyberaj <ulyssezyberaj@student.42    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:35 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/23 22:31:46 by sbouhali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"

// Saphir — INVITE <nick> <canal>

void	cmdInvite(Server& server, Client& client, const Message& msg)
{
	Client*		target;
	Channel*	channel;

	if (msg.params.size() < 2 || msg.params[0].empty() || msg.params[1].empty())
	{
		server.sendNumeric(client, "461", "INVITE :Not enough parameters");
		return;
	}
	target = server.findClientByNick(msg.params[0]);
	if (target == NULL || !target->isRegistered())
	{
		server.sendNumeric(client, "401", msg.params[0] + " :No such nick/channel");
		return;
	}
	channel = server.findChannel(msg.params[1]);
	if (channel == NULL)
	{
		server.sendNumeric(client, "403", msg.params[1] + " :No such channel");
		return;
	}

	const std::string&	name = channel->getName();

	if (!channel->isMember(&client))
	{
		server.sendNumeric(client, "442", name + " :You're not on that channel");
		return;
	}
	if (channel->isMember(target))
	{
		server.sendNumeric(client, "443", target->getNick() + " " + name + " :is already on channel");
		return;
	}
	if (!channel->isOperator(&client))
	{
		server.sendNumeric(client, "482", name + " :You're not channel operator");
		return;
	}
	channel->addInvite(target);
	server.sendNumeric(client, "341", target->getNick() + " " + name);
	server.sendTo(*target, ":" + client.getPrefix() + " INVITE " + target->getNick() + " " + name);
}
