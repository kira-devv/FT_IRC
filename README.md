*This project has been created as part of the 42 curriculum by [eabourao] [ahalaoui] [asalaoui].*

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

# Technical Choices

* Language: C++98
* Communication: TCP sockets
* Multiplexing: poll()
* No threads used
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

### AI Usage
* We used AI as an assistant during development. Here is what we used it for:
* Understanding the IRC protocol — we asked it to explain parts of RFC 1459 in simple terms, like how registration works and how channel modes work.
* Debugging — when something was not working, we describe the problem and it helps us find the cause to fix it.

### C++

* cppreference.com
* cplusplus.com
