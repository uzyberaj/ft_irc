/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Join.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fio <fio@student.42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:37 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/18 11:41:20 by fio              ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include <string>
#include <vector>

// Andrea — JOIN <canal>{,<canal>} [<clé>{,<clé>}]

// Découpe "a,b,c" en ["a", "b", "c"]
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

// Nom valide : commence par # ou &, 50 caractères max, sans espace, virgule ni ^G
static bool	isValidChannelName(const std::string& name)
{
	if (name.empty() || name.size() > 50)
		return false;
	if (name[0] != '#' && name[0] != '&')
		return false;
	for (size_t i = 0; i < name.size(); ++i)
	{
		if (name[i] == ' ' || name[i] == ',' || name[i] == 7)
			return false;
	}
	return true;
}

// Vérifie +i, +k et +l. Renvoie false et envoie l'erreur si le client ne peut pas entrer
static bool	canJoin(Server& server, Client& client, Channel& chan, const std::string& key)
{
	if (chan.isInviteOnly() && !chan.isInvited(&client))
	{
		server.sendNumeric(client, "473", chan.getName() + " :Cannot join channel (+i)");
		return false;
	}
	if (chan.hasKey() && key != chan.getKey())
	{
		server.sendNumeric(client, "475", chan.getName() + " :Cannot join channel (+k)");
		return false;
	}
	if (chan.hasLimit() && chan.size() >= chan.getLimit())
	{
		server.sendNumeric(client, "471", chan.getName() + " :Cannot join channel (+l)");
		return false;
	}
	return true;
}

// Topic (s'il y en a un) puis liste des membres
static void	sendWelcome(Server& server, Client& client, Channel& chan)
{
	if (!chan.getTopic().empty())
		server.sendNumeric(client, "332", chan.getName() + " :" + chan.getTopic());
	server.sendNumeric(client, "353", "= " + chan.getName() + " :" + chan.getNamesList());
	server.sendNumeric(client, "366", chan.getName() + " :End of /NAMES list");
}

void	cmdJoin(Server& server, Client& client, const Message& msg)
{
	if (msg.params.empty() || msg.params[0].empty())
	{
		server.sendNumeric(client, "461", msg.command + " :Not enough parameters");
		return ;
	}

	std::vector<std::string>	names = splitComma(msg.params[0]);
	std::vector<std::string>	keys;
	if (msg.params.size() > 1)
		keys = splitComma(msg.params[1]);

	for (size_t i = 0; i < names.size(); ++i)
	{
		const std::string&	name = names[i];
		std::string			key = (i < keys.size()) ? keys[i] : "";

		if (!isValidChannelName(name))
		{
			server.sendNumeric(client, "476", name + " :Bad Channel Mask");
			continue ;
		}

		Channel*	chan = server.findChannel(name);
		if (chan && chan->isMember(&client))
			continue ;

		if (!chan)
		{
			chan = &server.createChannel(name);
			chan->addMember(&client);
			chan->addOperator(&client);
		}
		else
		{
			if (!canJoin(server, client, *chan, key))
				continue ;
			chan->addMember(&client);
			chan->removeInvite(&client);
		}

		server.sendToChannel(*chan, ":" + client.getPrefix() + " JOIN " + chan->getName(), NULL);
		sendWelcome(server, client, *chan);
	}
}