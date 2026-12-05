/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Pass.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ulyssezyberaj <ulyssezyberaj@student.42    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:51 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/20 15:09:12 by sbouhali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"

// Saphir — PASS <password>

void	cmdPass(Server& server, Client& client, const Message& msg)
{
	if (client.isRegistered())
	{
		server.sendNumeric(client, "462", ":You may not reregister");
		return;
	}
	if (msg.params.empty() || msg.params[0].empty())
	{
		server.sendNumeric(client, "461", "PASS :Not enough parameters");
		return;
	}
	if (msg.params[0] != server.getPassword())
	{
		server.sendNumeric(client, "464", ":Password incorrect");
		server.disconnect(client, "Password incorrect");
		return;
	}
	client.setPassed(true);
}
