NAME        = ircserv
BONUS_NAME  = ircbot

CXX         = c++
CXXFLAGS    = -Wall -Wextra -Werror -std=c++98

SRC         = main.cpp \
              SERVER.cpp \
              Client.cpp \
              channel.cpp \
              auto.cpp \
              join.cpp \
              privmsg.cpp \
              kick.cpp \
              invit.cpp \
              topic.cpp \
              mode.cpp \
              quit.cpp \
              part.cpp \
              check.cpp 

BONUS_SRC   = bot_bonus.cpp

OBJ         = $(SRC:.cpp=.o)
BONUS_OBJ   = $(BONUS_SRC:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $(NAME) $(OBJ)

bonus: $(BONUS_NAME)

$(BONUS_NAME): $(BONUS_OBJ)
	$(CXX) $(CXXFLAGS) -o $(BONUS_NAME) $(BONUS_OBJ)

%.o: %.cpp Channel.hpp  Client.hpp  SERVER.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(BONUS_OBJ)

fclean: clean
	rm -f $(NAME) $(BONUS_NAME)

re: fclean all

.PHONY: clean