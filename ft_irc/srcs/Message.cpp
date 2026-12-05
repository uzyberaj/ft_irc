/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Message.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ulyssezyberaj <ulyssezyberaj@student.42    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:41:29 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/19 18:27:43 by sbouhali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Message.hpp"

#include <cctype>

// Saphir

static void	skipSpaces(const std::string& line, std::string::size_type& pos)
{
	while (pos < line.size() && line[pos] == ' ')
		++pos;
}

static std::string	readWord(const std::string& line, std::string::size_type& pos)
{
	std::string::size_type	start = pos;

	pos = line.find(' ', start);
	if (pos == std::string::npos)
		pos = line.size();
	return line.substr(start, pos - start);
}

static std::string	toUpper(const std::string& str)
{
	std::string	result(str);

	for (std::string::size_type i = 0; i < result.size(); ++i)
		result[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[i])));
	return result;
}

bool	parseMessage(const std::string& line, Message& out)
{
	std::string				raw(line);
	std::string::size_type	pos = 0;

	out.prefix.clear();
	out.command.clear();
	out.params.clear();
	while (!raw.empty() && (raw[raw.size() - 1] == '\r' || raw[raw.size() - 1] == '\n'))
		raw.erase(raw.size() - 1);
	skipSpaces(raw, pos);
	if (pos < raw.size() && raw[pos] == ':')
	{
		++pos;
		out.prefix = readWord(raw, pos);
		skipSpaces(raw, pos);
	}
	out.command = toUpper(readWord(raw, pos));
	if (out.command.empty())
		return false;
	skipSpaces(raw, pos);
	while (pos < raw.size())
	{
		if (raw[pos] == ':')
		{
			out.params.push_back(raw.substr(pos + 1));
			break;
		}
		out.params.push_back(readWord(raw, pos));
		skipSpaces(raw, pos);
	}
	return true;
}
