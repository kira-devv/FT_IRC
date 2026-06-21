#include "Channel.hpp"

Channel::Channel() : name(""), topic(""), password(""),  invite_only(false), topic_restricted(true), user_limit(0) {} // default

Channel::Channel(const std::string& name) : name(name), topic(""), password(""), invite_only(false), topic_restricted(true), user_limit(0) {}

void Channel::addMember(int client_fd) { members.insert(client_fd); } // add new member in channel

void Channel::removeMember(int client_fd) // remove member from the list of members and operators and inviter_users
{
    members.erase(client_fd);
    operators.erase(client_fd);
    invited_users.erase(client_fd);
}

bool Channel::isMember(int client_fd) const{ return members.find(client_fd) != members.end(); } // check if is a member in a channel

const std::set<int>& Channel::getMembers() const{ return members; } // get members 

void Channel::addOperator(int client_fd){ operators.insert(client_fd);} // add member to the operator list 

void Channel::removeOperator(int client_fd){ operators.erase(client_fd);} // remove member from the operator list 


bool Channel::isOperator(int client_fd) const { return operators.find(client_fd) != operators.end(); } // check if is this member is operator

void Channel::addInvite(int client_fd) { invited_users.insert(client_fd); }

void Channel::removeInvite(int client_fd) { invited_users.erase(client_fd);}

bool Channel::isInvited(int client_fd) const { return invited_users.find(client_fd) != invited_users.end(); }

std::string Channel::getName() const { return name;}

std::string Channel::getTopic() const{ return topic;}

void Channel::setTopic(const std::string& new_topic) { topic = new_topic;}

void Channel::setPassword(const std::string& pass) {password = pass;}

std::string Channel::getPassword() const { return password;}

bool Channel::hasPassword() const{ return !password.empty();}

void Channel::setInviteOnly(bool value) { invite_only = value;}

bool Channel::isInviteOnly() const{ return invite_only;}

void Channel::setTopicRestricted(bool value){ topic_restricted = value;}

bool Channel::isTopicRestricted() const{ return topic_restricted;}

void Channel::setUserLimit(int limit){ user_limit = limit;}

int Channel::getUserLimit() const{ return user_limit;}

size_t Channel::getMemberCount() const{ return members.size();}