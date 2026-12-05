/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   User.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ulyssezyberaj <ulyssezyberaj@student.42    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:41:14 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/21 14:33:05 by sbouhali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Commands.hpp"
#include "Server.hpp"

// Saphir — USER <username> <mode> <unused> :<realname>

void	cmdUser(Server& server, Client& client, const Message& msg)
{
	if (client.isRegistered())
	{
		server.sendNumeric(client, "462", ":You may not reregister");
		return;
	}
	if (msg.params.size() < 4)
	{
		server.sendNumeric(client, "461", "USER :Not enough parameters");
		return;
	}
	client.setUser(msg.params[0]);
	client.setRealname(msg.params[3]);
}
