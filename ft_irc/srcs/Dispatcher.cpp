/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Dispatcher.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ulyssezyberaj <ulyssezyberaj@student.42    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:41:23 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/23 22:38:09 by sbouhali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <map>

#include "Commands.hpp"
#include "Server.hpp"

// Saphir

typedef std::map<std::string, CommandHandler>	HandlerMap;

static HandlerMap	buildHandlers()
{
	HandlerMap	handlers;

	handlers["CAP"] = &cmdCap;
	handlers["PING"] = &cmdPing;
	handlers["PONG"] = &cmdPong;
	handlers["QUIT"] = &cmdQuit;
	handlers["PASS"] = &cmdPass;
	handlers["NICK"] = &cmdNick;
	handlers["USER"] = &cmdUser;
	handlers["PRIVMSG"] = &cmdPrivmsg;
	handlers["TOPIC"] = &cmdTopic;
	handlers["INVITE"] = &cmdInvite;
	handlers["JOIN"] = &cmdJoin;
	handlers["PART"] = &cmdPart;
	handlers["KICK"] = &cmdKick;
	handlers["MODE"] = &cmdMode;
	return handlers;
}

static bool	isAllowedBeforeRegistration(const std::string& command)
{
	return command == "PASS" || command == "NICK" || command == "USER"
		|| command == "CAP" || command == "PING" || command == "PONG"
		|| command == "QUIT";
}

static void	tryRegister(Server& server, Client& client, const std::string& command)
{
	if (client.getNick().empty() || client.getUser().empty())
		return;
	if (!client.hasPassed())
	{
		if (command == "NICK" || command == "USER")
			server.sendNumeric(client, "464", ":Password required");
		return;
	}
	client.setRegistered(true);
	server.sendNumeric(client, "001", ":Welcome to the Internet Relay Network " + client.getPrefix());
	server.sendNumeric(client, "002", ":Your host is " + server.getName() + ", running version 1.0");
	server.sendNumeric(client, "003", ":This server was created " __DATE__ " at " __TIME__);
	server.sendNumeric(client, "004", server.getName() + " 1.0 o itkol");
}

void	handleLine(Server& server, Client& client, const std::string& line)
{
	static const HandlerMap		handlers = buildHandlers();
	HandlerMap::const_iterator	it;
	Message						msg;

	if (!parseMessage(line, msg))
		return;
	if (!client.isRegistered() && !isAllowedBeforeRegistration(msg.command))
	{
		server.sendNumeric(client, "451", ":You have not registered");
		return;
	}
	// irssi demande WHO après chaque JOIN pour remplir le salon.
	// On n'a pas la liste détaillée : on ferme la requête, sinon il affiche 421.
	if (msg.command == "WHO")
	{
		std::string	target = msg.params.empty() ? "*" : msg.params[0];

		server.sendNumeric(client, "315", target + " :End of WHO list");
		return;
	}
	if (msg.command == "MOTD")
	{
		server.sendNumeric(client, "422", ":MOTD File is missing");
		return;
	}
	it = handlers.find(msg.command);
	if (it == handlers.end())
	{
		server.sendNumeric(client, "421", msg.command + " :Unknown command");
		return;
	}
	it->second(server, client, msg);
	if (!client.isRegistered() && !client.isClosing())
		tryRegister(server, client, msg.command);
}
