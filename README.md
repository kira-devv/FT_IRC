*This project has been created as part of the 42 curriculum by [kira-devv] [eabourao] [asalaoui].*

# ChatBox — an IRC server in C++98

> A single-threaded, non-blocking IRC server built on raw TCP sockets and `poll()`.
> Real IRC clients (irssi, HexChat, WeeChat, `nc`) can connect to it, register, join channels, chat, and manage channels as operators.

![C++98](https://img.shields.io/badge/C%2B%2B-98-blue) ![poll](https://img.shields.io/badge/I%2FO-poll()-green) ![RFC 1459](https://img.shields.io/badge/protocol-RFC%201459%20%2F%202812-orange) ![threads](https://img.shields.io/badge/threads-none-lightgrey)

---

## Table of Contents

1. [What is IRC?](#1-what-is-irc)
2. [Demo](#2-demo)
3. [Quick Start](#3-quick-start)
4. [Architecture](#4-architecture)
5. [How a Message Travels Through the Server](#5-how-a-message-travels-through-the-server)
6. [Key Concepts (Learning Part)](#6-key-concepts-learning-part)
7. [Command Reference](#7-command-reference)
8. [Numeric Replies](#8-numeric-replies)
9. [Bonus: Bot & File Transfer](#9-bonus-bot--file-transfer)
10. [Testing the Server](#10-testing-the-server)
11. [Technical Choices & Limitations](#11-technical-choices--limitations)
12. [What We Learned](#12-what-we-learned)
13. [Resources](#13-resources)

---

## 1. What is IRC?

**IRC (Internet Relay Chat)** is a text-based chat protocol created in 1988. It uses a simple **client–server** model:

- A **server** accepts TCP connections and relays messages.
- **Clients** connect, identify themselves with a **nickname**, and talk either:
  - **privately** to another user (`PRIVMSG bob :hi`), or
  - in **channels** — named rooms starting with `#` or `&` (`PRIVMSG #general :hi all`).
- Some users in a channel are **operators** (`@nick`): they can kick, invite, change the topic and set channel **modes**.

Everything is plain text, one command per line, terminated by `\r\n`:

```
[:prefix] COMMAND param1 param2 ... [:trailing parameter with spaces]\r\n
```

```
:alice!alice@localhost PRIVMSG #general :hello everyone
└──────── prefix ─────┘ └command┘ └target┘ └── trailing ──┘
```

**ChatBox** asks us to write the *server* side of this protocol — no client, no server-to-server networking — in C++98, without threads, without forking, and with **all I/O non-blocking through a single `poll()`**.

---

## 2. Demo

Four terminals: the server, two users connected with `nc`, and the bonus bot. Alice creates `#general` (so she becomes its operator), sets a topic and a channel key, Bob joins and chats, and the bot answers `!joke`.

![ChatBox demo session](docs/demo.svg)

> The image was generated from the real output of a local session (`ircserv`, two `nc` clients and `ircbot`).
> 🟧 orange = what the user typed · 🟦 blue = server numeric replies · ⬜ white = messages relayed from other users · 🟨 yellow = server log.

---

## 3. Quick Start

### Requirements

- A C++ compiler supporting `-std=c++98` (`c++`, `g++` or `clang++`)
- `make`
- Linux or macOS
- An IRC client for testing: `nc`, [irssi](https://irssi.org/), [HexChat](https://hexchat.github.io/), WeeChat…

### Build

```bash
make          # builds ./ircserv
make bonus    # builds ./ircbot
make clean    # removes object files
make fclean   # removes object files and binaries
make re       # fclean + all
```

### Run the server

```bash
./ircserv <port> <password>
```

```bash
./ircserv 6667 secretpass
```

| Argument   | Meaning                                                           |
|------------|-------------------------------------------------------------------|
| `port`     | TCP port to listen on (the IRC convention is `6667`)              |
| `password` | Connection password every client must send with `PASS` (no spaces) |

Stop the server with `Ctrl+C` — `SIGINT` is caught, the loop exits and every socket is closed cleanly.

### Connect with `nc` (raw protocol)

```bash
nc -C 127.0.0.1 6667      # -C sends \r\n line endings
```

Then type:

```irc
PASS secretpass
NICK alice
USER alice 0 * :Alice Liddell
JOIN #general
PRIVMSG #general :Hello world!
```

### Connect with irssi

```bash
irssi
/connect 127.0.0.1 6667 secretpass alice
/join #general
```

### Connect with HexChat

1. *Network List* → *Add* → name it `ft_irc`.
2. *Edit* → server `127.0.0.1/6667`, **uncheck** "Use SSL".
3. Set *Server password* to your password, set your nickname.
4. *Connect*, then `/join #general`.

### Run the bonus bot

```bash
./ircbot 127.0.0.1 6667 secretpass   # joins #general automatically
```

---

## 4. Architecture

### File layout

| File              | Responsibility                                                                     |
|-------------------|-------------------------------------------------------------------------------------|
| `main.cpp`        | Argument checks, `SIGINT` handler, creates and runs the `Server`                    |
| `SERVER.hpp/.cpp` | `Server` class: listening socket, `poll()` event loop, accept, read, buffered write |
| `auto.cpp`        | Command parser/dispatcher + registration: `PASS`, `NICK`, `USER`, nick validation  |
| `Client.hpp/.cpp` | `Client` state (fd, nick, user, buffers, flags) + server helpers (broadcast, lookup) |
| `Channel.hpp`, `channel.cpp` | `Channel` state: members, operators, invites, topic, key, modes          |
| `join.cpp`        | `JOIN` — create/join channels, check `+i` `+k` `+l`, send topic & names list         |
| `privmsg.cpp`     | `PRIVMSG` to users/channels, CTCP relay and DCC file-transfer support             |
| `kick.cpp` `invit.cpp` `topic.cpp` `mode.cpp` | Operator commands                                      |
| `part.cpp` `quit.cpp` | Leaving a channel / the server                                               |
| `bot_bonus.cpp`   | Stand-alone bot client (bonus)                                                    |

### Class diagram

```mermaid
classDiagram
    direction LR
    class Server {
        -string password
        -int socket_fd
        -vector~pollfd~ poll_fds
        -map~int, Client~ clients
        -map~string, Channel~ channels
        +Get_socket()
        +run()
        +acceptnewclient()
        -handleClientData(fd)
        -handleSendReady(fd)
        -processCommand(fd, line)
        -handlePASS / NICK / USER()
        -handleJOIN / PART / PRIVMSG / QUIT()
        -handleKICK / INVITE / TOPIC / MODE()
        -sendToClient(fd, msg)
        -sendToChannel(name, msg, exclude)
    }
    class Client {
        -int fd
        -string nickname
        -string username
        -string realname
        -string recv_buffer
        -string send_buffer
        -bool pass_ok
        -bool registered
        +getPrefix() nick!user@localhost
    }
    class Channel {
        -string name
        -string topic
        -string password
        -set~int~ members
        -set~int~ operators
        -set~int~ invited_users
        -bool invite_only
        -bool topic_restricted
        -int user_limit
    }
    Server "1" *-- "many" Client : clients[fd]
    Server "1" *-- "many" Channel : channels[name]
    Channel ..> Client : stores client fds
```

Design decisions:

- **The file descriptor is the identity of a client.** `clients` is a `std::map<int, Client>` keyed by fd, and a `Channel` only stores sets of fds (`members`, `operators`, `invited_users`). There are no pointers between objects, so removing a client can never leave a dangling pointer.
- **Channels are stored by name** in `std::map<std::string, Channel>`; a channel is created on the first `JOIN` and destroyed when its last member leaves.
- **Every protocol command is one `Server::handleXXX` method**, each in its own file, all with the same signature `(int fd, const std::vector<std::string>& params)`.

### The event loop

```
                       ┌──────────────────────────────────────────┐
                       │              poll(poll_fds)              │
                       │  blocks until at least one fd is ready   │
                       └───────────────────┬──────────────────────┘
                                           │
          ┌────────────────────────────────┼──────────────────────────────────┐
          ▼                                ▼                                  ▼
 listening socket POLLIN        client socket POLLIN               client socket POLLOUT
          │                                │                                  │
     accept()                      recv() into recv_buffer             send() the rest of
     fcntl(O_NONBLOCK)             split on "\r\n" / "\n"              send_buffer; when empty
     add to poll_fds               processCommand() per line           remove POLLOUT
     clients[fd] = Client          keep incomplete tail in buffer
                                   recv() == 0 → disconnect
```

One process, one thread, one `poll()`: the server never blocks on a single client, so one slow or silent client cannot freeze the others.

---

## 5. How a Message Travels Through the Server

Example: Alice types `PRIVMSG #general :hi bob!`

```mermaid
sequenceDiagram
    participant A as alice (fd 4)
    participant S as Server
    participant C as Channel #general
    participant B as bob (fd 6)

    A->>S: "PRIVMSG #general :hi bob!\r\n"
    Note over S: poll() → POLLIN on fd 4<br/>recv() → append to recv_buffer
    Note over S: found "\r\n" → extract line<br/>processCommand(): split → ["#general", "hi bob!"]
    S->>S: handlePRIVMSG(): registered? channel exists? alice a member?
    S->>C: getMembers()
    C-->>S: {4, 5, 6}
    S->>B: ":alice!alice@localhost PRIVMSG #general :hi bob!\r\n"
    Note over S,B: sent to every member except the sender (exclude_fd = 4)
```

### 1. Reading and framing

TCP is a **byte stream**, not a message stream. One `recv()` can return half a command, or three commands at once. So each client has a `recv_buffer`:

```
recv() #1 → "PRIVMSG #gen"            buffer = "PRIVMSG #gen"              → no "\r\n" yet, wait
recv() #2 → "eral :hi\r\nJOIN #a\r\n" buffer = "PRIVMSG #general :hi\r\nJOIN #a\r\n"
                                       → run "PRIVMSG #general :hi", run "JOIN #a", buffer = ""
```

This is what the subject's `ctrl+D` test with `nc` checks: sending `com`, `man`, `d\n` in separate pieces must still produce one command.

### 2. Parsing

`processCommand()` splits the line on spaces. The first word is the command; when a parameter starts with `:`, the rest of the line (spaces included) becomes the last parameter:

```
"USER alice 0 * :Alice Liddell"  →  command = "USER", params = ["alice", "0", "*", "Alice Liddell"]
```

The command name is then dispatched to its handler; unknown commands get `421 Unknown command`.

### 3. Writing

`sendToClient()` calls `send()` once. If the kernel only accepts part of the data (the client is slow, its socket buffer is full), the rest is stored in that client's `send_buffer` and `POLLOUT` is added for its fd. When `poll()` says the socket is writable again, `handleSendReady()` sends the rest and removes `POLLOUT` once the buffer is empty. The server never waits for a slow client.

---

## 6. Key Concepts (Learning Part)

### 6.1 Sockets and TCP

A **socket** is a file descriptor that represents a network endpoint. The server sets one up in `Server::Get_socket()`:

| Step | Call | Why |
|------|------|-----|
| 1 | `socket(AF_INET, SOCK_STREAM, 0)` | Create an IPv4 TCP socket |
| 2 | `setsockopt(SO_REUSEADDR)` | Allow restarting on the same port right away (no "Address already in use" during `TIME_WAIT`) |
| 3 | `bind(INADDR_ANY, htons(port))` | Attach it to every network interface on the chosen port. `htons` converts to network byte order (big-endian) |
| 4 | `listen(SOMAXCONN)` | Turn it into a passive socket that queues incoming connections |
| 5 | `accept()` | Pop one connection from the queue → a **new fd** dedicated to that client |

TCP guarantees **ordered, reliable** delivery, but **not message boundaries**. That is why line framing (section 5.1) is needed.

### 6.2 Blocking vs non-blocking I/O

By default `recv()` **blocks** until data arrives. With 100 clients, blocking on one of them would freeze the 99 others. Each client fd is therefore switched to non-blocking mode:

```cpp
fcntl(client_fd, F_SETFL, O_NONBLOCK);
```

A non-blocking call returns immediately; if nothing can be done right now, it returns `-1` instead of waiting.

### 6.3 I/O multiplexing with `poll()`

Instead of one thread per client, **a single `poll()` call watches every fd at once**:

```cpp
struct pollfd { int fd; short events; short revents; };
//                       ↑ what we want   ↑ what happened
```

- `events = POLLIN` → "wake me when there is something to read" (a new connection on the listening socket, data on a client socket).
- `events |= POLLOUT` → "wake me when I can write" (only enabled while a client has pending output).
- `poll(fds, n, -1)` sleeps until at least one fd is ready, then we only touch the ready ones.

The subject requires that **every** read/write goes through `poll()` (or an equivalent); calling `recv`/`send` without `poll` saying the fd is ready is not allowed.

| Approach | Pros | Cons |
|---|---|---|
| Thread per client | Simple sequential code | Forbidden by the subject; needs locks on shared state; heavy |
| `fork()` per client | Isolation | Forbidden; processes can't easily share channels |
| **`poll()` event loop** ✅ | One thread, no locks, scales to many idle clients | Code must be written as a state machine (buffers, flags) |

### 6.4 Client registration state machine

A client must complete **PASS → NICK → USER** before it can use any other command:

```mermaid
stateDiagram-v2
    [*] --> Connected : accept()
    Connected --> PassOK : PASS correct
    Connected --> Connected : PASS wrong → 464
    PassOK --> PassOK : NICK or USER alone
    PassOK --> Registered : both NICK and USER received → 001–004 welcome
    Registered --> Registered : JOIN, PRIVMSG, MODE…
    Registered --> [*] : QUIT / connection closed
```

- `NICK` / `USER` before a valid `PASS` → `451 You have not registered`.
- Any channel command before registration → `451`.
- `PASS`/`USER` after registration → `462 You may not reregister`.
- Nicknames follow RFC rules: 1–9 characters, start with a letter or one of ``[]\`_^{|}``, then letters, digits, specials or `-`. Duplicates get `433`.

### 6.5 Channels and operators

- The **first** user to `JOIN` a channel creates it and becomes its **operator** (shown as `@nick` in the names list).
- On join, the user gets a `JOIN` broadcast, the topic (`332`) if one is set, and the member list (`353` + `366`).
- When the last member leaves, the channel is deleted.

### 6.6 Channel modes

| Mode | Meaning | Parameter | Checked in |
|------|---------|-----------|------------|
| `i` | Invite-only: only invited users can join | — | `JOIN` → `473` |
| `t` | Only operators can change the topic (**on by default**) | — | `TOPIC` → `482` |
| `k` | Channel key (password) | `+k <key>` | `JOIN` → `475` |
| `o` | Give/take operator privilege | `<nick>` | — |
| `l` | Maximum number of members | `+l <n>` (n > 0) | `JOIN` → `471` |

Several modes can be combined in one command, with their parameters in order:

```irc
MODE #general +kl s3cr3t 10
MODE #general +o-t bob
```

### 6.7 IRC message format & numeric replies

Messages relayed from users carry a **prefix** identifying the sender, `:nick!user@host`, so clients can display who said what. Replies from the server carry a **3-digit numeric** code (`001`, `433`, `482`…) that clients understand regardless of language — see [section 8](#8-numeric-replies).

### 6.8 Signals and clean shutdown

`SIGINT` (`Ctrl+C`) sets a `volatile bool g_stop`. `poll()` gets interrupted, the loop checks `g_stop` and exits, and the `Server` destructor closes every client socket and the listening socket — no leaked fds.

---

## 7. Command Reference

| Command   | Syntax                                     | Who        | Description |
|-----------|--------------------------------------------|------------|-------------|
| `PASS`    | `PASS <password>`                          | anyone     | Authenticate with the server password (must be first) |
| `NICK`    | `NICK <nickname>`                          | after PASS | Set or change the nickname (change is broadcast to shared channels) |
| `USER`    | `USER <username> 0 * :<realname>`          | after PASS | Set username and real name |
| `JOIN`    | `JOIN <#chan>[,<#chan>…] [<key>[,<key>…]]` | registered | Join or create one or several channels |
| `PART`    | `PART <#chan>[,<#chan>…] [:<reason>]`      | member     | Leave channels |
| `PRIVMSG` | `PRIVMSG <nick\|#chan>[,…] :<text>`        | registered | Send to a user or to every other member of a channel |
| `TOPIC`   | `TOPIC <#chan> [:<new topic>]`             | member / op if `+t` | View or change the topic |
| `INVITE`  | `INVITE <nick> <#chan>`                    | member / op if `+i` | Invite a user to a channel |
| `KICK`    | `KICK <#chan> <nick> [:<reason>]`          | operator   | Remove a user from a channel |
| `MODE`    | `MODE <#chan> [<+/-modes> [params…]]`      | op to change | View or change channel modes `i t k o l` |
| `QUIT`    | `QUIT [:<reason>]`                         | anyone     | Disconnect; other members of your channels are notified |

Example session:

```irc
PASS secretpass
NICK alice
USER alice 0 * :Alice
JOIN #general,#dev
TOPIC #general :Welcome to ft_irc
MODE #general +i
INVITE bob #general
MODE #general +o bob
PRIVMSG bob :you're operator now
KICK #general eve :spamming
PART #dev :bye
QUIT :see you
```

---

## 8. Numeric Replies

| Code | Name | When |
|------|------|------|
| `001`–`004` | RPL_WELCOME … RPL_MYINFO | Registration completed |
| `324` | RPL_CHANNELMODEIS | `MODE #chan` with no changes |
| `331` / `332` | RPL_NOTOPIC / RPL_TOPIC | Topic query, or on join |
| `341` | RPL_INVITING | Invite sent |
| `353` / `366` | RPL_NAMREPLY / RPL_ENDOFNAMES | Member list on join |
| `401` | ERR_NOSUCHNICK | Target nickname not found |
| `403` | ERR_NOSUCHCHANNEL | Channel does not exist / invalid name |
| `421` | ERR_UNKNOWNCOMMAND | Command not implemented |
| `431` / `432` / `433` | No nickname / Erroneous nickname / Nickname in use | `NICK` errors |
| `441` | ERR_USERNOTINCHANNEL | Kick target not in the channel |
| `442` | ERR_NOTONCHANNEL | You are not in that channel |
| `443` | ERR_USERONCHANNEL | Invite target already in the channel |
| `451` | ERR_NOTREGISTERED | Command used before registration |
| `461` | ERR_NEEDMOREPARAMS | Missing parameters |
| `462` | ERR_ALREADYREGISTRED | `PASS`/`USER` sent twice |
| `464` | ERR_PASSWDMISMATCH | Wrong server password |
| `471` / `473` / `475` | Channel full (`+l`) / invite only (`+i`) / bad key (`+k`) | `JOIN` refused |
| `482` | ERR_CHANOPRIVSNEEDED | Operator privilege required |

---

## 9. Bonus: Bot & File Transfer

### IRC bot (`ircbot`)

A separate program (`bot_bonus.cpp`) that is an ordinary **client** of our server. It connects, registers as `IRCBot`, joins `#general` and replies to commands in the channel:

| Command  | Reply |
|----------|-------|
| `!help`  | List of commands |
| `!hello` | A random greeting |
| `!joke`  | A random programming joke |
| `!time`  | Current server time |
| mentions `IRCBot` | "Yes, `<nick>`? Try !help…" |

It shows the other side of the protocol: building the client registration sequence and parsing `:nick!user@host PRIVMSG #chan :text` lines.

### File transfer (DCC)

File transfer in IRC does not go through the server: clients use **DCC** (Direct Client-to-Client). The sender's client puts a special **CTCP** message inside a `PRIVMSG`, wrapped in `\x01` bytes:

```
PRIVMSG bob :\x01DCC SEND file.txt <ip-as-uint32> <port> <size>\x01
```

The server only relays it (`handleCTCP` in `privmsg.cpp`); the two clients then open a direct TCP connection. Because this project is tested locally, the server rewrites the IP to `127.0.0.1` (`2130706433`). Try it with HexChat: `/dcc send bob ./file.txt`.

---

## 10. Testing the Server

**Partial commands** (subject requirement) — in `nc`, type a piece of a command and press `Ctrl+D` to send it without a newline:

```
$ nc -C 127.0.0.1 6667
PASS sec^D ret^D
           ← (press Enter) server receives "PASS secret" as one command
```

**Several clients at once** — open several terminals with `nc` or irssi and check that messages are delivered to everyone in the channel.

**Operator rules:**

```irc
# as bob (not an operator)
KICK #general alice          → 482 You're not channel operator
TOPIC #general :hacked       → 482 (because +t is on by default)
# as alice (operator)
MODE #general +l 2           → a 3rd user gets 471 on JOIN
MODE #general +k s3cr3t      → JOIN #general without the key → 475
MODE #general +i             → JOIN without an INVITE → 473
```

**Errors and edge cases:** wrong password (`464`), duplicate nickname (`433`), commands before registration (`451`), unknown command (`421`), killing a client brutally (`Ctrl+C` on `nc`) while others stay connected.

**Memory and fds:**

```bash
valgrind --leak-check=full --track-fds=yes ./ircserv 6667 secretpass
```

---

## 11. Technical Choices & Limitations

| Choice | Reason |
|--------|--------|
| C++98, `-Wall -Wextra -Werror` | Required by the subject |
| `poll()` with a single loop | Required non-blocking design; one thread means no locks and no race conditions |
| `std::map<int, Client>` keyed by fd | O(log n) lookup from the fd that `poll()` reports |
| Channels store fds, not pointers | Erasing a client can't create dangling pointers |
| Per-client `recv_buffer` / `send_buffer` | Handle partial reads and partial writes correctly |
| Accept both `\r\n` and `\n` | Works with strict clients and with plain `nc` |

Out of scope (not required by the subject):

- Server-to-server links, services (NickServ…), TLS.
- User modes (`MODE <nick> …`), `NOTICE`, `WHO`, `WHOIS`, `LIST`, `NAMES`, `PING`/`PONG`.
- The host part of the prefix is always `localhost`.

---

## 12. What We Learned

- **Network programming from scratch**: how `socket`, `bind`, `listen`, `accept`, `recv`, `send` fit together, and what byte order (`htons`) means.
- **Event-driven design**: writing a server as a loop reacting to events instead of sequential code, and why it scales better than one-thread-per-client for chat-like workloads.
- **TCP is a stream**: never assume one `recv()` equals one message; always buffer and frame.
- **Back-pressure**: a `send()` can be partial, so output must be buffered and resumed with `POLLOUT`.
- **Reading an RFC**: turning RFC 1459 / 2812 into code — message grammar, numeric replies, edge cases — and testing against real clients that are strict about the format.
- **State management**: tracking registration, membership, operator rights and invites consistently, and cleaning every structure when a client leaves.
- **Teamwork**: splitting the work by command (each handler in its own file) on top of a shared core (`Server`, `Client`, `Channel`).

---

## 13. Resources

**Protocol**
- [RFC 1459 — Internet Relay Chat Protocol](https://datatracker.ietf.org/doc/html/rfc1459)
- [RFC 2812 — IRC: Client Protocol](https://datatracker.ietf.org/doc/html/rfc2812)
- [Modern IRC documentation](https://modern.ircdocs.horse/)
- [CTCP / DCC specification](https://modern.ircdocs.horse/ctcp)

**Networking**
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- `man 2 socket`, `man 2 poll`, `man 2 accept`, `man 2 recv`, `man 2 send`, `man 2 fcntl`

**C++**
- [cppreference.com](https://en.cppreference.com/)
- [cplusplus.com](https://cplusplus.com/)

**Use of AI**: AI tools were used to help structure and write this README and to generate the demo screenshot from real session logs.
