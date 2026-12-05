/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Topic.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:41:10 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:49:33 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"

// Saphir — TOPIC <canal> [:<topic>]

void	cmdTopic(Server& server, Client& client, const Message& msg)
{
	Channel*	channel;

	if (msg.params.empty() || msg.params[0].empty())
	{
		server.sendNumeric(client, "461", "TOPIC :Not enough parameters");
		return;
	}
	channel = server.findChannel(msg.params[0]);
	if (channel == NULL)
	{
		server.sendNumeric(client, "403", msg.params[0] + " :No such channel");
		return;
	}

	const std::string&	name = channel->getName();

	if (!channel->isMember(&client))
	{
		server.sendNumeric(client, "442", name + " :You're not on that channel");
		return;
	}
	if (msg.params.size() < 2)
	{
		if (channel->getTopic().empty())
			server.sendNumeric(client, "331", name + " :No topic is set");
		else
			server.sendNumeric(client, "332", name + " :" + channel->getTopic());
		return;
	}
	if (channel->isTopicRestricted() && !channel->isOperator(&client))
	{
		server.sendNumeric(client, "482", name + " :You're not channel operator");
		return;
	}
	channel->setTopic(msg.params[1]);
	server.sendToChannel(*channel, ":" + client.getPrefix() + " TOPIC " + name + " :" + msg.params[1]);
}
