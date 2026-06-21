#include "SERVER.hpp"

void Server::handlePART(int fd, const std::vector<std::string>& params)
{
    if (!clients[fd].isRegistered())
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty())
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " PART :Not enough parameters");
        return;
    }
    std::vector<std::string> channel_names = split(params[0], ',');
    std::string reason = "";
    if (params.size() > 1)
        reason = params[1];
    else
        reason = "Leaving";
    for (size_t i = 0; i < channel_names.size(); ++i)
    {
        std::string ch_name = channel_names[i];
        if (channels.find(ch_name) == channels.end())
        {
            sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + ch_name + " :No such channel");
            continue;
        }
        Channel& ch = channels[ch_name];
        if (!ch.isMember(fd)) {
            sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + ch_name + " :You're not on that channel");
            continue;
        }
        std::string part_msg = ":" + clients[fd].getPrefix() + " PART " + ch_name + " :" + reason;
        sendToChannel(ch_name, part_msg);
        ch.removeMember(fd);
        if (ch.getMemberCount() == 0)
            channels.erase(ch_name);
    }
}