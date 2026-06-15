// /* ************************************************************************** */
// /*                                                                            */
// /*                                                        :::      ::::::::   */
// /*   bot.cpp                                            :+:      :+:    :+:   */
// /*                                                    +:+ +:+         +:+     */
// /*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
// /*                                                +#+#+#+#+#+   +#+           */
// /*   Created: 2025/12/20 22:40:32 by ahalaoui          #+#    #+#             */
// /*   Updated: 2025/12/22 00:17:30 by ahalaoui         ###   ########.fr       */
// /*                                                                            */
// /* ************************************************************************** */

// #include <sys/socket.h>
// #include <netinet/in.h>
// #include <netdb.h>
// #include <arpa/inet.h>
// #include <unistd.h>
// #include <cstring>
// #include <string>
// #include <iostream>
// #include <sstream>
// #include <vector>
// #include <cstdlib>
// #include <ctime>

// class Bot
// {
//     private:
//     int sockfd;
//     std::string server_ip;
//     std::string port;
//     std::string password;
//     std::string nickname;
//     std::string username;
//     std::vector<std::string> split(const std::string& str, char delim)
//     {
//         std::vector<std::string> tokens;
//         std::stringstream ss(str);
//         std::string token;
//         while (std::getline(ss, token, delim))
//         {
//             if (!token.empty())
//                 tokens.push_back(token);
//         }
//         return tokens;
//     }
//     void sendMsg(const std::string& msg)
//     {
//         std::string full_msg = msg + "\r\n";
//         send(sockfd, full_msg.c_str(), full_msg.length(), 0);
//         std::cout << "Sent: " << msg << std::endl;
//     }
//     std::string getJoke()
//     {
//         std::string jokes[] =
//         {
//             "Why do programmers prefer dark mode? Because light attracts bugs!",
//             "Why did the developer go broke? Because he used up all his cache!",
//             "What's a programmer's favorite hangout place? Foo Bar!",
//             "Why do Java developers wear glasses? Because they don't C#!",
//             "How many programmers does it take to change a light bulb? None, that's a hardware problem!",
//             "What do you call a programmer from Finland? Nerdic!",
//             "Why did the programmer quit his job? Because he didn't get arrays!",
//             "What's the object-oriented way to become wealthy? Inheritance!",
//             "Why do programmers always mix up Halloween and Christmas? Because Oct 31 == Dec 25!",
//             "How do you comfort a JavaScript bug? You console it!"
//         };
//         return jokes[rand() % 10];
//     }
//     std::string getGreeting()
//     {
//         std::string greetings[] =
//         {
//             "Hello! I'm a friendly IRC bot!",
//             "Hi there! Need a joke?",
//             "Greetings! I'm here to brighten your day!",
//             "Hey! Ready for some fun?",
//             "Welcome! I bring jokes and good vibes!"
//         };
//         return greetings[rand() % 5];
//     }
//     std::string getHelp()
//     {
//         return "Available commands: !joke - Get a random joke | !hello - Get a greeting | !help - Show this message | !time - Get current time";
//     }
//     std::string getTime()
//     {
//         time_t now = time(0);
//         char* dt = ctime(&now);
//         std::string time_str(dt);
//         if (!time_str.empty() && time_str[time_str.length() - 1] == '\n')
//             time_str.erase(time_str.length() - 1);
//         return "Current server time: " + time_str;
//     }
//     void handleMessage(const std::string& line)
//     {
//         std::cout << "Received: " << line << std::endl;
        
//         if (line.find("PING") == 0) {
//             std::string pong = "PONG " + line.substr(5);
//             sendMsg(pong);
//             return;
//         }
//         size_t privmsg_pos = line.find("PRIVMSG");
//         if (privmsg_pos == std::string::npos)
//             return;
//         size_t nick_end = line.find('!');
//         if (nick_end == std::string::npos || nick_end == 0)
//             return;
//         std::string sender_nick = line.substr(1, nick_end - 1);
//         size_t channel_start = line.find('#', privmsg_pos);
//         size_t channel_end = line.find(' ', channel_start);
//         if (channel_start == std::string::npos)
//             return;
//         std::string target;
//         if (channel_end != std::string::npos)
//             target = line.substr(channel_start, channel_end - channel_start);
//         else
//             target = sender_nick;
//         size_t msg_start = line.find(':', privmsg_pos + 7);
//         if (msg_start == std::string::npos)
//             return;
//         std::string message = line.substr(msg_start + 1);
//         std::string response;
//         if (message.find("!joke") == 0)
//         {
//             response = getJoke();
//         } else if (message.find("!hello") == 0)
//         {
//             response = getGreeting();
//         } else if (message.find("!help") == 0)
//         {
//             response = getHelp();
//         } else if (message.find("!time") == 0)
//         {
//             response = getTime();
//         } else if (message.find(nickname) != std::string::npos)
//         {
//             response = "Yes, " + sender_nick + "? Try !help to see what I can do!";
//         } else
//             return;
//         sendMsg("PRIVMSG " + target + " :" + response);
//     }
// public:
//     Bot(const std::string& ip, const std::string& p, const std::string& pass)
//         : server_ip(ip), port(p), password(pass), nickname("IRCBot"), username("bot")
//         {
//         srand(time(NULL));
//     }
//     bool connect()
//     {
//         sockfd = socket(AF_INET, SOCK_STREAM ,0);
//         if (sockfd < 0)
//         {
//             std::cerr << "socket creation failed" << std::endl;
//             return false;
//         }
//         sockaddr_in serv_addr;
//         std::memset(&serv_addr, 0, sizeof(serv_addr));
//         serv_addr.sin_family = AF_INET; //add the third one
//         serv_addr.sin_port = htons(std::atoi(port.c_str()));
//         if (::connect(sockfd, , res->ai_addrlen) < 0)
//         {
//             std::cerr << "connection failed" << std::endl;
//             close(sockfd);
//             return false;
//         }
//         std::cout << "Connected to server" << std::endl;
//         return true;
//     }
//     void authenticate()
//     {
//         sendMsg("PASS " + password);
//         sendMsg("NICK " + nickname);
//         sendMsg("USER " + username + " 0 * :IRC Bot");
//     }
//     void joinChannel(const std::string& channel)
//     {
//         sendMsg("JOIN " + channel);
//     }
//     void run()
//     {
//         char buffer[512];
//         std::string recv_buffer;
//         while (true)
//         {
//             memset(buffer, 0, sizeof(buffer));
//             ssize_t n = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
//             if (n <= 0)
//             {
//                 std::cout << "Connection closed" << std::endl;
//                 break;
//             }
//             recv_buffer += std::string(buffer);
//             size_t pos;
//             while ((pos = recv_buffer.find("\r\n")) != std::string::npos)
//             {
//                 std::string line = recv_buffer.substr(0, pos);
//                 recv_buffer = recv_buffer.substr(pos + 2);
//                 if (!line.empty())
//                     handleMessage(line);
//             }
//         }
//     }
//     ~Bot()
//     {
//         if (sockfd >= 0)
//             close(sockfd);
//     }
// };

// int main(int argc, char* argv[])
// {
//     if (argc != 4)
//     {
//         std::cerr << "Usage: " << argv[0] << " <server_ip> <port> <password>" << std::endl;
//         return 1;
//     }
//     Bot bot(argv[1], argv[2], argv[3]);
//     if (!bot.connect())
//         return 1;
//     bot.authenticate();
//     sleep(2);
//     bot.joinChannel("#general");
//     bot.run();
// }