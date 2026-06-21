#include "SERVER.hpp"


void Server::handlePASS(int fd, const std::vector<std::string>& params) {
    if (params.size() != 1) {
        sendToClient(fd, ":server 461 * PASS :Not enough parameters");
        return;
    }
    if (clients[fd].isRegistered()) {
        sendToClient(fd, ":server 462 * :You may not reregister");
        return;
    }
    if(clients[fd].isPassOk()){
        sendToClient(fd, ":server 462 * :You may not reregister");
        return;
    }
    if(params[0] != password){
        sendToClient(fd, ":server 464 * :Password incorrect");
        return;
    }

    clients[fd].setPassOk(true);   
}

static bool isNickSpecial(char c)
{
    return c == '[' || c == ']' ||
           c == '\\' ||
           c == '`' ||
           c == '_' ||
           c == '^' ||
           c == '{' ||
           c == '|' ||
           c == '}';
}

bool Server::isValiDateNick(const std::string& nick)
{
    if (nick.empty() || nick.length() > 9)
        return false;

    // First character: letter or special
    if (!std::isalpha(static_cast<unsigned char>(nick[0])) &&
        !isNickSpecial(nick[0]))
        return false;

    for (size_t i = 1; i < nick.length(); ++i)
    {
        char c = nick[i];

        if (!std::isalnum(static_cast<unsigned char>(c)) &&
            !isNickSpecial(c) &&
            c != '-')
            return false;
    }

    return true;
}
// void Server::handleNICK(int fd, const std::vector<std::string>& params) {
//     if (!clients[fd].isPassOk()) {
//         sendToClient(fd, ":server 451 * :You have not registered (PASS required)");
//         return;
//     }
//     if (params.empty()) {
//         sendToClient(fd, ":server 431 * :No nickname given");
//         return;
//     }
//     if(params.size() != 1){
//         sendToClient(fd, ":server 461 * :Not enough parameters");
//         return;
//     }
//     std::string new_nick = params[0];
//     if(!isValiDateNick(new_nick))
//     {
//         sendToClient(fd, ":server 432 * " + new_nick + " :Erroneous nickname");
//         return;
//     }
//     if (getClientByNick(new_nick) != NULL) {
//         sendToClient(fd, ":server 433 * " + new_nick + " :Nickname is already in use");
//         return;
//     }
//     std::string old_nick = clients[fd].getNickname();
//     clients[fd].setNickname(new_nick);
//     if (!old_nick.empty()) {
//         sendToClient(fd, ":" + old_nick + " NICK :" + new_nick);
//     }
//     if (!clients[fd].isRegistered() && clients[fd].isPassOk() && 
//         !clients[fd].getNickname().empty() && !clients[fd].getUsername().empty()) {
//         clients[fd].setRegistered(true);
//         sendWelcome(fd);
//     }
// }

void Server::handleNICK(int fd, const std::vector<std::string>& params)
{
    if (params.empty()) {
        sendToClient(fd, ":server 431 * :No nickname given");
        return;
    }
    std::string new_nick = params[0];
    if (!isValiDateNick(new_nick)) {
        sendToClient(fd, ":server 432 * " + new_nick + " :Erroneous nickname");
        return;
    }
    Client* check_client = getClientByNick(new_nick);
    if (check_client != NULL && check_client->getFd() != fd) {
        sendToClient(fd, ":server 433 * " + new_nick + " :Nickname is already in use");
        return;
    }
    std::string old_nick = clients[fd].getNickname();
    std::string old_prefix = clients[fd].getPrefix();
    clients[fd].setNickname(new_nick);
    if (clients[fd].isRegistered()) {
        std::string nick_msg = ":" + old_prefix + " NICK :" + new_nick;
        sendToClient(fd, nick_msg);
        std::set<int> targets_to_notify;
        for (std::map<std::string, Channel>::iterator it = channels.begin(); it != channels.end(); ++it) {
            if (it->second.isMember(fd)) {
                const std::set<int>& members = it->second.getMembers();
                for (std::set<int>::const_iterator mit = members.begin(); mit != members.end(); ++mit) {
                    if (*mit != fd) {
                        targets_to_notify.insert(*mit);
                    }
                }
            }
        }
        for (std::set<int>::const_iterator tit = targets_to_notify.begin(); tit != targets_to_notify.end(); ++tit) {
            sendToClient(*tit, nick_msg);
        }
    }
    else {
        if (clients[fd].isPassOk() && !clients[fd].getUsername().empty()) {
            clients[fd].setRegistered(true);
            sendWelcome(fd);
        }
    }
}

void Server::handleUSER(int fd, const std::vector<std::string>& params) {
   if (!clients[fd].isPassOk()) {
        sendToClient(fd, ":server 451 * :You have not registered (PASS required)");
        return;
    }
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

void Server::processCommand(int fd, const std::string& line)
{
    std::istringstream iss(line);
    std::string command;
    iss >> command;
    std::vector<std::string> params;
    std::string param;
    while (iss >> param)
    {
        if (param[0] == ':')
        {
            std::string rest;
            std::getline(iss, rest);
            params.push_back(param.substr(1) + rest);
            break;
        }
        params.push_back(param);
    }
    if (command == "PASS")
        handlePASS(fd, params);
    else if(command == "NICK") 
        handleNICK(fd, params);
    else if (command == "USER")
        handleUSER(fd, params);
    else if (command == "JOIN") 
        handleJOIN(fd, params);
    else if (command == "PRIVMSG")
        handlePRIVMSG(fd, params);
    else if (command == "KICK")
        handleKICK(fd, params);
    else if (command == "INVITE")
        handleINVITE(fd, params);
    else if (command == "TOPIC")
        handleTOPIC(fd, params);
    else if (command == "MODE")
        handleMODE(fd, params);
    else if (command == "PART")
        handlePART(fd, params);
    else if (command == "QUIT")
        handleQUIT(fd, params);
    else
        sendError(fd); //added
        
}
