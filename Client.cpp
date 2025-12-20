/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/20 22:12:20 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/20 23:27:33 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */



#include "Client.hpp"

Client::Client() : fd(-1), registered(false), pass_ok(false) {}

Client::Client(int fd) : fd(fd), registered(false), pass_ok(false) {}