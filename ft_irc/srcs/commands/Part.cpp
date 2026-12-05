/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Part.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fio <fio@student.42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:48 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/18 17:41:52 by fio              ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include <string>
#include <vector>

// Andrea — PART <canal>{,<canal>} [:<raison>]

// Découpe "a,b,c" en ["a", "b", "c"] (même fonction que dans Join.cpp)
static std::vector<std::string>	splitComma(const std::string& str)
{
	std::vector<std::string>	result;
	std::string					current;

	for (size_t i = 0; i < str.size(); ++i)
	{
		if (str[i] == ',')
		{
			result.push_back(current);
			current.clear();
		}
		else
			current += str[i];
	}
	result.push_back(current);
	return result;
}

void	cmdPart(Server& server, Client& client, const Message& msg)
{
	if (msg.params.empty() || msg.params[0].empty())
	{
		server.sendNumeric(client, "461", msg.command + " :Not enough parameters");
		return ;
	}

	std::vector<std::string>	names = splitComma(msg.params[0]);
	std::string					reason;
	if (msg.params.size() > 1)
		reason = msg.params[1];

	for (size_t i = 0; i < names.size(); ++i)
	{
		Channel*	chan = server.findChannel(names[i]);

		if (!chan)
		{
			server.sendNumeric(client, "403", names[i] + " :No such channel");
			continue ;
		}
		if (!chan->isMember(&client))
		{
			server.sendNumeric(client, "442", chan->getName() + " :You're not on that channel");
			continue ;
		}

		std::string	line = ":" + client.getPrefix() + " PART " + chan->getName();
		if (!reason.empty())
			line += " :" + reason;
		server.sendToChannel(*chan, line, NULL);

		std::string	chanName = chan->getName();
		chan->removeMember(&client);
		server.removeChannelIfEmpty(chanName);
	}
}