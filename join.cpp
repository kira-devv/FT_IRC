#include "SERVER.hpp"

std::vector<std::string> Server::splitKeepEmpty(const std::string& str, char delim) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delim)) {
        tokens.push_back(token);
    }
    return tokens;
}

void Server::handleJOIN(int fd, const std::vector<std::string>& params)
{
    if (!clients[fd].isRegistered())
    {
        sendToClient(fd, ":server 451 * :You have not registered");
        return;
    }
    if (params.empty())
    {
        sendToClient(fd, ":server 461 " + clients[fd].getNickname() + " JOIN :Not enough parameters");
        return;
    }
    std::vector<std::string> channel_names = split(params[0], ','); // to join many channels same time 
    std::vector<std::string> keys; 
    if (params.size() > 1) // if there more than one params that mean the keys 
    {
        keys = splitKeepEmpty(params[1], ',');
    }
    for (size_t i = 0; i < channel_names.size(); ++i)
    {
        std::string channel_name = channel_names[i];
        if (channel_name[0] != '#' && channel_name[0] != '&') { // check if the channel start with # or & ERROR
            sendToClient(fd, ":server 403 " + clients[fd].getNickname() + " " + channel_name + " :No such channel");
            continue;
        }
        bool is_new = (channels.find(channel_name) == channels.end()); // check if the channel is new , so we create it 
        // if (is_new) {
        //     channels[channel_name] = Channel(channel_name);
        //     channels[channel_name].addMember(fd); // first member in the channel
        //     channels[channel_name].addOperator(fd); // first member if the operator
        // }
    if (is_new) {
        channels[channel_name] = Channel(channel_name);
        if (keys.size() > i && !keys[i].empty())
            channels[channel_name].setPassword(keys[i]);
        channels[channel_name].addMember(fd);
        channels[channel_name].addOperator(fd);
    }
        else // the channel is already exsiste 
        {
            Channel& ch = channels[channel_name]; // take refrence to the channel
            if (ch.isMember(fd)) // if the fd (member) is alrady member in this channel skip and continue 
                continue;
            if (ch.isInviteOnly() && !ch.isInvited(fd)) { // if the channel is invitonely and this client not inviter ERROR
                sendToClient(fd, ":server 473 " + clients[fd].getNickname() + " " + channel_name + " :Cannot join channel (+i)");
                continue;
            }
            if (ch.hasPassword()) // if the channel have a password
            {
                std::string key = "";
                if (i < keys.size()) // check if the number of channel is the same of keys "pass"
                    key = keys[i];
                if (key != ch.getPassword()) { // check if the pass word is same of the pass of channel
                    sendToClient(fd, ":server 475 " + clients[fd].getNickname() + " " + channel_name + " :Cannot join channel (+k)");
                    continue;
                }
            }
            if (ch.getUserLimit() > 0 && ch.getMemberCount() >= (size_t)ch.getUserLimit()) // check if there is a user limit and if we can add a new user in the channel 
            {
                sendToClient(fd, ":server 471 " + clients[fd].getNickname() + " " + channel_name + " :Cannot join channel (+l)");
                continue;
            }
            ch.addMember(fd); // add the memmber to the channel 
            ch.removeInvite(fd); // now remove the member in the list of inviters
        }
        std::string join_msg = ":" + clients[fd].getPrefix() + " JOIN :" + channel_name;
        sendToChannel(channel_name, join_msg); // share that there is a new member of this channel
        if (!channels[channel_name].getTopic().empty()) { // if the channel have a topic , auto send to the new member the subject of the topic 
            sendToClient(fd, ":server 332 " + clients[fd].getNickname() + " " + channel_name + " :" + channels[channel_name].getTopic());
        }
        std::string names = ":server 353 " + clients[fd].getNickname() + " = " + channel_name + " :"; // string of all names of members in the channel
        const std::set<int>& members = channels[channel_name].getMembers(); // get the list of members
        for (std::set<int>::const_iterator it = members.begin(); it != members.end(); ++it)
        {
            if (channels[channel_name].isOperator(*it))
                names += "@"; // add the @ to the operator
            names += clients[*it].getNickname() + " ";
        }
        sendToClient(fd, names); // send the names to the new member
        sendToClient(fd, ":server 366 " + clients[fd].getNickname() + " " + channel_name + " :End of /NAMES list");
    }
}