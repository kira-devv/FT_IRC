NAME = ircserv
BOT = ircbot
CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98
SERVER_SRCS = main.cpp \
              SERVER.cpp \
              Client.cpp \
              channel.cpp \
              join.cpp \
              invit.cpp \
              quit.cpp \
              kick.cpp \
              mode.cpp \
              privmsg.cpp \
              topic.cpp \
              auto.cpp \
              check.cpp

SERVER_OBJS = $(SERVER_SRCS:.cpp=.o)
BOT_SRCS = bot.cpp
BOT_OBJS = $(BOT_SRCS:.cpp=.o)
all: $(NAME) $(BOT)
$(NAME): $(SERVER_OBJS)
	$(CXX) $(CXXFLAGS) $(SERVER_OBJS) -o $(NAME)
$(BOT): $(BOT_OBJS)
	$(CXX) $(CXXFLAGS) $(BOT_OBJS) -o $(BOT)
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@
clean:
	rm -f $(SERVER_OBJS) $(BOT_OBJS)
fclean: clean
	rm -f $(NAME) $(BOT)
re: fclean all

#add the bot in the rm -rf 