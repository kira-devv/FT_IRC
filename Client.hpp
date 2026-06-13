/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/20 22:12:22 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/23 15:15:08 by ahalaoui         ###   ########.fr       */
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
#include <iostream>
#include <csignal>
#include <exception>

class Client 
{
private:
    int         fd;   
    std::string recv_buffer;
    std::string send_buffer;
    std::string nickname;
    std::string username;
    std::string realname;
    bool        registered;
    bool        pass_ok;

public:
    Client();
    Client(int fd);
    
    // Getters
    int getFd() const { return fd; }
    std::string getNickname() const { return nickname; }
    std::string getUsername() const { return username; }
    std::string getRealname() const { return realname; }
    std::string getRecvBuffer() const { return recv_buffer; }
    std::string getSendBuffer() const { return send_buffer; } //new
    bool isRegistered() const { return registered; }
    bool isPassOk() const { return pass_ok; }
    std::string getPrefix() const {
        return nickname + "!" + username + "@localhost";
    }
    
    // Setters
    void setNickname(const std::string& nick) { nickname = nick; }
    void setUsername(const std::string& user) { username = user; }
    void setRealname(const std::string& real) { realname = real; }
    void setRegistered(bool reg) { registered = reg; }
    void setPassOk(bool ok) { pass_ok = ok; }
    
    // Buffer management
    void appendToRecvBuffer(const std::string& data) { recv_buffer += data; }
    void clearRecvBuffer() { recv_buffer.clear(); }
    void appendToSendBuffer(const std::string& data) { send_buffer += data; }
    void clearSendBuffer() { send_buffer.clear(); }
};