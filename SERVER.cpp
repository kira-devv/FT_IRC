/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SERVER.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mahdi <mahdi@student.42.fr>                +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/20 22:12:53 by ahalaoui          #+#    #+#             */
/*   Updated: 2026/05/21 17:18:44 by mahdi            ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER.hpp"


extern volatile bool g_stop;

// aut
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
// end 

void Server::sendToClient(int fd, const std::string& msg) {
    std::string full_msg = msg;
    if (full_msg[full_msg.length() - 1] != '\n')
        full_msg += "\r\n";
    
    ssize_t sent = send(fd, full_msg.c_str(), full_msg.length(), 0);
    if (sent < 0) {
        perror("send");
        return;
    }
    // If not all bytes were sent, buffer the remaining ones
    if (sent < (ssize_t)full_msg.length()) {
        clients[fd].appendToSendBuffer(full_msg.substr(sent));
        registerPollout(fd);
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

void Server::sendWelcome(int fd) {
    std::string nick = clients[fd].getNickname();
    sendToClient(fd, ":server 001 " + nick + " :Welcome to the Internet Relay Network " + nick);
    sendToClient(fd, ":server 002 " + nick + " :Your host is server, running version 1.0");
    sendToClient(fd, ":server 003 " + nick + " :This server was created today");
    sendToClient(fd, ":server 004 " + nick + " server 1.0 io itkol");
}

void Server::sendError(int fd)
{
    sendToClient(fd, "server 451 * :Invalid Commend");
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

//handling the pollout
void Server::registerPollout(int fd) {
    for (size_t i = 0; i < poll_fds.size(); ++i) {
        if (poll_fds[i].fd == fd) {
            poll_fds[i].events |= POLLOUT;  // Add POLLOUT event equiviland to poll_fds[i].events = poll_fds[i].events | POLLOUT;
            return;
        }
    }
}

void Server::handleSendReady(int fd) {
    if (clients.find(fd) == clients.end()) // client disconnecting before the reaching the handleclientready(fd)
        return;
    
    std::string buffer = clients[fd].getSendBuffer();
    if (buffer.empty())
        return;
    
    ssize_t sent = send(fd, buffer.c_str(), buffer.length(), 0);
    if (sent < 0) {
        perror("send");
        return;
    }
    
    if (sent == (ssize_t)buffer.length()) {
        // All data sent successfully
        clients[fd].clearSendBuffer();
        // Remove POLLOUT from this socket
        for (size_t i = 0; i < poll_fds.size(); ++i) {
            if (poll_fds[i].fd == fd) {
                poll_fds[i].events &= ~POLLOUT; //so basically &= sais keep everything as it and this one ~ changes only the pollout
                return;
            }
        }
    } else {
        // Partial send, keep remaining in buffer
        clients[fd].clearSendBuffer();
        clients[fd].appendToSendBuffer(buffer.substr(sent));
    }
}

// void Server::handlePING(int fd, const std::vector<std::string>& params)
// {
//     std::string token = params.empty() ? "" : params[0];
//     sendToClient(fd, "PONG :" + token);
// }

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
//get back in here
void Server::handleClientData(int fd)
{
    char buf[512];
    ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0)
    {
        std::cout << "Client " << fd << " disconnected\n";
        removeClientFromAllChannels(fd);
        close(fd);
        clients.erase(fd);
        for (size_t i = 0; i < poll_fds.size(); ++i)
        {
            if (poll_fds[i].fd == fd)
            {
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
           (pos = buffer.find("\n")) != std::string::npos)
    {
        std::string line = buffer.substr(0, pos);
        buffer = buffer.substr(pos + (buffer[pos] == '\r' ? 2 : 1));
        if (!line.empty())
        {
            std::cout << "Command from " << fd << ": " << line << std::endl;
            processCommand(fd, line);
        }
    }
    clients[fd].clearRecvBuffer();
    clients[fd].appendToRecvBuffer(buffer);
}



//maaaahdi
Server::Server(std::string Name, std::string Password, std::string Port) 
    : name(Name), password(Password), port(Port), socket_fd(-1){}

void Server::Get_socket() {
    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0)
        throw std::runtime_error("socket failed");

    int yes = 1;
    if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1)
        throw std::runtime_error("setsockopt SO_REUSEADDR failed");

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(atoi(port.c_str()));

    if (bind(socket_fd, (struct sockaddr*)&addr, sizeof(addr)) != 0)
        throw std::runtime_error("bind failed");
    if (listen(socket_fd, SOMAXCONN) != 0)
        throw std::runtime_error("listen failed");
}


void Server::acceptnewclient()
{
    struct sockaddr_in client_addr;
    socklen_t address_size = sizeof(client_addr);
    int client_fd = accept(socket_fd, (struct sockaddr *)&client_addr, &address_size);
    if (client_fd < 0)
    {
        std::cerr << "invalid client fd" << std::endl;
        return;
    }
    fcntl(client_fd, F_SETFL, O_NONBLOCK);

    clients[client_fd] = Client(client_fd);
    
    struct pollfd new_pollfd = { client_fd, POLLIN, 0 };
    poll_fds.push_back(new_pollfd);
    std::cout << "New client connected: fd " << client_fd << std::endl;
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
        if (poll(poll_fds.data(), poll_fds.size(), -1) == -1) {
            if (g_stop) break;
                perror("poll");
            break;
        }
        if (poll_fds[0].revents & POLLIN)
        {
            acceptnewclient();
        }
        for (size_t i = 1; i < poll_fds.size(); ++i)
        {
            if (poll_fds[i].revents & POLLIN)
            {
                handleClientData(poll_fds[i].fd);
            }
            if (poll_fds[i].revents & POLLOUT)
            {
                handleSendReady(poll_fds[i].fd);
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
    poll_fds.clear();
}