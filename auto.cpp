#include "SERVER.hpp"


void Server::handlePASS(int fd, const std::vector<std::string>& params) {
    if (params.empty()) {
        sendToClient(fd, ":server 461 * PASS :Not enough parameters");
        return;
    }
    if (clients[fd].isRegistered()) {
        sendToClient(fd, ":server 462 * :You may not reregister");
        return;
    }
    if (params[0] == password) {
        clients[fd].setPassOk(true);
    } else {
        sendToClient(fd, ":server 464 * :Password incorrect");
    }
}

void Server::handleNICK(int fd, const std::vector<std::string>& params) {
    if (params.empty()) {
        sendToClient(fd, ":server 431 * :No nickname given");
        return;
    }
    std::string new_nick = params[0];
    if (getClientByNick(new_nick) != NULL) {
        sendToClient(fd, ":server 433 * " + new_nick + " :Nickname is already in use");
        return;
    }
    std::string old_nick = clients[fd].getNickname();
    clients[fd].setNickname(new_nick);
    
    if (!old_nick.empty()) {
        sendToClient(fd, ":" + old_nick + " NICK :" + new_nick);
    }
    
    if (!clients[fd].isRegistered() && clients[fd].isPassOk() && 
        !clients[fd].getNickname().empty() && !clients[fd].getUsername().empty()) {
        clients[fd].setRegistered(true);
        sendWelcome(fd);
    }
}

void Server::handleUSER(int fd, const std::vector<std::string>& params) {
    if (params.size() < 4) {
        sendToClient(fd, ":server 461 * USER :Not enough parameters");
        return;
    }
    if (clients[fd].isRegistered()) {
        sendToClient(fd, ":server 462 * :You may not reregister");
        return;
    }
    clients[fd].setUsername(params[0]);
    clients[fd].setRealname(params[3]);
    
    if (!clients[fd].isRegistered() && clients[fd].isPassOk() && 
        !clients[fd].getNickname().empty() && !clients[fd].getUsername().empty()) {
        clients[fd].setRegistered(true);
        sendWelcome(fd);
    }
}
