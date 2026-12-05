*This project has been created as part of the 42 curriculum by anfiorit, uzyberaj, sbouhali.*

# ft_irc

## Description

`ircserv` is an IRC server written in C++98. It handles multiple clients at the same time with a single `poll()` loop and non-blocking sockets, without forking.

Features (mandatory part):

- Connection password, nickname and username registration
- Private messages between users
- Channels: messages sent to a channel are forwarded to every other member
- Channel operators and regular users
- Operator commands: `KICK`, `INVITE`, `TOPIC` and `MODE` (`i`, `t`, `k`, `o`, `l`)

Server-to-server communication is not implemented, as required by the subject.

## Instructions

### Build

```sh
make        # builds ./ircserv
make clean  # removes object files
make fclean # removes object files and the binary
make re     # rebuilds from scratch
```

### Run

```sh
./ircserv <port> <password>
```

- `port`: the port the server listens on (all network interfaces)
- `password`: the password every client must send with `PASS`

### Connect with the reference client (irssi)

`irssi` is the reference client. It speaks the IRC protocol on its own: it negotiates capabilities, sends the password, then registers a nickname and a username.

Start the server in one terminal, then in another:

```text
irssi
/connect 127.0.0.1 6667 pw
/join #42
```

`/connect` opens the connection. The host `127.0.0.1` is this machine, `6667` is the port passed to `ircserv`, and `pw` is the password. Once the server replies with numeric `001`, the client is registered. `/join #42` enters the channel. The first user to join becomes its operator. `/quit` closes the connection.

Start the server in one terminal, then in another:

```text
irssi
/set nick alice
/set user_name alice
/set real_name Alice
/connect 127.0.0.1 6667 pw
/join #42
```

`/set nick` is the visible nickname (`NICK`). `/set user_name` is the username in the prefix `alice!alice@127.0.0.1`. `/set real_name` is the real name sent with `USER`. Set them before connecting: `irssi` sends them itself.

`/connect` opens the connection. `127.0.0.1` is this machine, `6667` is the port passed to `ircserv`, and `pw` is the password, sent with `PASS`. Once the server replies with numeric `001`, the client is registered.

`/join #42` enters the channel. The first user to join becomes its operator. `/nick bob` changes the nickname once connected. `/quit` closes the connection.

### Connect with nc

`nc` (netcat) is a raw TCP client. It does not know IRC: each line you type is sent as-is, and the server's reply is printed unchanged. The `-C` flag ends each line with `\r\n`, which is what the IRC protocol uses.

```sh
nc -C 127.0.0.1 6667
```

Registration takes three commands, in any order, as long as `PASS` carries the right password:

```text
PASS pw
NICK alice
USER alice 0 * :Alice
```

- `PASS` checks the password given on the server command line. A wrong password closes the connection (`464`).
- `NICK` sets the visible name. It must be unique, ignoring case.
- `USER` sets the username and the real name. The real name is the trailing parameter, after `:`. The `0` and `*` are unused historical fields.

When all three have been accepted, the server sends numerics `001` to `004`. That welcome is the sign that the client is registered.

`PING` checks that the connection is alive. The server answers with the same token:

```text
PING hello
```

```text
:ircserv PONG ircserv :hello
```

### Talking on a channel

Open a second client (another `nc`, or `irssi`) and register it the same way, with a different nickname. Both clients then join the same channel:

```text
JOIN #42
```

The server confirms the join, sends the member list (`353`, the operator is prefixed with `@`) and closes the list (`366`).

A message sent to the channel is delivered to every other member. The sender does not receive a copy.

```text
PRIVMSG #42 :hello
```

The same command with a nickname instead of a channel sends a private message to that user only:

```text
PRIVMSG bob :hello
```

The text after `:` may contain spaces (`PRIVMSG #42 :hello everyone`). With no target the server replies `411`. With no text it replies `412`. An unknown nickname is `401`. A channel the sender has not joined is `404`.

### Channel operators

The first client to join a channel is its operator. Operator commands are `KICK`, `INVITE`, `TOPIC` and `MODE`. A member who is not an operator receives `482`.

With `alice` operator of `#42` and `bob` a regular member:

```text
KICK #42 bob :reason
```

`bob` and the other members receive the `KICK`. `bob` is no longer in the channel. The same command typed by `bob` before he is operator returns `482`.

```text
INVITE charlie #42
```

Only an operator can invite. `charlie` receives `INVITE`, and `alice` receives numeric `341`.

`TOPIC` without a new text shows the current topic (`332`, or `331` when none is set). With a new text, any member can change it, until mode `+t` reserves that to operators:

```text
TOPIC #42
TOPIC #42 :welcome
MODE #42 +t
```

`MODE` without a mode letter shows the current modes (`324`). The channel key is included for operators only.

```text
MODE #42 +i
MODE #42 +t
MODE #42 +k secret
MODE #42 +l 2
MODE #42 +o bob
```

- `+i` makes the channel invite-only. A client who was not invited receives `473`.
- `+t` restricts the topic to operators.
- `+k` sets the key. `JOIN #42` then fails with `475`. `JOIN #42 secret` enters.
- `+l` sets the member limit. A join above it fails with `471`.
- `+o` gives operator status. The sign `-` removes a mode: `MODE #42 -i`, `MODE #42 -o bob`.

A mode letter the server does not know returns `472`.

### Partial lines

A command is complete only when its line ending arrives. Bytes received before that stay in the client's input buffer, and the server keeps serving every other connection in the meantime.

`Ctrl+D` (the Control key, not Command) sends what you have typed without pressing Enter. On macOS, do this without `-C`: with `-C`, `nc` ends the line on each `Ctrl+D`, so each fragment is delivered as its own command. `Ctrl+D` on an empty line closes `nc`.

Register first, then type `com`, press `Ctrl+D`, type `man`, press `Ctrl+D`, type `d`, and press Enter. Nothing is answered after the first two fragments. The third completes the word, and the server replies once, with `421` for the unknown command `COMMAND`.

While the first client is paused mid-line, the second one still gets an answer:

```text
PING bob
```

### A client that disappears

`Ctrl+C` in an `nc` window closes that connection. The server drops the client and keeps running. Another registered client can still send `PING`, and a new `nc` can still register.

The same is true if the connection is closed in the middle of a line. Type `PRI` without Enter, then `Ctrl+C`. Those letters are discarded with the client. They do not block the server.

### A client that stops reading

`Ctrl+Z` suspends `nc` without closing the socket: the client stays connected but no longer reads. The shell prints `Stopped`. Messages sent to that client are kept and delivered when it resumes.

From the other client, already in the same channel:

```text
PRIVMSG #42 :one
PRIVMSG #42 :two
PRIVMSG #42 :three
```

The server does not wait for the suspended client. `fg` in its terminal resumes `nc`, which then prints the messages it missed.

## Resources

- [RFC 1459 — Internet Relay Chat Protocol](https://datatracker.ietf.org/doc/html/rfc1459)
- [RFC 2812 — Internet Relay Chat: Client Protocol](https://datatracker.ietf.org/doc/html/rfc2812)
- [Modern IRC Client Protocol (ircdocs)](https://modern.ircdocs.horse/)
- [irssi documentation](https://irssi.org/documentation/)
- `man 2 poll`, `man 2 socket`, `man 2 accept`, `man 2 recv`, `man 2 send`

### AI usage

AI tools were used as a support to learn the project and find information: looking up the IRC protocol, `poll` and irssi, and understanding how the parts of the server fit together. They also helped review the wording of this README and gather the references listed above.
