/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/14 14:01:59 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:49:51 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>
#include <string>
#include <cstdlib>
#include <exception>

#include "Server.hpp"

// Ulysse

/*
** Le port doit être un nombre entier entre 1 et 65535, sans signe ni espace.
** On vérifie les caractères un par un plutôt que d'utiliser atoi() seul,
** qui accepterait "66abc" (66) ou renverrait 0 pour "abc" sans signaler d'erreur.
** La limite de 5 chiffres évite tout débordement avant la comparaison.
*/
static bool	parsePort(const std::string& str, int& port)
{
	if (str.empty() || str.size() > 5)
		return false;
	for (std::string::size_type i = 0; i < str.size(); ++i)
	{
		if (str[i] < '0' || str[i] > '9')
			return false;
	}
	port = std::atoi(str.c_str());
	return port >= 1 && port <= 65535;
}

/*
** Usage : ./ircserv <port> <password>
** Le mot de passe ne peut pas être vide : sinon tout le monde pourrait se
** connecter sans PASS, ce qui viderait l'option de son sens.
** Toutes les erreurs de démarrage (port déjà pris, etc.) remontent sous forme
** d'exception depuis le constructeur de Server, et on les affiche ici.
*/
int	main(int argc, char** argv)
{
	if (argc != 3)
	{
		std::cerr << "Usage: ./ircserv <port> <password>" << std::endl;
		return 1;
	}

	int			port;
	std::string	password(argv[2]);

	if (!parsePort(argv[1], port))
	{
		std::cerr << "Error: port must be a number between 1 and 65535" << std::endl;
		return 1;
	}
	if (password.empty())
	{
		std::cerr << "Error: password cannot be empty" << std::endl;
		return 1;
	}

	try
	{
		Server	server(port, password);
		server.run();
	}
	catch (const std::exception& e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return 1;
	}
	return 0;
}
