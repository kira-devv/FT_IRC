/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   mode.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/21 23:58:39 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/22 00:13:51 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER.hpp"

void Server::handleMODE(int fd, const std::vector<std::string>& params)
{
    if (!clients[fd].isRegistered())
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty())
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " MODE :Not enough parameters");
        return;
    }
    std::string target = params[0];
    if (target[0] != '#' && target[0] != '&')
        return;
    if (channels.find(target) == channels.end())
    {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + target + " :No such channel");
        return;
    }
    Channel& ch = channels[target];
    if (!ch.isMember(fd))
    {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + target + " :You're not on that channel");
        return;
    }
    if (params.size() == 1)
    {
        std::string modes = "+";
        if (ch.isInviteOnly()) modes += "i";
        if (ch.isTopicRestricted()) modes += "t";
        if (ch.hasPassword()) modes += "k";
        if (ch.getUserLimit() > 0) modes += "l";
        sendToClient(fd, ":server 324 " + clients[fd].getNickname() + " " + target + " " + modes);
        return;
    }
    if (!ch.isOperator(fd))
    {
        sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + target + " :You're not channel operator");
        return;
    }
    std::string mode_str = params[1];
    size_t param_idx = 2;
    bool adding = true;
    std::string applied_modes = "";
    std::string mode_params = "";
    for (size_t i = 0; i < mode_str.length(); ++i)
    {
        char mode = mode_str[i];
        if (mode == '+')
        {
            adding = true;
        }
        else if (mode == '-')
        {
            adding = false;
        }
        else if (mode == 'i')
        {
            ch.setInviteOnly(adding);
            applied_modes += (adding ? "+" : "-");
            applied_modes += "i";
        }
        else if (mode == 't')
        {
            ch.setTopicRestricted(adding);
            applied_modes += (adding ? "+" : "-");
            applied_modes += "t";
        }
        else if (mode == 'k')
        {
            if (adding && param_idx < params.size())
            {
                ch.setPassword(params[param_idx]);
                applied_modes += "+k";
                mode_params += " " + params[param_idx];
                param_idx++;
            } else if (!adding)
            {
                ch.setPassword("");
                applied_modes += "-k";
            }
        }
        else if (mode == 'o')
        {
            if (param_idx < params.size())
            {
                int target_fd = getFdByNick(params[param_idx]);
                if (target_fd != -1 && ch.isMember(target_fd))
                {
                    if (adding)
                        ch.addOperator(target_fd);
                    else
                        ch.removeOperator(target_fd);
                    applied_modes += (adding ? "+" : "-");
                    applied_modes += "o";
                    mode_params += " " + params[param_idx];
                }
                param_idx++;
            }
        } else if (mode == 'l')
        {
            if (adding && param_idx < params.size())
            {
                int limit = atoi(params[param_idx].c_str());
                ch.setUserLimit(limit);
                applied_modes += "+l";
                mode_params += " " + params[param_idx];
                param_idx++;
            } else if (!adding)
            {
                ch.setUserLimit(0);
                applied_modes += "-l";
            }
        }
    }
    if (!applied_modes.empty())
    {
        std::string mode_msg = ":" + clients[fd].getPrefix() + " MODE " + target + " " + applied_modes + mode_params;
        sendToChannel(target, mode_msg);
    }
}
