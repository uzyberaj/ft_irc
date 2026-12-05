/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Channel.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fio <fio@student.42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:41:17 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/18 11:31:52 by fio              ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Channel.hpp"
#include "Client.hpp"
#include <sstream>

// Andrea

Channel::Channel(const std::string& name)
	: _name(name), _inviteOnly(false), _topicRestricted(false), _limit(0)
{
}

Channel::~Channel()
{
}

const std::string&	Channel::getName() const	{ return _name; }

/* ============================ Membres ============================ */

void	Channel::addMember(Client* client)
{
	_members.insert(client);
}

void	Channel::removeMember(Client* client)
{
	_members.erase(client);
	_operators.erase(client);
	_invited.erase(client);
}

bool	Channel::isMember(Client* client) const
{
	return _members.count(client) != 0;
}

const std::set<Client*>&	Channel::getMembers() const	{ return _members; }
size_t						Channel::size() const		{ return _members.size(); }
bool						Channel::empty() const		{ return _members.empty(); }

/* =========================== Opérateurs =========================== */

void	Channel::addOperator(Client* client)
{
	_operators.insert(client);
}

void	Channel::removeOperator(Client* client)
{
	_operators.erase(client);
}

bool	Channel::isOperator(Client* client) const
{
	return _operators.count(client) != 0;
}

/* =========================== Invitations =========================== */

void	Channel::addInvite(Client* client)
{
	_invited.insert(client);
}

void	Channel::removeInvite(Client* client)
{
	_invited.erase(client);
}

bool	Channel::isInvited(Client* client) const
{
	return _invited.count(client) != 0;
}

/* ========================= Topic et modes ========================= */

const std::string&	Channel::getTopic() const					{ return _topic; }
void				Channel::setTopic(const std::string& topic)	{ _topic = topic; }

bool				Channel::isInviteOnly() const				{ return _inviteOnly; }
void				Channel::setInviteOnly(bool value)			{ _inviteOnly = value; }
bool				Channel::isTopicRestricted() const			{ return _topicRestricted; }
void				Channel::setTopicRestricted(bool value)		{ _topicRestricted = value; }

bool				Channel::hasKey() const						{ return !_key.empty(); }
const std::string&	Channel::getKey() const						{ return _key; }
void				Channel::setKey(const std::string& key)		{ _key = key; }

bool				Channel::hasLimit() const					{ return _limit > 0; }
size_t				Channel::getLimit() const					{ return _limit; }
void				Channel::setLimit(size_t limit)				{ _limit = limit; }

/* ======================== Réponses prêtes ======================== */

std::string	Channel::getModeString() const
{
	std::string	modes = "+";
	std::string	params;

	if (_inviteOnly)
		modes += "i";
	if (_topicRestricted)
		modes += "t";
	if (hasKey())
	{
		modes += "k";
		params += " " + _key;
	}
	if (hasLimit())
	{
		std::ostringstream	oss;
		oss << _limit;
		modes += "l";
		params += " " + oss.str();
	}
	return modes + params;
}

std::string	Channel::getNamesList() const
{
		std::string	list;

	for (std::set<Client*>::const_iterator it = _members.begin(); it != _members.end(); ++it)
	{
		if (!list.empty())
			list += " ";
		if (isOperator(*it))
			list += "@";
		list += (*it)->getNick();
	}
	return list;
}
