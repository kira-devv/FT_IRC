/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SERVER.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/20 22:12:53 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/21 23:42:41 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER.hpp"


extern volatile bool g_stop;

Server::Server(std::string Name, std::string Password, std::string Port) 
    : name(Name), password(Password), port(Port), socket_fd(-1), res(NULL) {}

void Server::Get_socket() {
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    
    if (getaddrinfo(NULL, port.c_str(), &hints, &res) != 0)
        throw std::runtime_error("getaddrinfo failed");
    socket_fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (socket_fd < 0)
        throw std::runtime_error("socket failed");
    int yes = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1)
        throw std::runtime_error("setsockopt SO_REUSEADDR failed");
    if (bind(socket_fd, res->ai_addr, res->ai_addrlen) != 0)
        throw std::runtime_error("bind failed");
    if(listen(socket_fd, SOMAXCONN) != 0)
        throw std::runtime_error("listen failed");
}

void Server::acceptnewclient() {
    socklen_t address_size = sizeof(addr_size);
    int client_fd = accept(socket_fd, (struct sockaddr *)&addr_size, &address_size);
    if (client_fd < 0) {
        std::cerr << "invalid client fd" << std::endl;
        return;
    }
    fcntl(client_fd, F_SETFL, O_NONBLOCK);
    clients[client_fd] = Client(client_fd);
    struct pollfd new_pollfd = { client_fd, POLLIN, 0 };
    poll_fds.push_back(new_pollfd);
    std::cout << "New client connected: fd " << client_fd << std::endl;
}

void Server::sendToClient(int fd, const std::string& msg) {
    std::string full_msg = msg;
    if (full_msg[full_msg.length() - 1] != '\n')
        full_msg += "\r\n";
    send(fd, full_msg.c_str(), full_msg.length(), 0);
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
    return client ? client->getFd() : -1;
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

void Server::sendWelcome(int fd) {
    std::string nick = clients[fd].getNickname();
    sendToClient(fd, ":server 001 " + nick + " :Welcome to the Internet Relay Network " + nick);
    sendToClient(fd, ":server 002 " + nick + " :Your host is server, running version 1.0");
    sendToClient(fd, ":server 003 " + nick + " :This server was created today");
    sendToClient(fd, ":server 004 " + nick + " server 1.0 io itkol");
}



void Server::handlePRIVMSG(int fd, const std::vector<std::string>& params) {
    if (!clients[fd].isRegistered()) {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.size() < 2) {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " PRIVMSG :Not enough parameters");
        return;
    }
    
    std::string target = params[0];
    std::string message = params[1];
    
    if (target[0] == '#' || target[0] == '&') {
        if (channels.find(target) == channels.end()) {
            sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + target + " :No such channel");
            return;
        }
        if (!channels[target].isMember(fd)) {
            sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + target + " :You're not on that channel");
            return;
        }
        std::string msg = ":" + clients[fd].getPrefix() + " PRIVMSG " + target + " :" + message;
        sendToChannel(target, msg, fd);
    } else {
        int target_fd = getFdByNick(target);
        if (target_fd == -1) {
            sendToClient(fd, ":server 401 " + clients[fd].getNickname() + " " + target + " :No such nick/channel");
            return;
        }
        std::string msg = ":" + clients[fd].getPrefix() + " PRIVMSG " + target + " :" + message;
        sendToClient(target_fd, msg);
    }
}


void Server::handleTOPIC(int fd, const std::vector<std::string>& params) {
    if (!clients[fd].isRegistered()) {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty()) {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " TOPIC :Not enough parameters");
        return;
    }
    
    std::string ch_name = params[0];
    if (channels.find(ch_name) == channels.end()) {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + ch_name + " :No such channel");
        return;
    }
    
    Channel& ch = channels[ch_name];
    if (!ch.isMember(fd)) {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + ch_name + " :You're not on that channel");
        return;
    }
    
    if (params.size() == 1) {
        if (ch.getTopic().empty())
            sendToClient(fd, ":server 331 " + clients[fd].getNickname() + " " + ch_name + " :No topic is set");
        else
            sendToClient(fd, ":server 332 " + clients[fd].getNickname() + " " + ch_name + " :" + ch.getTopic());
    } else {
        if (ch.isTopicRestricted() && !ch.isOperator(fd)) {
            sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + ch_name + " :You're not channel operator");
            return;
        }
        std::string new_topic = params[1];
        ch.setTopic(new_topic);
        std::string topic_msg = ":" + clients[fd].getPrefix() + " TOPIC " + ch_name + " :" + new_topic;
        sendToChannel(ch_name, topic_msg);
    }
}

void Server::handleMODE(int fd, const std::vector<std::string>& params) {
    if (!clients[fd].isRegistered()) {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty()) {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " MODE :Not enough parameters");
        return;
    }
    
    std::string target = params[0];
    if (target[0] != '#' && target[0] != '&')
        return;
    
    if (channels.find(target) == channels.end()) {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + target + " :No such channel");
        return;
    }
    
    Channel& ch = channels[target];
    if (!ch.isMember(fd)) {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + target + " :You're not on that channel");
        return;
    }
    
    if (params.size() == 1) {
        std::string modes = "+";
        if (ch.isInviteOnly()) modes += "i";
        if (ch.isTopicRestricted()) modes += "t";
        if (ch.hasPassword()) modes += "k";
        if (ch.getUserLimit() > 0) modes += "l";
        sendToClient(fd, ":server 324 " + clients[fd].getNickname() + " " + target + " " + modes);
        return;
    }
    
    if (!ch.isOperator(fd)) {
        sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + target + " :You're not channel operator");
        return;
    }
    
    std::string mode_str = params[1];
    size_t param_idx = 2;
    bool adding = true;
    std::string applied_modes = "";
    std::string mode_params = "";
    
    for (size_t i = 0; i < mode_str.length(); ++i) {
        char mode = mode_str[i];
        if (mode == '+') {
            adding = true;
        } else if (mode == '-') {
            adding = false;
        } else if (mode == 'i') {
            ch.setInviteOnly(adding);
            applied_modes += (adding ? "+" : "-");
            applied_modes += "i";
        } else if (mode == 't') {
            ch.setTopicRestricted(adding);
            applied_modes += (adding ? "+" : "-");
            applied_modes += "t";
        } else if (mode == 'k') {
            if (adding && param_idx < params.size()) {
                ch.setPassword(params[param_idx]);
                applied_modes += "+k";
                mode_params += " " + params[param_idx];
                param_idx++;
            } else if (!adding) {
                ch.setPassword("");
                applied_modes += "-k";
            }
        } else if (mode == 'o') {
            if (param_idx < params.size()) {
                int target_fd = getFdByNick(params[param_idx]);
                if (target_fd != -1 && ch.isMember(target_fd)) {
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
        } else if (mode == 'l') {
            if (adding && param_idx < params.size()) {
                int limit = atoi(params[param_idx].c_str());
                ch.setUserLimit(limit);
                applied_modes += "+l";
                mode_params += " " + params[param_idx];
                param_idx++;
            } else if (!adding) {
                ch.setUserLimit(0);
                applied_modes += "-l";
            }
        }
    }
    
    if (!applied_modes.empty()) {
        std::string mode_msg = ":" + clients[fd].getPrefix() + " MODE " + target + " " + applied_modes + mode_params;
        sendToChannel(target, mode_msg);
    }
}

void Server::handlePART(int fd, const std::vector<std::string>& params) {
    if (!clients[fd].isRegistered()) {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty()) {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " PART :Not enough parameters");
        return;
    }
    
    std::vector<std::string> channel_names = split(params[0], ',');
    std::string reason = (params.size() > 1) ? params[1] : "Leaving";
    
    for (size_t i = 0; i < channel_names.size(); ++i) {
        std::string ch_name = channel_names[i];
        if (channels.find(ch_name) == channels.end()) {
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


/////////////////////////////////////////////////////////////////
/// Join Kick Invit Quit
/////////////////////////////////////////////////////////////////

void Server::handleJOIN(int fd, const std::vector<std::string>& params) {
    if (!clients[fd].isRegistered()) {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty()) {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " JOIN :Not enough parameters");
        return;
    }
    
    std::vector<std::string> channel_names = split(params[0], ',');
    std::vector<std::string> keys;
    if (params.size() > 1)
        keys = split(params[1], ',');
    
    for (size_t i = 0; i < channel_names.size(); ++i) {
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
        } else {
            Channel& ch = channels[ch_name];
            if (ch.isMember(fd))
                continue;
            if (ch.isInviteOnly() && !ch.isInvited(fd)) {
                sendToClient(fd, ":server 473 " + clients[fd].getNickname() + " " + ch_name + " :Cannot join channel (+i)");
                continue;
            }
            if (ch.hasPassword()) {
                std::string key = (i < keys.size()) ? keys[i] : "";
                if (key != ch.getPassword()) {
                    sendToClient(fd, ":server 475 " + clients[fd].getNickname() + " " + ch_name + " :Cannot join channel (+k)");
                    continue;
                }
            }
            if (ch.getUserLimit() > 0 && ch.getMemberCount() >= (size_t)ch.getUserLimit()) {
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
        for (std::set<int>::const_iterator it = members.begin(); it != members.end(); ++it) {
            if (channels[ch_name].isOperator(*it))
                names += "@";
            names += clients[*it].getNickname() + " ";
        }
        sendToClient(fd, names);
        sendToClient(fd, ":server 366 " + clients[fd].getNickname() + " " + ch_name + " :End of /NAMES list");
    }
}

void Server::handleKICK(int fd, const std::vector<std::string>& params) {
    if (!clients[fd].isRegistered()) {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.size() < 2) {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " KICK :Not enough parameters");
        return;
    }
    
    std::string ch_name = params[0];
    std::string target_nick = params[1];
    std::string reason = (params.size() > 2) ? params[2] : clients[fd].getNickname();
    
    if (channels.find(ch_name) == channels.end()) {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + ch_name + " :No such channel");
        return;
    }
    
    Channel& ch = channels[ch_name];
    if (!ch.isMember(fd)) {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + ch_name + " :You're not on that channel");
        return;
    }
    if (!ch.isOperator(fd)) {
        sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + ch_name + " :You're not channel operator");
        return;
    }
    
    int target_fd = getFdByNick(target_nick);
    if (target_fd == -1 || !ch.isMember(target_fd)) {
        sendToClient(fd, ":server 441 " + clients[fd].getNickname() + " " + target_nick + " " + ch_name + " :They aren't on that channel");
        return;
    }
    
    std::string kick_msg = ":" + clients[fd].getPrefix() + " KICK " + ch_name + " " + target_nick + " :" + reason;
    sendToChannel(ch_name, kick_msg);
    ch.removeMember(target_fd);
    
    if (ch.getMemberCount() == 0)
        channels.erase(ch_name);
}

void Server::handleINVITE(int fd, const std::vector<std::string>& params) {
    if (!clients[fd].isRegistered()) {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.size() < 2) {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " INVITE :Not enough parameters");
        return;
    }
    
    std::string target_nick = params[0];
    std::string ch_name = params[1];
    
    if (channels.find(ch_name) == channels.end()) {
        sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + ch_name + " :No such channel");
        return;
    }
    
    Channel& ch = channels[ch_name];
    if (!ch.isMember(fd)) {
        sendToClient(fd, ":server 442 " + clients[fd].getNickname() + " " + ch_name + " :You're not on that channel");
        return;
    }
    if (ch.isInviteOnly() && !ch.isOperator(fd)) {
        sendToClient(fd, ":server 482 " + clients[fd].getNickname() + " " + ch_name + " :You're not channel operator");
        return;
    }
    
    int target_fd = getFdByNick(target_nick);
    if (target_fd == -1) {
        sendToClient(fd, ":server 401 " + clients[fd].getNickname() + " " + target_nick + " :No such nick/channel");
        return;
    }
    if (ch.isMember(target_fd)) {
        sendToClient(fd, ":server 443 " + clients[fd].getNickname() + " " + target_nick + " " + ch_name + " :is already on channel");
        return;
    }
    
    ch.addInvite(target_fd);
    sendToClient(fd, ":server 341 " + clients[fd].getNickname() + " " + target_nick + " " + ch_name);
    sendToClient(target_fd, ":" + clients[fd].getPrefix() + " INVITE " + target_nick + " :" + ch_name);
}



void Server::handleQUIT(int fd, const std::vector<std::string>& params) {
    std::string reason = params.empty() ? "Client quit" : params[0];
    std::string quit_msg = ":" + clients[fd].getPrefix() + " QUIT :" + reason;
    
    for (std::map<std::string, Channel>::iterator it = channels.begin(); it != channels.end();) {
        if (it->second.isMember(fd)) {
            sendToChannel(it->first, quit_msg, fd);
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
    
    close(fd);
    clients.erase(fd);
    for (size_t i = 0; i < poll_fds.size(); ++i) {
        if (poll_fds[i].fd == fd) {
            poll_fds.erase(poll_fds.begin() + i);
            break;
        }
    }
}
void Server::processCommand(int fd, const std::string& line) {
    std::istringstream iss(line);
    std::string command;
    iss >> command;
    
    std::vector<std::string> params;
    std::string param;
    
    while (iss >> param) {
        if (param[0] == ':') {
            std::string rest;
            std::getline(iss, rest);
            params.push_back(param.substr(1) + rest);
            break;
        }
        params.push_back(param);
    }
    
    if (command == "PASS") handlePASS(fd, params);
    else if (command == "NICK") handleNICK(fd, params);
    else if (command == "USER") handleUSER(fd, params);
    else if (command == "JOIN") handleJOIN(fd, params);
    else if (command == "PRIVMSG") handlePRIVMSG(fd, params);
    else if (command == "KICK") handleKICK(fd, params);
    else if (command == "INVITE") handleINVITE(fd, params);
    else if (command == "TOPIC") handleTOPIC(fd, params);
    else if (command == "MODE") handleMODE(fd, params);
    else if (command == "PART") handlePART(fd, params);
    else if (command == "QUIT") handleQUIT(fd, params);
}

void Server::handleClientData(int fd) {
    char buf[512];
    ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
    
    if (n <= 0) {
        std::cout << "Client " << fd << " disconnected\n";
        removeClientFromAllChannels(fd);
        close(fd);
        clients.erase(fd);
        for (size_t i = 0; i < poll_fds.size(); ++i) {
            if (poll_fds[i].fd == fd) {
                poll_fds.erase(poll_fds.begin() + i);
                break;
            }
        }
        return;
    }
    
    buf[n] = '\0';
    clients[fd].appendToRecvBuffer(std::string(buf));
    
    std::string buffer = clients[fd].getRecvBuffer();
    size_t pos;
    while ((pos = buffer.find("\r\n")) != std::string::npos || 
           (pos = buffer.find("\n")) != std::string::npos) {
        std::string line = buffer.substr(0, pos);
        buffer = buffer.substr(pos + (buffer[pos] == '\r' ? 2 : 1));
        
        if (!line.empty()) {
            std::cout << "Command from " << fd << ": " << line << std::endl;
            processCommand(fd, line);
        }
    }
    clients[fd].clearRecvBuffer();
    clients[fd].appendToRecvBuffer(buffer);
}

void Server::run()
{
    struct pollfd tmp;
    tmp.fd = socket_fd;
    tmp.events = POLLIN;
    tmp.revents = 0;
    poll_fds.push_back(tmp);
    while (!g_stop)
    {
        int poll_count = poll(poll_fds.data(), poll_fds.size(), 100);
        if (poll_count == -1) {
            if (g_stop) break;
            perror("poll");
            break;
        }
        if (poll_fds[0].revents & POLLIN) {
            acceptnewclient();
        }
        for (size_t i = 1; i < poll_fds.size(); ++i) {
            if (poll_fds[i].revents & POLLIN) {
                handleClientData(poll_fds[i].fd);
            }
        }
    }
}

Server::~Server()
{
    for (std::map<int, Client>::iterator it = clients.begin(); it != clients.end(); ++it)
    {
        close(it->first);
    }
    clients.clear();
    if (socket_fd != -1)
        close(socket_fd);
    if (res != NULL) {
        freeaddrinfo(res);
        res = NULL;
    }
    poll_fds.clear();
}