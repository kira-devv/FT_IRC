NAME =  ircserv
SOURCES = 	main.cpp 
			SERVER/SERVER.cpp
			CLIENT/Client.cpp
			Channel/Channel.cpp
			CMD/INVITE.cpp
			CMD/JOIN.cpp
			CMD/KICK.cpp
			CMD/MODE.cpp
			CMD/PRIVMSG.cpp
			CMD/TOPIC.cpp

FLAGS = -Wall -Wextra -Werror -std=c++98
OBJ = $(SOURCES:.cpp=.o)
HEADER = SERVER/SERVER.hpp Client/Client.hpp Channel/Channel.hpp CMD/INVITE.hpp
%.o: %.cpp $(HEADER)
	c++ $(FLAGS) -c $< -o $@

$(NAME): $(OBJ) 
	c++ $(FLAGS) $(OBJ) -o $(NAME)

all: $(NAME)

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

