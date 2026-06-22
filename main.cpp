#include "SERVER.hpp"
#include <csignal> 

volatile bool g_stop = false; //"g_stop never changes inside the loop, so I'll just read it once and check forever."
//With volatile, the compiler re‑reads g_stop from memory every time the condition is checked.
void handle_sigint(int)
{
    g_stop = true;  // ONLY set a flag, nothing else
}

int main(int ac, char *av[])
{
	if (ac != 3)
	{
		std::cerr << "Not valid number of arguments" << std::endl;
		return 1;
	}
	if (std::string(av[2]).find(' ') != std::string::npos) {
		std::cerr << "Error: password cannot contain spaces" << std::endl;
		return 1;
	}
	std::signal(SIGINT, handle_sigint);
	try {

		Server server("ft_irc", av[2], av[1]);
		server.Get_socket();
		server.run();
	}
	catch(const std::exception& e)
	{
		std::cout << e.what() << std::endl;
		return 1;
	}
	return 0;
}
