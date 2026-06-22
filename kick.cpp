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
    std::string channel_name = params[0];
    std::string target_name = params[1];
    std::string reason;
    if (params.size() > 2)
    {
        reason = params[2];
    } else
    {
        reason = clients[fd].getNickname();
    }
    if (channels.find(channel_name) == channels.end())
    {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + channel_name + " :No such channel");
        return;
    }
    Channel& channel = channels[channel_name];
    if (!channel.isMember(fd))
    {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + channel_name + " :You're not on that channel");
        return;
    }
    if (!channel.isOperator(fd)) // check if the operator have the permission or not 
    {
        sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + channel_name + " :You're not channel operator");
        return;
    }
    target_fd = getFdByNick(target_name); 
    if (target_fd == -1 || !channel.isMember(target_fd)) // check if the member is a user in the server , and also if is in the channel or not 
    {
        sendToClient(fd, ":server 441 " + clients[fd].getNickname() + " " + target_name + " " + channel_name + " :They aren't on that channel");
        return;
    }
    std::string kick_msg = ":" + clients[fd].getPrefix() + " KICK " + channel_name + " " + target_name + " :" + reason;
    sendToChannel(channel_name, kick_msg); // send it to all the member of the channel
    channel.removeMember(target_fd);
    if (channel.getMemberCount() == 0)
        channels.erase(channel_name);
}
