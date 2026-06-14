/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Channel.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/20 22:12:17 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/21 23:26:54 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#include <string>
#include <vector>
#include <set>
#include <map>

class Channel
{
    private:
        std::string name;
        std::string topic;
        std::string password;
        std::set<int> members;           // all members (fd)
        std::set<int> operators;         // channel operators (fd)
        std::set<int> invited_users;     // invited users for +i mode
    
    // Channel modes
        bool invite_only;                // +i
        bool topic_restricted;           // +t (only operators can change topic)
      //  bool has_password;               // +k
        int user_limit;                  // +l (0 = no limit)

    public:
        Channel();
        Channel(const std::string& name);
    
        // Member management
        void addMember(int client_fd);
        void removeMember(int client_fd);
        bool isMember(int client_fd) const;
        const std::set<int>& getMembers() const;
        
        // Operator management
        void addOperator(int client_fd);
        void removeOperator(int client_fd);
        bool isOperator(int client_fd) const;
        
        // Invite management
        void addInvite(int client_fd);
        void removeInvite(int client_fd);
        bool isInvited(int client_fd) const;
        
        // Channel info
        std::string getName() const;
        std::string getTopic() const;
        void setTopic(const std::string& new_topic);
        
        // Password
        void setPassword(const std::string& pass);
        std::string getPassword() const;
        bool hasPassword() const;
        
        // Modes
        void setInviteOnly(bool value);
        bool isInviteOnly() const;
        
        void setTopicRestricted(bool value);
        bool isTopicRestricted() const;
        
        void setUserLimit(int limit);
        int getUserLimit() const;
        
        size_t getMemberCount() const;
};