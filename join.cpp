`/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   join.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/21 23:45:00 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/22 00:10:08 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER.hpp"

void Server::handleJOIN(int fd, const std::vector<std::string>& params)
{
    if (!clients[fd].isRegistered())
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty())
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " JOIN :Not enough parameters");
        return;
    }
    std::vector<std::string> channel_names = split(params[0], ',');
    std::vector<std::string> keys;
    if (params.size() > 1)
    {
        keys = split(params[1], ',');
    }
    for (size_t i = 0; i < channel_names.size(); ++i)
    {
        std::string ch_name = channel_names[i];
        if (ch_name[0] != '#' && ch_name[0] != '&') {
            sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + ch_name + " :No such channel");
            continue;
        }
        bool is_new = (channels.find(ch_name) == channels.end());
        if (is_new) {
            channels[ch_name] = Channel(ch_name);
            channels[ch_name].addMember(fd);
            channels[ch_name].addOperator(fd);
        }
        else
        {
            Channel& ch = channels[ch_name];
            if (ch.isMember(fd))
                continue;
            if (ch.isInviteOnly() && !ch.isInvited(fd)) {
                sendToClient(fd, ":server 473 " + clients[fd].getNickname() + " " + ch_name + " :Cannot join channel (+i)");
                continue;
            }
            if (ch.hasPassword())
            {
                std::string key = (i < keys.size()) ? keys[i] : "";
                if (key != ch.getPassword()) {
                    sendToClient(fd, ":server 475 " + clients[fd].getNickname() + " " + ch_name + " :Cannot join channel (+k)");
                    continue;
                }
            }
            if (ch.getUserLimit() > 0 && ch.getMemberCount() >= (size_t)ch.getUserLimit())
            {
                sendToClient(fd, ":server 471 " + clients[fd].getNickname() + " " + ch_name + " :Cannot join channel (+l)");
                continue;
            }
            ch.addMember(fd);
            ch.removeInvite(fd);
        }
        std::string join_msg = ":" + clients[fd].getPrefix() + " JOIN :" + ch_name;
        sendToChannel(ch_name, join_msg);
        if (!channels[ch_name].getTopic().empty()) {
            sendToClient(fd, ":server 332 " + clients[fd].getNickname() + " " + ch_name + " :" + channels[ch_name].getTopic());
        }
        std::string names = ":server 353 " + clients[fd].getNickname() + " = " + ch_name + " :";
        const std::set<int>& members = channels[ch_name].getMembers();
        for (std::set<int>::const_iterator it = members.begin(); it != members.end(); ++it)
        {
            if (channels[ch_name].isOperator(*it))
                names += "@";
            names += clients[*it].getNickname() + " ";
        }
        sendToClient(fd, names);
        sendToClient(fd, ":server 366 " + clients[fd].getNickname() + " " + ch_name + " :End of /NAMES list");
    }
}