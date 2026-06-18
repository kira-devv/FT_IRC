

#include "SERVER.hpp"

void Server::handleQUIT(int fd, const std::vector<std::string>& params)
{
    std::string reason = params.empty() ? "Client quit" : params[0];
    std::string quit_msg = ":" + clients[fd].getPrefix() + " QUIT :" + reason;
    for (std::map<std::string, Channel>::iterator it = channels.begin(); it != channels.end();)
    {
        if (it->second.isMember(fd))
        {
            sendToChannel(it->first, quit_msg, fd);
            it->second.removeMember(fd);
            if (it->second.getMemberCount() == 0)
            {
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
    for (size_t i = 0; i < poll_fds.size(); ++i)
    {
        if (poll_fds[i].fd == fd) {
            poll_fds.erase(poll_fds.begin() + i);
            break;
        }
    }
}