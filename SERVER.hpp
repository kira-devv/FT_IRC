/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SERVER.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/20 22:13:30 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/20 23:26:20 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <iostream>
#include <csignal>
#include <exception>
#include <stdio.h>
#include <cstdlib>
#include <sstream>
#include "Client.hpp"
#include "Channel.hpp"

extern volatile bool g_stop;

class Server
{
private:
    std::string name;
    std::string password;
    std::string port;
    int socket_fd;
    std::vector<struct pollfd> poll_fds;
    std::map<int, Client> clients;
    std::map<std::string, Channel> channels;
    socklen_t addr_size;
    
    // Helper methods
    std::vector<std::string> split(const std::string& str, char delim);
    void sendToClient(int fd, const std::string& msg);
    void sendToChannel(const std::string& channel_name, const std::string& msg, int exclude_fd = -1);
    Client* getClientByNick(const std::string& nick);
    int getFdByNick(const std::string& nick);
    void removeClientFromAllChannels(int fd);
    void processCommand(int fd, const std::string& line);
    void handleClientData(int fd);
    // for handling unsent buffer for a slow client or a send failure
    void handleSendReady(int fd);
    void registerPollout(int fd);
    
    // Command handlers
    void handlePASS(int fd, const std::vector<std::string>& params);
    void handleNICK(int fd, const std::vector<std::string>& params);
    void handleUSER(int fd, const std::vector<std::string>& params);
    void handleJOIN(int fd, const std::vector<std::string>& params);
    void handlePRIVMSG(int fd, const std::vector<std::string>& params);
    void handleKICK(int fd, const std::vector<std::string>& params);
    void handleINVITE(int fd, const std::vector<std::string>& params);
    void handleTOPIC(int fd, const std::vector<std::string>& params);
    void handleMODE(int fd, const std::vector<std::string>& params);
    void handlePART(int fd, const std::vector<std::string>& params);
    void handleQUIT(int fd, const std::vector<std::string>& params);
    void sendWelcome(int fd);
    //error handling
    void sendError(int fd);
public:
    Server(std::string Name, std::string Password, std::string Port);
    ~Server();
    void Get_socket();
    void acceptnewclient();
    void run();
};