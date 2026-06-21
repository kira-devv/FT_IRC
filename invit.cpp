

#include "SERVER.hpp"

void Server::handleINVITE(int fd, const std::vector<std::string>& params)
{
    int target_fd;
    if (!clients[fd].isRegistered()) // check if the inviter not register in the server
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.size() < 2) // need to parms name of target and name of channel
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " INVITE :Not enough parameters");
        return;
    }
    std::string target_name = params[0];
    std::string channel_name = params[1];
    if (channels.find(channel_name) == channels.end()) // check if the channel is exists in list of channel
    {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + channel_name + " :No such channel");
        return;
    }
    Channel& ch = channels[channel_name];
    if (!ch.isMember(fd)) // check if the inviter is already member of the channel
    {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + channel_name + " :You're not on that channel");
        return;
    }
    if (ch.isInviteOnly() && !ch.isOperator(fd)) // check if the channel if just for inviteonely and the inviter not have permmission
    {
        sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + channel_name + " :You're not channel operator");
        return;
    }
    target_fd = getFdByNick(target_name); // search of the fd of target if -1 that mean not found
    if (target_fd == -1)
    {
        sendToClient(fd, ":server 401 " + clients[fd].getNickname() + " " + target_name + " :No such nick/channel");
        return;
    }
    if (ch.isMember(target_fd)) // check if the target is alerady member of the channel so no need to inite again
    {
        sendToClient(fd, ":server 443 " + clients[fd].getNickname() + " " + target_name + " " + channel_name + " :is already on channel");
        return;
    }
    ch.addInvite(target_fd); // add fd of the target of the list of The guests
    sendToClient(fd, ":server 341 " + clients[fd].getNickname() + " " + target_name + " " + channel_name); // succes send the invite 
    sendToClient(target_fd, ":" + clients[fd].getPrefix() + " INVITE " + target_name + " :" + channel_name); // send msg to the target about this invit 
}
