#include "SERVER.hpp"
bool Server::handleCTCP(int fd, int target_fd, const std::string& target_name, const std::string& message)
{
    const char CTCP_DELIM = '\x01';
    if (message.size() < 2 || message[0] != CTCP_DELIM || message[message.size() - 1] != CTCP_DELIM)
        return false; // not CTCP, let the caller relay it normally

    std::cout << "[CTCP] " << clients[fd].getNickname() << " -> " << target_name
               << " : " << message.substr(1, message.size() - 2) << std::endl;

    std::string msg = ":" + clients[fd].getPrefix() + " PRIVMSG " + target_name + " :" + message;
    sendToClient(target_fd, msg);
    return true;
} 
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
    if (target[0] == '#' || target[0] == '&') // if the target is a channel
    {
        if (channels.find(target) == channels.end()) // if the channel in the server or not
        {
            sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + target + " :No such channel");
            return;
        }
        if (!channels[target].isMember(fd)){ // check if the sender not member in channel
            sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + target + " :You're not on that channel");
            return;
        }
        std::string msg = ":" + clients[fd].getPrefix() + " PRIVMSG " + target + " :" + message;
        sendToChannel(target, msg, fd);
    }
    else // send privmsg to other client not a channel
    {
        int target_fd = getFdByNick(target);
        if (target_fd == -1) {
            sendToClient(fd, ":server 401 " + clients[fd].getNickname() + " " + target + " :No such nick/channel");
            return;
        }
        if (handleCTCP(fd, target_fd, target, message)) // DCC SEND/GET/etc and other CTCP
            return;
        std::string msg = ":" + clients[fd].getPrefix() + " PRIVMSG " + target + " :" + message;
        sendToClient(target_fd, msg);
    }
}