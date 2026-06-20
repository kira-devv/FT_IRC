*This project has been created as part of the 42 curriculum by [eabourao] [ahalaoui] [asalaouils
].*

# ft_irc

## Description

**ft_irc** is a project from the 42 curriculum where we create our own IRC (Internet Relay Chat) server in C++.

The goal of this project is to understand:

* Network programming
* TCP/IP communication
* Client-server architecture
* Socket programming
* Concurrent connections
* IRC protocol basics

The server allows multiple clients to connect at the same time and communicate through channels, similar to how traditional IRC servers work.

The project follows the IRC protocol described in RFC 1459.

---

## Features

### Mandatory Features

* TCP server in C++98
* Multiple clients connected at the same time
* Non-blocking I/O using `poll()`
* Authentication with password
* Nickname management
* Username registration
* Channel creation and joining
* Private messages
* Channel messages
* User disconnection handling

### Channel Operators

Channel operators can:

* Invite users to channels
* Kick users from channels
* Set channel passwords
* Limit the number of users
* Give/remove operator privileges
* Enable invite-only mode

---

## Project Structure

```text
ft_irc/
├── include/
│   ├── Server.hpp
│   ├── Client.hpp
│   ├── Channel.hpp
│   └── ...
├── src/
│   ├── main.cpp
│   ├── Server.cpp
│   ├── Client.cpp
│   ├── Channel.cpp
│   └── ...
├── Makefile
└── README.md
```

---

## Compilation

Compile the project using:

```bash
make
```

Clean object files:

```bash
make clean
```

Clean everything:

```bash
make fclean
```

Recompile:

```bash
make re
```

---

## Usage

Start the server:

```bash
./ircserv <port> <password>
```

Example:

```bash
./ircserv 6667 secretpass
```

Where:

* `6667` = server port
* `secretpass` = connection password

---

## Connecting with an IRC Client

You can use:

* HexChat
* irssi
* WeeChat
* LimeChat
* netcat (for testing)

### HexChat

1. Open HexChat.
2. Create a new network.
3. Set:

```text
Server: localhost
Port: 6667
Password: secretpass
```

4. Connect.

---

## IRC Registration

After connecting, a client must send:

```irc
PASS secretpass
NICK ahmed
USER ahmed 0 * :Ahmed
```

After successful registration, the user can join channels.

Example:

```irc
JOIN #general
```

---

# Supported Commands

## Authentication

```irc
PASS <password>
```

Example:

```irc
PASS secretpass
```

---

## Nickname

```irc
NICK <nickname>
```

Example:

```irc
NICK ahmed
```

---

## User

```irc
USER <username> 0 * :realname
```

Example:

```irc
USER ahmed 0 * :Ahmed Alaoui
```

---

## Join Channel

```irc
JOIN #channel
```

Example:

```irc
JOIN #general
```

---

## Leave Channel

```irc
PART #channel
```

Example:

```irc
PART #general
```

---

## Send Message

```irc
PRIVMSG <target> :message
```

User message:

```irc
PRIVMSG john :hello
```

Channel message:

```irc
PRIVMSG #general :hello everyone
```

---

## Quit

```irc
QUIT :Goodbye
```

---

## Topic

```irc
TOPIC #general :New Topic
```

---

## Invite

```irc
INVITE john #general
```

---

## Kick

```irc
KICK #general john :reason
```

---

## Operator

```irc
MODE #general +o john
```

---

## Channel Modes

### Invite Only

```irc
MODE #general +i
```

Disable:

```irc
MODE #general -i
```

### Topic Restriction

```irc
MODE #general +t
```

Disable:

```irc
MODE #general -t
```

### Password Protected

```irc
MODE #general +k password
```

Remove:

```irc
MODE #general -k
```

### User Limit

```irc
MODE #general +l 10
```

Remove:

```irc
MODE #general -l
```

### Operator Rights

```irc
MODE #general +o john
```

Remove:

```irc
MODE #general -o john
```

---

# Testing

## Test 1 - Wrong Password

```irc
PASS wrongpass
```

Expected:

```text
Connection refused or authentication error
```

---

## Test 2 - Correct Registration

```irc
PASS secretpass
NICK user1
USER user1 0 * :User One
```

Expected:

```text
User successfully registered
```

---

## Test 3 - Duplicate Nickname

Client 1:

```irc
NICK user1
```

Client 2:

```irc
NICK user1
```

Expected:

```text
Nickname already in use
```

---

## Test 4 - Create Channel

```irc
JOIN #test
```

Expected:

```text
Channel created
User joined
```

---

## Test 5 - Multiple Users Join

Client 1:

```irc
JOIN #test
```

Client 2:

```irc
JOIN #test
```

Expected:

```text
Both users join successfully
```

---

## Test 6 - Private Message

Client 1:

```irc
PRIVMSG user2 :Hello
```

Expected:

```text
user2 receives message
```

---

## Test 7 - Channel Message

```irc
PRIVMSG #test :Hello everyone
```

Expected:

```text
All users in channel receive message
```

---

## Test 8 - Invite Only Channel

Operator:

```irc
MODE #test +i
```

Another user:

```irc
JOIN #test
```

Expected:

```text
Join denied
```

Invite:

```irc
INVITE user2 #test
```

User:

```irc
JOIN #test
```

Expected:

```text
Join successful
```

---

## Test 9 - Channel Password

Operator:

```irc
MODE #test +k 1234
```

User:

```irc
JOIN #test
```

Expected:

```text
Join denied
```

User:

```irc
JOIN #test 1234
```

Expected:

```text
Join successful
```

---

## Test 10 - User Limit

Operator:

```irc
MODE #test +l 2
```

Expected:

```text
Only 2 users allowed
```

Third user:

```irc
JOIN #test
```

Expected:

```text
Channel full
```

---

## Test 11 - Kick User

Operator:

```irc
KICK #test user2 :bye
```

Expected:

```text
user2 removed from channel
```

---

## Test 12 - Give Operator Rights

Operator:

```irc
MODE #test +o user2
```

Expected:

```text
user2 becomes operator
```

---

## Test 13 - Remove Operator Rights

```irc
MODE #test -o user2
```

Expected:

```text
user2 is no longer operator
```

---

## Test 14 - Change Topic

Operator:

```irc
TOPIC #test :Welcome to ft_irc
```

Expected:

```text
Topic updated
```

---

## Test 15 - Disconnect

```irc
QUIT :Leaving
```

Expected:

```text
Client disconnected correctly
```

---

# Testing with Netcat

Start server:

```bash
./ircserv 6667 secretpass
```

Open terminal 1:

```bash
nc localhost 6667
```

Open terminal 2:

```bash
nc localhost 6667
```

Register users:

```irc
PASS secretpass
NICK user1
USER user1 0 * :User One
```

Second client:

```irc
PASS secretpass
NICK user2
USER user2 0 * :User Two
```

Join channel:

```irc
JOIN #test
```

Send message:

```irc
PRIVMSG #test :Hello World
```

---

# Technical Choices

* Language: C++98
* Communication: TCP sockets
* Multiplexing: poll()
* No threads used
* Event-driven architecture
* RFC 1459 inspired implementation

---

# Resources

### IRC Documentation

* RFC 1459 – Internet Relay Chat Protocol
* RFC 2810 – IRC Architecture
* RFC 2811 – Channel Management
* RFC 2812 – Client Protocol

### Socket Programming

* Beej's Guide to Network Programming
* Linux Manual Pages (`man socket`, `man poll`, `man bind`, `man listen`, `man accept`)

### C++

* cppreference.com
* cplusplus.com

