/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   kick.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/21 23:56:23 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/22 00:12:08 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER.hpp"

void Server::handleKICK(int fd, const std::vector<std::string>& params)
{
    int target_fd;
    if (!clients[fd].isRegistered())
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.size() < 2)
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " KICK :Not enough parameters");
        return;
    }
    std::string ch_name = params[0];
    std::string target_nick = params[1];
    std::string reason = (params.size() > 2) ? params[2] : clients[fd].getNickname();
    if (channels.find(ch_name) == channels.end())
    {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + ch_name + " :No such channel");
        return;
    }
    Channel& ch = channels[ch_name];
    if (!ch.isMember(fd))
    {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + ch_name + " :You're not on that channel");
        return;
    }
    if (!ch.isOperator(fd))
    {
        sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + ch_name + " :You're not channel operator");
        return;
    }
    target_fd = getFdByNick(target_nick);
    if (target_fd == -1 || !ch.isMember(target_fd))
    {
        sendToClient(fd, ":server 441 " + clients[fd].getNickname() + " " + target_nick + " " + ch_name + " :They aren't on that channel");
        return;
    }
    std::string kick_msg = ":" + clients[fd].getPrefix() + " KICK " + ch_name + " " + target_nick + " :" + reason;
    sendToChannel(ch_name, kick_msg);
    ch.removeMember(target_fd);
    if (ch.getMemberCount() == 0)
        channels.erase(ch_name);
}
