/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Mode.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: anfiorit <anfiorit@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:42 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/26 16:50:44 by anfiorit         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include <string>
#include <cstdlib>

// Andrea — MODE <canal> [<+/-modes> [<params>...]]

// Ajoute une lettre à la ligne de réponse, en ne remettant le + ou le -
// que quand il change. Ex. : +i, +t, -k donne "+it-k"
static void	addMode(std::string& modes, char& lastSign, char sign, char letter)
{
	if (sign != lastSign)
	{
		modes += sign;
		lastSign = sign;
	}
	modes += letter;
}

// Vrai si str est un nombre entier positif raisonnable (1 à 999999999)
static bool	isValidLimit(const std::string& str)
{
	if (str.empty() || str.size() > 9)
		return false;
	for (size_t i = 0; i < str.size(); ++i)
	{
		if (str[i] < '0' || str[i] > '9')
			return false;
	}
	return std::atoi(str.c_str()) > 0;
}

static std::string	modeStringFor(const Channel& chan, bool showKey)
{
	std::string	modes = chan.getModeString();

	if (showKey || !chan.hasKey())
		return modes;

	// "+ikl secret 10" : la clé est toujours le 1er paramètre, juste après le 1er espace
	size_t	keyPos = modes.find(' ') + 1;
	modes.replace(keyPos, chan.getKey().size(), "*");
	return modes;
}

void	cmdMode(Server& server, Client& client, const Message& msg)
{
	if (msg.params.empty())
	{
		server.sendNumeric(client, "461", msg.command + " :Not enough parameters");
		return ;
	}

	// MODE <nick> ... : mode utilisateur, pas demandé par le sujet -> on ignore
	const std::string&	target = msg.params[0];
	if (target.empty() || (target[0] != '#' && target[0] != '&'))
		return ;

	Channel*	chan = server.findChannel(target);
	if (!chan)
	{
		server.sendNumeric(client, "403", target + " :No such channel");
		return ;
	}

	// MODE #canal : on demande juste les modes actuels
	if (msg.params.size() == 1)
	{
		if (!chan->isMember(&client))
		{
			server.sendNumeric(client, "442", chan->getName() + " :You're not on that channel");
			return ;
		}
		server.sendNumeric(client, "324", chan->getName() + " "
			+ modeStringFor(*chan, chan->isOperator(&client)));
		return ;
	}
	// MODE #canal b : irssi demande la liste des bans, on n'en a pas
	if (msg.params[1] == "b" || msg.params[1] == "+b")
	{
		server.sendNumeric(client, "368", chan->getName() + " :End of channel ban list");
		return ;
	}

	if (!chan->isOperator(&client))
	{
		server.sendNumeric(client, "482", chan->getName() + " :You're not channel operator");
		return ;
	}

	const std::string&	letters = msg.params[1];
	size_t				argIndex = 2;		// prochain paramètre à consommer (clé, limite, nick)
	char				sign = '+';
	char				lastSign = 0;
	std::string			appliedModes;		// ce qu'on annonce au canal, ex. "+kl-i"
	std::string			appliedParams;		// ex. " secret 10"

	for (size_t i = 0; i < letters.size(); ++i)
	{
		char	c = letters[i];

		if (c == '+' || c == '-')
			sign = c;
		else if (c == 'i')
		{
			chan->setInviteOnly(sign == '+');
			addMode(appliedModes, lastSign, sign, c);
		}
		else if (c == 't')
		{
			chan->setTopicRestricted(sign == '+');
			addMode(appliedModes, lastSign, sign, c);
		}
		else if (c == 'k')
		{
			if (sign == '+')
			{
				if (argIndex >= msg.params.size() || msg.params[argIndex].empty())
				{
					server.sendNumeric(client, "461", msg.command + " :Not enough parameters");
					continue ;
				}
				chan->setKey(msg.params[argIndex]);
				appliedParams += " " + msg.params[argIndex];
				++argIndex;
			}
			else
			{
				chan->setKey("");
				if (argIndex < msg.params.size())	// "-k <clé>" : on saute la clé
					++argIndex;
			}
			addMode(appliedModes, lastSign, sign, c);
		}
		else if (c == 'l')
		{
			if (sign == '+')
			{
				if (argIndex >= msg.params.size())
				{
					server.sendNumeric(client, "461", msg.command + " :Not enough parameters");
					continue ;
				}
				std::string	limit = msg.params[argIndex++];
				if (!isValidLimit(limit))
					continue ;
				chan->setLimit(std::atoi(limit.c_str()));
				appliedParams += " " + limit;
			}
			else
				chan->setLimit(0);
			addMode(appliedModes, lastSign, sign, c);
		}
		else if (c == 'o')
		{
			if (argIndex >= msg.params.size())
			{
				server.sendNumeric(client, "461", msg.command + " :Not enough parameters");
				continue ;
			}
			const std::string&	nick = msg.params[argIndex++];
			Client*				member = server.findClientByNick(nick);
			if (!member)
			{
				server.sendNumeric(client, "401", nick + " :No such nick/channel");
				continue ;
			}
			if (!chan->isMember(member))
			{
				server.sendNumeric(client, "441", member->getNick() + " " + chan->getName()
					+ " :They aren't on that channel");
				continue ;
			}
			if (sign == '+')
				chan->addOperator(member);
			else
				chan->removeOperator(member);
			addMode(appliedModes, lastSign, sign, c);
			appliedParams += " " + member->getNick();
		}
		else
			server.sendNumeric(client, "472", std::string(1, c) + " :is unknown mode char to me");
	}

	if (!appliedModes.empty())
		server.sendToChannel(*chan, ":" + client.getPrefix() + " MODE " + chan->getName()
			+ " " + appliedModes + appliedParams, NULL);
}