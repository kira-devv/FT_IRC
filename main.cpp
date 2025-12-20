/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ahalaoui <ahalaoui@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/20 22:14:31 by ahalaoui          #+#    #+#             */
/*   Updated: 2025/12/20 22:15:09 by ahalaoui         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "SERVER/SERVER.hpp"
#include <csignal> 

volatile bool g_stop = false;

void handle_sigint(int)
{
    g_stop = true;  // ONLY set a flag, nothing else
}


int main(int ac, char *av[])
{
	if (ac != 3)
		return 1;
	 std::signal(SIGINT, handle_sigint);
	try {

		Server server("ft_irc", av[2], av[1]);
		server.Get_socket();
		server.run();
	}
	catch(const std::exception& e){
		std::cout << e.what() << std::endl;
		return 1;
	}
	return 0;
}
