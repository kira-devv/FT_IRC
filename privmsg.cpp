/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   privmsg.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/21 23:59:48 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/22 00:14:42 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER.hpp"


void Server::handlePRIVMSG(int fd, const std::vector<std::string>& params)
{
    if (!clients[fd].isRegistered())
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.size() < 2)
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " PRIVMSG :Not enough parameters");
        return;
    }
    std::string target = params[0];
    std::string message = params[1];
    if (target[0] == '#' || target[0] == '&')
    {
        if (channels.find(target) == channels.end())
        {
            sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + target + " :No such channel");
            return;
        }
        if (!channels[target].isMember(fd))
        {
            sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + target + " :You're not on that channel");
            return;
        }
        std::string msg = ":" + clients[fd].getPrefix() + " PRIVMSG " + target + " :" + message;
        sendToChannel(target, msg, fd);
    }
    else
    {
        int target_fd = getFdByNick(target);
        if (target_fd == -1)
        {
            sendToClient(fd, ":server 401 " + clients[fd].getNickname() + " " + target + " :No such nick/channel");
            return;
        }
        std::string msg = ":" + clients[fd].getPrefix() + " PRIVMSG " + target + " :" + message;
        sendToClient(target_fd, msg);
    }
}