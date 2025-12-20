NAME =  ircserv
SOURCES = 	main.cpp 
			SERVER.cpp
			Client.cpp
			Channel.cpp
			INVITE.cpp
			JOIN.cpp
			KICK.cpp
			MODE.cpp
			PRIVMSG.cpp
			TOPIC.cpp

FLAGS = -Wall -Wextra -Werror -std=c++98
OBJ = $(SOURCES:.cpp=.o)
HEADER = SERVER.hpp Client.hpp Channel.hpp INVITE.hpp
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

