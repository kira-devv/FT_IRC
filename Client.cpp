
#include "Client.hpp"
#include "SERVER.hpp"

Client::Client() : fd(-1), registered(false), pass_ok(false) {}

Client::Client(int fd) : fd(fd), registered(false), pass_ok(false) {}

void Server::removeClientFromAllChannels(int fd) {
    for (std::map<std::string, Channel>::iterator it = channels.begin(); it != channels.end();) {
        if (it->second.isMember(fd)) {
            it->second.removeMember(fd);
            if (it->second.getMemberCount() == 0) {
                std::map<std::string, Channel>::iterator to_erase = it;
                ++it;
                channels.erase(to_erase);
                continue;
            }
        }
        ++it;
    }
}


void Server::sendToChannel(const std::string& channel_name, const std::string& msg, int exclude_fd) {
    if (channels.find(channel_name) == channels.end())
        return;
    const std::set<int>& members = channels[channel_name].getMembers();
    for (std::set<int>::const_iterator it = members.begin(); it != members.end(); ++it) {
        if (*it != exclude_fd)
            sendToClient(*it, msg);
    }
}

Client* Server::getClientByNick(const std::string& nick) {
    for (std::map<int, Client>::iterator it = clients.begin(); it != clients.end(); ++it) {
        if (it->second.getNickname() == nick)
            return &(it->second);
    }
    return NULL;
}

int Server::getFdByNick(const std::string& nick) {
    Client* client = getClientByNick(nick);
    if (client != nullptr)
        return client->getFd();
    return -1;
}

std::vector<std::string> Server::split(const std::string& str, char delim) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delim)) {
        if (!token.empty())
            tokens.push_back(token);
    }
    return tokens;
}

void Server::sendWelcome(int fd) {
    std::string nick = clients[fd].getNickname();
    sendToClient(fd, ":server 001 " + nick + " :Welcome to the Internet Relay Network " + nick);
    sendToClient(fd, ":server 002 " + nick + " :Your host is server, running version 1.0");
    sendToClient(fd, ":server 003 " + nick + " :This server was created today");
    sendToClient(fd, ":server 004 " + nick + " server 1.0 io itkol");
}

