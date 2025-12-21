/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   topic.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/22 00:00:29 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/22 00:16:14 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER.hpp"


void Server::handleTOPIC(int fd, const std::vector<std::string>& params)
{
    if (!clients[fd].isRegistered())
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty())
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " TOPIC :Not enough parameters");
        return;
    }
    std::string ch_name = params[0];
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
    if (params.size() == 1)
    {
        if (ch.getTopic().empty())
            sendToClient(fd, ":server 331 " + clients[fd].getNickname() + " " + ch_name + " :No topic is set");
        else
            sendToClient(fd, ":server 332 " + clients[fd].getNickname() + " " + ch_name + " :" + ch.getTopic());
    }
    else
    {
        if (ch.isTopicRestricted() && !ch.isOperator(fd))
        {
            sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + ch_name + " :You're not channel operator");
            return;
        }
        std::string new_topic = params[1];
        ch.setTopic(new_topic);
        std::string topic_msg = ":" + clients[fd].getPrefix() + " TOPIC " + ch_name + " :" + new_topic;
        sendToChannel(ch_name, topic_msg);
    }
}