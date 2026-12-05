/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Utils.hpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uzyberaj <uzyberaj@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/13 19:40:25 by ulyssezyber       #+#    #+#             */
/*   Updated: 2026/11/27 16:50:30 by uzyberaj         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef UTILS_HPP
#define UTILS_HPP

#include <string>

/*
** Ulysse.
** Nicks et noms de canaux sont insensibles à la casse : on les STOCKE tels que tapés
** (pour l'affichage) mais on les COMPARE toujours via ircLower().
*/
std::string	ircLower(const std::string& str);

#endif
