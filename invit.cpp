/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   invit.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/21 23:55:25 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/22 00:08:53 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER.hpp"

void Server::handleINVITE(int fd, const std::vector<std::string>& params)
{
    int target_fd;
    if (!clients[fd].isRegistered())
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.size() < 2)
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " INVITE :Not enough parameters");
        return;
    }
    std::string target_nick = params[0];
    std::string ch_name = params[1];
    if (channels.find(ch_name) == channels.end()) {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + ch_name + " :No such channel");
        return;
    }
    Channel& ch = channels[ch_name];
    if (!ch.isMember(fd))
    {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + ch_name + " :You're not on that channel");
        return;
    }
    if (ch.isInviteOnly() && !ch.isOperator(fd))
    {
        sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + ch_name + " :You're not channel operator");
        return;
    }
    target_fd = getFdByNick(target_nick);
    if (target_fd == -1)
    {
        sendToClient(fd, ":server 401 " + clients[fd].getNickname() + " " + target_nick + " :No such nick/channel");
        return;
    }
    if (ch.isMember(target_fd))
    {
        sendToClient(fd, ":server 443 " + clients[fd].getNickname() + " " + target_nick + " " + ch_name + " :is already on channel");
        return;
    }
    ch.addInvite(target_fd);
    sendToClient(fd, ":server 341 " + clients[fd].getNickname() + " " + target_nick + " " + ch_name);
    sendToClient(target_fd, ":" + clients[fd].getPrefix() + " INVITE " + target_nick + " :" + ch_name);
}