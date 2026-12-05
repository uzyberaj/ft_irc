/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Channel.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:08 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:50:01 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include <string>
#include <set>
#include <cstddef>

class Client;

/*
** Andrea.
** Données d'un canal uniquement : aucun envoi réseau ici.
** Pour envoyer à tout le canal : Server::sendToChannel().
**
** Les Channel vivent dans Server::_channels (clé = nom en minuscules).
** Un Channel* devient invalide après Server::removeChannelIfEmpty().
*/
class Channel
{
public:
	Channel(const std::string& name);
	~Channel();

	const std::string&			getName() const;	// nom tel que créé, ex. "#Salon"

	/* Membres */
	void						addMember(Client* client);
	void						removeMember(Client* client);	// le retire aussi des opérateurs
	bool						isMember(Client* client) const;
	const std::set<Client*>&	getMembers() const;
	size_t						size() const;
	bool						empty() const;

	/* Opérateurs : le premier qui crée le canal via JOIN devient opérateur */
	void						addOperator(Client* client);
	void						removeOperator(Client* client);
	bool						isOperator(Client* client) const;

	/* Invitations (mode +i). Une invitation est consommée au JOIN. */
	void						addInvite(Client* client);
	void						removeInvite(Client* client);
	bool						isInvited(Client* client) const;

	/* Topic */
	const std::string&			getTopic() const;
	void						setTopic(const std::string& topic);	// "" = pas de topic (331)

	/* Modes i, t, k, l (o passe par add/removeOperator) */
	bool						isInviteOnly() const;
	void						setInviteOnly(bool value);
	bool						isTopicRestricted() const;
	void						setTopicRestricted(bool value);
	bool						hasKey() const;
	const std::string&			getKey() const;
	void						setKey(const std::string& key);	// "" = retire la clé
	bool						hasLimit() const;
	size_t						getLimit() const;
	void						setLimit(size_t limit);			// 0 = retire la limite

	/* Réponses toutes prêtes */
	std::string					getModeString() const;	// ex. "+itkl secret 10" pour 324 RPL_CHANNELMODEIS
	std::string					getNamesList() const;	// ex. "@alice bob" pour 353 RPL_NAMREPLY

private:
	std::string			_name;
	std::set<Client*>	_members;
	std::set<Client*>	_operators;
	std::set<Client*>	_invited;
	std::string			_topic;
	bool				_inviteOnly;
	bool				_topicRestricted;
	std::string			_key;
	size_t				_limit;
};

#endif
