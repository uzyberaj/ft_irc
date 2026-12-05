<p align="left">
  <a href="#--------ft_irc--">🇬🇧 English</a> |
  <a href="#--------ft_irc---1">🇫🇷 Français</a>
</p>

<h1 align="center">
  <br>
  <img src="https://i.ibb.co/5hcPPcGd/logo-ft-irc.png" alt="ft_irc" width="150">
  <br>
  ft_irc
  <br>
</h1>

<h4 align="center"><em>Rank 05 — An IRC server in C++98: one poll() loop, non-blocking sockets, channels and operators.</em></h4>

<p align="center">
  <img src="https://img.shields.io/badge/commands-14-orange">
  <img src="https://img.shields.io/badge/C%2B%2B-100%25-blue">
  <img src="https://img.shields.io/badge/Grade-100%2F100-brightgreen">
  <img src="https://img.shields.io/badge/standard-C%2B%2B98-informational">
</p>

<p align="center">
  <a href="./subject.md">Subject</a> |
  <a href="#-project-overview">Overview</a> •
  <a href="#-code-architecture-and-organization">Architecture</a> •
  <a href="#-operating">Operating</a> •
  <a href="#%EF%B8%8F-compiling-and-testing">Compiling</a>
</p>

---

## 📌 **Project overview**

**ft_irc** is the network project of the 42 Common Core. The goal is to write an **IRC server** that a real IRC client can connect to. The reference client is **irssi**.

The binary is called `ircserv`. It handles every client at the same time with **a single `poll()` loop** and **non-blocking sockets**, without `fork()` and without threads. All code complies with **C++98**.

Server-to-server communication is not required by the subject and is not implemented. Only the mandatory part was done.

### 1. Network layer ✅

* One listening socket on **all interfaces** (`INADDR_ANY`), on the port given on the command line
* Every socket is switched to non-blocking with `fcntl(fd, F_SETFL, O_NONBLOCK)`, the only form allowed by the subject
* **One** `poll()` in the whole project. `accept`, `recv` and `send` are only called on a file descriptor that `poll()` reported ready
* Each client has an **input buffer** (partial commands wait for their `\n`) and an **output buffer** (a slow client never blocks the server)
* `Ctrl+C` stops the server cleanly. Every socket is closed and nothing leaks

### 2. Registration ✅

* A client must send `PASS`, `NICK` and `USER`, in any order. A wrong password closes the connection
* When all three are accepted, the server sends the welcome numerics `001` to `004`
* Before that, only `PASS` `NICK` `USER` `CAP` `PING` `PONG` `QUIT` are accepted. Anything else returns `451`
* Nicknames are unique, **case-insensitive**, and checked against the RFC character set

### 3. Messages ✅

* `PRIVMSG` to a nickname: private message to that user only
* `PRIVMSG` to a channel: the message goes to every member **except the sender**
* `NICK` and `QUIT` are announced **once** to every user who shares at least one channel with the sender

### 4. Channels and operators ✅

* `JOIN` creates the channel if needed. The first member becomes its **operator** (`@` in the name list)
* `JOIN` and `PART` accept several channels separated by commas (`JOIN #a,#b key1,key2`)
* Operator commands: `KICK`, `INVITE`, `TOPIC`, `MODE`
* Channel modes: `i` (invite-only), `t` (topic reserved to operators), `k` (key), `o` (operator), `l` (member limit)
* An empty channel is deleted

### Error handling ⚠️

Startup errors are printed on **standard error**, and the program returns `1`.

| Output | When |
|--------|------|
| `Usage: ./ircserv <port> <password>` | Wrong number of arguments |
| `Error: port must be a number between 1 and 65535` | Port that is not a plain number, or out of range |
| `Error: password cannot be empty` | Empty password |
| `Error: cannot listen on this port (already in use?)` | `bind()` or `listen()` failed. Thrown by the `Server` constructor and caught in `main` |

Once the server runs, a client error never stops it. The server answers with an IRC **numeric reply**:

| Code | Name | When |
|------|------|------|
| `401` | `ERR_NOSUCHNICK` | Unknown nickname (`PRIVMSG`, `INVITE`, `KICK`, `MODE +o`) |
| `403` | `ERR_NOSUCHCHANNEL` | Unknown channel |
| `404` | `ERR_CANNOTSENDTOCHAN` | `PRIVMSG` to a channel the sender has not joined |
| `411` / `412` | `ERR_NORECIPIENT` / `ERR_NOTEXTTOSEND` | `PRIVMSG` without a target, or without text |
| `421` | `ERR_UNKNOWNCOMMAND` | Command the server does not know |
| `431` / `432` / `433` | Nickname errors | No nickname, invalid nickname, nickname already in use |
| `441` / `442` / `443` | Membership errors | Target not on the channel, sender not on the channel, target already on the channel |
| `451` | `ERR_NOTREGISTERED` | Command sent before registration |
| `461` | `ERR_NEEDMOREPARAMS` | Missing parameter |
| `462` | `ERR_ALREADYREGISTERED` | `PASS` or `USER` after registration |
| `464` | `ERR_PASSWDMISMATCH` | Wrong password. The connection is closed |
| `471` / `473` / `475` | Join errors | Channel full (`+l`), invite-only (`+i`), wrong key (`+k`) |
| `472` | `ERR_UNKNOWNMODE` | Unknown mode letter |
| `476` | `ERR_BADCHANMASK` | Channel name that does not start with `#` or `&` |
| `482` | `ERR_CHANOPRIVSNEEDED` | Operator command sent by a regular member |

---

## 📂 **Code architecture and organization**

```
ft_irc/
├── subject.md                project subject
├── evaluation_sheet.md       evaluation sheet
└── ft_irc/
    ├── README.md             README required by the subject
    ├── Makefile              builds ./ircserv
    ├── includes/
    │   ├── Server.hpp        poll() loop + API used by the commands
    │   ├── Client.hpp        one connection: identity, state, buffers
    │   ├── Channel.hpp       channel data: members, operators, modes
    │   ├── Message.hpp       a parsed IRC line
    │   ├── Commands.hpp      one handler per command + handleLine()
    │   └── Utils.hpp         ircLower()
    └── srcs/
        ├── main.cpp          argument checks, Server, run()
        ├── Server.cpp
        ├── Client.cpp
        ├── Channel.cpp
        ├── Message.cpp       parseMessage()
        ├── Dispatcher.cpp    handleLine(): parse → check → dispatch
        ├── Utils.cpp
        └── commands/         one file per command
            ├── Cap.cpp   Ping.cpp   Pong.cpp   Quit.cpp
            ├── Pass.cpp  Nick.cpp   User.cpp
            ├── Privmsg.cpp  Topic.cpp  Invite.cpp
            └── Join.cpp  Part.cpp   Kick.cpp   Mode.cpp
```

Each command is a **free function in its own file**.

#### 🔹 `Server`

The network loop is private. The commands only use the public API below.

| Method | Description |
|--------|-------------|
| `Server(port, password)` | Installs the signal handlers and opens the listening socket. Throws if the port cannot be used |
| `run()` | The `poll()` loop. Returns on `SIGINT` / `SIGQUIT` |
| `sendTo(client, line)` | Appends `\r\n` and queues the line in the client's output buffer. Never calls `send()` |
| `sendNumeric(client, code, params)` | Builds `:ircserv <code> <nick or *> <params>` |
| `sendToChannel(channel, line, except)` | Sends to every member, except `except` (`NULL` = everyone) |
| `sendToNeighbours(client, line, includeSelf)` | Sends **once** to every client sharing a channel. Used by `NICK` and `QUIT` |
| `disconnect(client, reason)` | The only way to cut a client: `QUIT` to the neighbours, removal from every channel, `ERROR`, then `markClosing()` |
| `findClientByNick(nick)` / `findChannel(name)` | Case-insensitive lookups. `NULL` if absent |
| `createChannel(name)` / `removeChannelIfEmpty(name)` | Creates a channel, or deletes it when it has no member left |

#### 🔹 `Client`

| Method | Description |
|--------|-------------|
| `getNick()` / `getUser()` / `getRealname()` | Identity sent with `NICK` and `USER` |
| `hasPassed()` / `isRegistered()` | Registration state |
| `getPrefix()` | `nick!user@host`, put in front of every relayed message |
| `appendInput()` / `extractLine()` | Input buffer. `extractLine` returns one complete line, without `\r\n` |
| `queueOutput()` / `hasPendingOutput()` | Output buffer, emptied by the network loop |
| `markClosing()` / `isClosing()` | Deferred close: the socket is closed once the output buffer is empty |

`Client` is stored **by value** in `std::map<int, Client>`, with the fd as key. Its destructor does not close the fd: only the loop does.

#### 🔹 `Channel`

Pure data. A `Channel` never sends anything on the network.

| Method | Description |
|--------|-------------|
| `addMember()` / `removeMember()` / `isMember()` | Members, stored in a `std::set<Client*>` |
| `addOperator()` / `removeOperator()` / `isOperator()` | Operators. Removing a member also removes their operator status |
| `addInvite()` / `isInvited()` | Invitations for `+i`. An invitation is used up by the `JOIN` |
| `getTopic()` / `setTopic()` | Topic. `""` means no topic |
| `setInviteOnly()` / `setTopicRestricted()` / `setKey()` / `setLimit()` | Modes `i`, `t`, `k`, `l`. `""` removes the key, `0` removes the limit |
| `getModeString()` | Ready-made answer for `324`, e.g. `+itkl secret 10` |
| `getNamesList()` | Ready-made answer for `353`, e.g. `@alice bob` |

#### 🔹 `Message` and the dispatcher

| Function | Description |
|----------|-------------|
| `parseMessage(line, msg)` | Splits a line into `prefix`, `command` (upper case) and `params` |
| `handleLine(server, client, line)` | Parses, checks registration (`451`), calls the handler, or answers `421` |

#### 🔹 Commands

| Command | Syntax | Main replies |
|---------|--------|--------------|
| `PASS` | `PASS <password>` | `461` `462` `464` |
| `NICK` | `NICK <nickname>` | `431` `432` `433` |
| `USER` | `USER <user> 0 * :<real name>` | `461` `462` |
| `PING` / `PONG` | `PING <token>` | `PONG` with the same token, `409` |
| `PRIVMSG` | `PRIVMSG <nick or #channel> :<text>` | `401` `403` `404` `411` `412` |
| `JOIN` | `JOIN <#chan>{,<#chan>} [<key>{,<key>}]` | `JOIN`, `332` `353` `366`, `471` `473` `475` `476` |
| `PART` | `PART <#chan>{,<#chan>} [:<reason>]` | `403` `442` |
| `KICK` | `KICK <#chan> <nick> [:<reason>]` | `401` `403` `441` `442` `482` |
| `INVITE` | `INVITE <nick> <#chan>` | `341` `401` `403` `442` `443` `482` |
| `TOPIC` | `TOPIC <#chan> [:<topic>]` | `331` `332` `442` `482` |
| `MODE` | `MODE <#chan> [<+/-modes> [<params>]]` | `324` `441` `472` `482` |
| `QUIT` | `QUIT [:<reason>]` | `ERROR`, `QUIT` to the neighbours |
| `CAP` | `CAP LS` / `CAP REQ` | Empty list / `NAK` |

---

## 🏛 **Operating**

### 🔸 **One `poll()` for everything**

`poll()` watches the listening socket and every client socket at once. It sleeps until at least one of them is ready. Each turn of the loop does four things:

```text
1. updatePollEvents()    POLLIN for everyone, POLLOUT only if output is waiting
2. poll()                sleeps until a socket is ready
3. for each ready fd     listening socket → accept()
                         client socket    → recv() and/or send()
4. closeFinishedClients() closes clients marked to close whose output is empty
```

`POLLOUT` is only requested when a client has something to receive. Otherwise `poll()` would report every socket as writable and return immediately, again and again.

That is why `sendTo()` is so simple: it only fills a buffer. On the next turn the client is watched for writing, and `writeTo()` sends what it can.

The server never reads `errno` after `accept`, `recv` or `send`. It decides on the return value: `-1` or `0` means the connection is lost.

### 🔸 **Partial commands: the input buffer**

TCP is a stream, not a list of messages. One `recv()` can return half a command, or three commands at once.

Bytes are appended to the client's input buffer. `extractLine()` only returns a line once its `\n` has arrived, and removes the `\r` before it:

```text
recv → "com"        buffer: "com"            → no line
recv → "man"        buffer: "comman"         → no line
recv → "d\r\n"      buffer: "command\r\n"    → line "command" → 421
```

Meanwhile the server keeps serving every other client.

An IRC line is at most **512 bytes**, `\r\n` included. If more than 512 bytes wait without a `\n`, the client is disconnected (`Input line too long`). Its buffer cannot grow until the server runs out of memory.

### 🔸 **Slow clients: the output buffer**

`send()` on a non-blocking socket may send only part of the data. `writeTo()` removes what left, and the rest waits for the next `POLLOUT`.

A client suspended with `Ctrl+Z` stops reading. Its socket fills up, `poll()` no longer reports it writable, and its output buffer grows. The server does not wait for it. When the client resumes, it receives everything it missed. The output buffer is not capped for that reason.

### 🔸 **Deferred disconnection**

A client is never closed in the middle of a command. `disconnect()` works in a fixed order:

1. Send `QUIT` to the neighbours **while the client is still in its channels**. Otherwise `sendToNeighbours` would find nobody.
2. Remove it from every channel and every invitation list, and delete the channels left empty. No `Channel` keeps a pointer to a closed client.
3. Queue `ERROR :Closing Link: …`, then call `markClosing()`.

The `close()` comes later, in `closeFinishedClients()`, once the `ERROR` message has been sent. The `Client&` used by the current command stays valid until the command returns. Calling `disconnect()` twice does nothing.

Indices in `_pollFds` also stay valid during the loop: nothing is erased while it is being walked.

### 🔸 **Parsing an IRC line**

```text
:nick!user@host PRIVMSG #42 :hello everyone
```

| Field | Value |
|-------|-------|
| `prefix` | `nick!user@host` (clients usually send none) |
| `command` | `PRIVMSG`, always converted to upper case |
| `params` | `["#42", "hello everyone"]` |

The parameter after ` :` is the **last** one and may contain spaces. `PRIVMSG bob :` gives an empty text (`412`). `PRIVMSG bob` gives no text at all (`412` too).

The dispatcher looks the command up in a `std::map<std::string, CommandHandler>`. Every handler has the same signature:

```cpp
typedef void (*CommandHandler)(Server& server, Client& client, const Message& msg);
```

After each command, if the client is not registered yet, `tryRegister()` checks whether `PASS`, `NICK` and `USER` are now all accepted, and sends `001` to `004`.

### 🔸 **Case-insensitive names**

`Alice` and `alice` are the same nickname. `#Salon` and `#salon` are the same channel.

Names are **stored as typed**, for display, and **compared** through `ircLower()`. Channels are kept in a `std::map` whose key is the lower-case name, so a lookup is a single `find()`.

### 🔸 **Channel modes**

| Mode | Parameter | Effect |
|------|-----------|--------|
| `+i` / `-i` | — | Invite-only. `JOIN` without an invitation fails with `473` |
| `+t` / `-t` | — | Only operators can change the topic |
| `+k` / `-k` | key | `JOIN` needs the key, otherwise `475` |
| `+o` / `-o` | nickname | Gives or removes operator status |
| `+l` / `-l` | limit | `JOIN` above the limit fails with `471` |

Several letters can be combined: `MODE #42 +itk secret`. Parameters are taken in order. The change actually applied is announced to the whole channel, e.g. `:alice!alice@127.0.0.1 MODE #42 +itk secret`.

`MODE #42` alone shows the current modes (`324`). The key is only shown to operators. Others see `*`.

### 🔸 **Signals**

| Signal | Behaviour |
|--------|-----------|
| `SIGINT` (`Ctrl+C`), `SIGQUIT` (`Ctrl+\`) | The handler only sets a `volatile sig_atomic_t` flag. `run()` sees it and returns. The destructor closes every socket |
| `SIGPIPE` | Ignored. Without that, a `send()` to a client that has just left would kill the whole server. `send()` returns `-1` instead, and that client is disconnected |

`MSG_NOSIGNAL` is not used: it does not exist on macOS.

### 🔸 **What irssi expects**

irssi sends a few commands the subject does not ask for. The server answers just enough for the client to carry on:

| irssi sends | The server answers | Why |
|-------------|--------------------|-----|
| `CAP LS 302` | `CAP * LS :` | Empty capability list. irssi sends `CAP END` and registers |
| `WHO #42` | `315` | End of the list. Otherwise irssi shows `421` after each join |
| `MOTD` | `422` | No message of the day |
| `MODE #42 b` | `368` | End of the ban list. Bans are not implemented |

---

## ⚙️ **Compiling and testing**

### 🔧 Compiling

The `Makefile` is in the `ft_irc/` folder.

```bash
cd ft_irc
make        # builds ./ircserv
make clean  # removes the object files (obj/)
make re     # full rebuild
make fclean # removes the object files and the binary
```

Compiler flags: `c++ -Wall -Wextra -Werror -std=c++98`

Object files go to `obj/`. `-MMD -MP` generates the header dependencies, so editing a `.hpp` rebuilds the files that include it.

---

### ▶️ Use and execution

- #### ✅ Starting the server

  ```bash
  ./ircserv <port> <password>
  ./ircserv 6667 pw
  ```

  The server prints `ircserv: listening on all interfaces`. `Ctrl+C` stops it with `ircserv: shutting down`.

- #### ✅ With irssi (reference client)

  ```text
  irssi
  /set nick alice
  /set user_name alice
  /set real_name Alice
  /connect 127.0.0.1 6667 pw
  /join #42
  ```

  irssi sends `CAP`, `PASS`, `NICK` and `USER` by itself. Numeric `001` means the client is registered. The first user to join `#42` becomes its operator. `/quit` closes the connection.

- #### ✅ With nc (raw TCP)

  `nc` does not know IRC: each line is sent as typed. `-C` ends each line with `\r\n`.

  ```bash
  nc -C 127.0.0.1 6667
  ```

  ```text
  PASS pw
  NICK alice
  USER alice 0 * :Alice
  ```

  The server answers with `001` to `004`. Then:

  ```text
  PING hello                → :ircserv PONG ircserv :hello
  JOIN #42                  → JOIN, 353 (@alice), 366
  PRIVMSG #42 :hello        → to every other member
  PRIVMSG bob :hi           → to bob only
  TOPIC #42 :welcome
  MODE #42 +itk secret
  MODE #42 +l 2
  INVITE charlie #42        → 341
  KICK #42 bob :bye
  QUIT :see you
  ```

- #### ✅ Partial command

  Register first. Then type `com`, press `Ctrl+D`, type `man`, press `Ctrl+D`, type `d` and press `Enter`.

  Nothing is answered after the first two fragments. The third one completes the line, and the server answers once with `421 COMMAND`. Another client still gets answers in the meantime.

  On macOS, do this test **without `-C`**: with `-C`, each `Ctrl+D` ends the line and every fragment becomes its own command.

- #### ✅ Client that disappears

  `Ctrl+C` in an `nc` window closes that connection. The server removes the client, tells its channels with `QUIT`, and keeps running. Letters typed without `Enter` before `Ctrl+C` are thrown away with the client.

- #### ✅ Client that stops reading

  `Ctrl+Z` suspends `nc` without closing the socket. From another client in the same channel:

  ```text
  PRIVMSG #42 :one
  PRIVMSG #42 :two
  PRIVMSG #42 :three
  ```

  The server does not wait. `fg` resumes `nc`, which then prints the three messages.

- #### ✅ Leaks

  ```bash
  leaks -atExit -- ./ircserv 6667 pw
  ```

  Stop the server with `Ctrl+C`. `Client` and `Channel` are stored by value in `std::map`: there is no `new`, so nothing to `delete`.

---

<h1 align="center">
  <br>
  <img src="https://i.ibb.co/5hcPPcGd/logo-ft-irc.png" alt="ft_irc" width="150">
  <br>
  ft_irc
  <br>
</h1>

<h4 align="center"><em>Rank 05 — Un serveur IRC en C++98 : une seule boucle poll(), des sockets non bloquants, des canaux et des opérateurs.</em></h4>

<p align="center">
  <img src="https://img.shields.io/badge/commandes-14-orange">
  <img src="https://img.shields.io/badge/C%2B%2B-100%25-blue">
  <img src="https://img.shields.io/badge/Note-100%2F100-brightgreen">
  <img src="https://img.shields.io/badge/standard-C%2B%2B98-informational">
</p>

<p align="center">
  <a href="./subject.md">Sujet</a> |
  <a href="#-aperçu-du-projet">Aperçu</a> •
  <a href="#-architecture-et-organisation-du-code">Architecture</a> •
  <a href="#-fonctionnement">Fonctionnement</a> •
  <a href="#%EF%B8%8F-compilation-et-tests">Compilation</a>
</p>

---

## 📌 **Aperçu du projet**

**ft_irc** est le projet réseau du tronc commun de 42. Le but est d'écrire un **serveur IRC** auquel un vrai client IRC peut se connecter. Le client de référence est **irssi**.

Le binaire s'appelle `ircserv`. Il gère tous les clients en même temps avec **une seule boucle `poll()`** et des **sockets non bloquants**, sans `fork()` et sans threads. Tout le code respecte **C++98**.

La communication entre serveurs n'est pas demandée par le sujet et n'est pas implémentée. Seule la partie obligatoire a été faite.

### 1. Couche réseau ✅

* Un socket d'écoute sur **toutes les interfaces** (`INADDR_ANY`), sur le port passé en argument
* Chaque socket passe en non bloquant avec `fcntl(fd, F_SETFL, O_NONBLOCK)`, la seule forme autorisée par le sujet
* **Un seul** `poll()` dans tout le projet. `accept`, `recv` et `send` ne sont appelés que sur un fd que `poll()` a signalé prêt
* Chaque client a un **buffer d'entrée** (une commande partielle attend son `\n`) et un **buffer de sortie** (un client lent ne bloque jamais le serveur)
* `Ctrl+C` arrête le serveur proprement. Tous les sockets sont fermés et rien ne fuit

### 2. Enregistrement ✅

* Un client doit envoyer `PASS`, `NICK` et `USER`, dans n'importe quel ordre. Un mauvais mot de passe ferme la connexion
* Quand les trois sont acceptées, le serveur envoie les numériques de bienvenue `001` à `004`
* Avant ça, seules `PASS` `NICK` `USER` `CAP` `PING` `PONG` `QUIT` sont acceptées. Toute autre commande renvoie `451`
* Les pseudos sont uniques, **insensibles à la casse**, et vérifiés selon les caractères autorisés par la RFC

### 3. Messages ✅

* `PRIVMSG` vers un pseudo : message privé, pour cet utilisateur seulement
* `PRIVMSG` vers un canal : le message va à tous les membres **sauf l'émetteur**
* `NICK` et `QUIT` sont annoncés **une seule fois** à chaque utilisateur qui partage au moins un canal avec l'émetteur

### 4. Canaux et opérateurs ✅

* `JOIN` crée le canal si besoin. Le premier membre devient son **opérateur** (`@` dans la liste des noms)
* `JOIN` et `PART` acceptent plusieurs canaux séparés par des virgules (`JOIN #a,#b cle1,cle2`)
* Commandes d'opérateur : `KICK`, `INVITE`, `TOPIC`, `MODE`
* Modes de canal : `i` (sur invitation), `t` (topic réservé aux opérateurs), `k` (clé), `o` (opérateur), `l` (limite de membres)
* Un canal vide est supprimé

### Gestion des erreurs ⚠️

Les erreurs au démarrage s'affichent sur la **sortie d'erreur**, et le programme renvoie `1`.

| Sortie | Quand |
|--------|-------|
| `Usage: ./ircserv <port> <password>` | Mauvais nombre d'arguments |
| `Error: port must be a number between 1 and 65535` | Port qui n'est pas un simple nombre, ou hors limites |
| `Error: password cannot be empty` | Mot de passe vide |
| `Error: cannot listen on this port (already in use?)` | `bind()` ou `listen()` a échoué. Exception lancée par le constructeur de `Server` et attrapée dans `main` |

Une fois le serveur lancé, une erreur d'un client ne l'arrête jamais. Le serveur répond avec une **réponse numérique** IRC :

| Code | Nom | Quand |
|------|-----|-------|
| `401` | `ERR_NOSUCHNICK` | Pseudo inconnu (`PRIVMSG`, `INVITE`, `KICK`, `MODE +o`) |
| `403` | `ERR_NOSUCHCHANNEL` | Canal inconnu |
| `404` | `ERR_CANNOTSENDTOCHAN` | `PRIVMSG` vers un canal que l'émetteur n'a pas rejoint |
| `411` / `412` | `ERR_NORECIPIENT` / `ERR_NOTEXTTOSEND` | `PRIVMSG` sans cible, ou sans texte |
| `421` | `ERR_UNKNOWNCOMMAND` | Commande inconnue du serveur |
| `431` / `432` / `433` | Erreurs de pseudo | Pas de pseudo, pseudo invalide, pseudo déjà pris |
| `441` / `442` / `443` | Erreurs d'appartenance | Cible absente du canal, émetteur absent du canal, cible déjà dans le canal |
| `451` | `ERR_NOTREGISTERED` | Commande envoyée avant l'enregistrement |
| `461` | `ERR_NEEDMOREPARAMS` | Paramètre manquant |
| `462` | `ERR_ALREADYREGISTERED` | `PASS` ou `USER` après l'enregistrement |
| `464` | `ERR_PASSWDMISMATCH` | Mauvais mot de passe. La connexion est fermée |
| `471` / `473` / `475` | Erreurs de `JOIN` | Canal plein (`+l`), sur invitation (`+i`), mauvaise clé (`+k`) |
| `472` | `ERR_UNKNOWNMODE` | Lettre de mode inconnue |
| `476` | `ERR_BADCHANMASK` | Nom de canal qui ne commence pas par `#` ou `&` |
| `482` | `ERR_CHANOPRIVSNEEDED` | Commande d'opérateur envoyée par un simple membre |

---

## 📂 **Architecture et organisation du code**

```
ft_irc/
├── subject.md                sujet du projet
├── evaluation_sheet.md       fiche d'évaluation
└── ft_irc/
    ├── README.md             README demandé par le sujet
    ├── Makefile              compile ./ircserv
    ├── includes/
    │   ├── Server.hpp        boucle poll() + API utilisée par les commandes
    │   ├── Client.hpp        une connexion : identité, état, buffers
    │   ├── Channel.hpp       données d'un canal : membres, opérateurs, modes
    │   ├── Message.hpp       une ligne IRC découpée
    │   ├── Commands.hpp      un handler par commande + handleLine()
    │   └── Utils.hpp         ircLower()
    └── srcs/
        ├── main.cpp          vérification des arguments, Server, run()
        ├── Server.cpp
        ├── Client.cpp
        ├── Channel.cpp
        ├── Message.cpp       parseMessage()
        ├── Dispatcher.cpp    handleLine() : découpe → vérifie → appelle
        ├── Utils.cpp
        └── commands/         un fichier par commande
            ├── Cap.cpp   Ping.cpp   Pong.cpp   Quit.cpp
            ├── Pass.cpp  Nick.cpp   User.cpp
            ├── Privmsg.cpp  Topic.cpp  Invite.cpp
            └── Join.cpp  Part.cpp   Kick.cpp   Mode.cpp
```

Chaque commande est une **fonction libre dans son propre fichier**.

#### 🔹 `Server`

La boucle réseau est privée. Les commandes n'utilisent que l'API publique ci-dessous.

| Méthode | Description |
|---------|-------------|
| `Server(port, password)` | Installe les gestionnaires de signaux et ouvre le socket d'écoute. Lance une exception si le port est inutilisable |
| `run()` | La boucle `poll()`. Revient sur `SIGINT` / `SIGQUIT` |
| `sendTo(client, line)` | Ajoute `\r\n` et range la ligne dans le buffer de sortie du client. N'appelle jamais `send()` |
| `sendNumeric(client, code, params)` | Construit `:ircserv <code> <pseudo ou *> <params>` |
| `sendToChannel(channel, line, except)` | Envoie à chaque membre, sauf `except` (`NULL` = tout le monde) |
| `sendToNeighbours(client, line, includeSelf)` | Envoie **une seule fois** à chaque client qui partage un canal. Utilisé par `NICK` et `QUIT` |
| `disconnect(client, reason)` | Seule façon de couper un client : `QUIT` aux voisins, retrait de tous les canaux, `ERROR`, puis `markClosing()` |
| `findClientByNick(nick)` / `findChannel(name)` | Recherches insensibles à la casse. `NULL` si absent |
| `createChannel(name)` / `removeChannelIfEmpty(name)` | Crée un canal, ou le supprime quand il n'a plus de membre |

#### 🔹 `Client`

| Méthode | Description |
|---------|-------------|
| `getNick()` / `getUser()` / `getRealname()` | Identité envoyée avec `NICK` et `USER` |
| `hasPassed()` / `isRegistered()` | État de l'enregistrement |
| `getPrefix()` | `nick!user@host`, placé devant chaque message relayé |
| `appendInput()` / `extractLine()` | Buffer d'entrée. `extractLine` renvoie une ligne complète, sans `\r\n` |
| `queueOutput()` / `hasPendingOutput()` | Buffer de sortie, vidé par la boucle réseau |
| `markClosing()` / `isClosing()` | Fermeture différée : le socket est fermé une fois le buffer de sortie vide |

`Client` est rangé **par valeur** dans `std::map<int, Client>`, avec le fd comme clé. Son destructeur ne ferme pas le fd : seule la boucle le fait.

#### 🔹 `Channel`

Uniquement des données. Un `Channel` n'envoie jamais rien sur le réseau.

| Méthode | Description |
|---------|-------------|
| `addMember()` / `removeMember()` / `isMember()` | Membres, rangés dans un `std::set<Client*>` |
| `addOperator()` / `removeOperator()` / `isOperator()` | Opérateurs. Retirer un membre lui retire aussi son statut d'opérateur |
| `addInvite()` / `isInvited()` | Invitations pour `+i`. Une invitation est consommée par le `JOIN` |
| `getTopic()` / `setTopic()` | Topic. `""` veut dire aucun topic |
| `setInviteOnly()` / `setTopicRestricted()` / `setKey()` / `setLimit()` | Modes `i`, `t`, `k`, `l`. `""` retire la clé, `0` retire la limite |
| `getModeString()` | Réponse toute prête pour `324`, ex. `+itkl secret 10` |
| `getNamesList()` | Réponse toute prête pour `353`, ex. `@alice bob` |

#### 🔹 `Message` et le dispatcher

| Fonction | Description |
|----------|-------------|
| `parseMessage(line, msg)` | Découpe une ligne en `prefix`, `command` (en majuscules) et `params` |
| `handleLine(server, client, line)` | Découpe, vérifie l'enregistrement (`451`), appelle le handler, ou répond `421` |

#### 🔹 Commandes

| Commande | Syntaxe | Réponses principales |
|----------|---------|----------------------|
| `PASS` | `PASS <password>` | `461` `462` `464` |
| `NICK` | `NICK <pseudo>` | `431` `432` `433` |
| `USER` | `USER <user> 0 * :<vrai nom>` | `461` `462` |
| `PING` / `PONG` | `PING <jeton>` | `PONG` avec le même jeton, `409` |
| `PRIVMSG` | `PRIVMSG <pseudo ou #canal> :<texte>` | `401` `403` `404` `411` `412` |
| `JOIN` | `JOIN <#canal>{,<#canal>} [<clé>{,<clé>}]` | `JOIN`, `332` `353` `366`, `471` `473` `475` `476` |
| `PART` | `PART <#canal>{,<#canal>} [:<raison>]` | `403` `442` |
| `KICK` | `KICK <#canal> <pseudo> [:<raison>]` | `401` `403` `441` `442` `482` |
| `INVITE` | `INVITE <pseudo> <#canal>` | `341` `401` `403` `442` `443` `482` |
| `TOPIC` | `TOPIC <#canal> [:<topic>]` | `331` `332` `442` `482` |
| `MODE` | `MODE <#canal> [<+/-modes> [<params>]]` | `324` `441` `472` `482` |
| `QUIT` | `QUIT [:<raison>]` | `ERROR`, `QUIT` aux voisins |
| `CAP` | `CAP LS` / `CAP REQ` | Liste vide / `NAK` |

---

## 🏛 **Fonctionnement**

### 🔸 **Un seul `poll()` pour tout**

`poll()` surveille en même temps le socket d'écoute et chaque socket client. Il dort jusqu'à ce qu'au moins l'un d'eux soit prêt. Chaque tour de boucle fait quatre choses :

```text
1. updatePollEvents()    POLLIN pour tous, POLLOUT seulement si une sortie attend
2. poll()                dort jusqu'à ce qu'un socket soit prêt
3. pour chaque fd prêt   socket d'écoute → accept()
                         socket client   → recv() et/ou send()
4. closeFinishedClients() ferme les clients marqués dont la sortie est vide
```

`POLLOUT` n'est demandé que si un client a quelque chose à recevoir. Sinon `poll()` signalerait chaque socket comme inscriptible et reviendrait tout de suite, en boucle.

C'est pour ça que `sendTo()` est si simple : il remplit seulement un buffer. Au tour suivant, le client est surveillé en écriture, et `writeTo()` envoie ce qu'il peut.

Le serveur ne lit jamais `errno` après `accept`, `recv` ou `send`. Il décide sur la valeur de retour : `-1` ou `0` veut dire que la connexion est perdue.

### 🔸 **Commandes partielles : le buffer d'entrée**

TCP est un flux, pas une liste de messages. Un `recv()` peut renvoyer une demi-commande, ou trois commandes d'un coup.

Les octets sont ajoutés au buffer d'entrée du client. `extractLine()` ne renvoie une ligne qu'une fois son `\n` arrivé, et retire le `\r` qui le précède :

```text
recv → "com"        buffer : "com"            → pas de ligne
recv → "man"        buffer : "comman"         → pas de ligne
recv → "d\r\n"      buffer : "command\r\n"    → ligne "command" → 421
```

Pendant ce temps, le serveur continue de répondre à tous les autres clients.

Une ligne IRC fait au plus **512 octets**, `\r\n` compris. Si plus de 512 octets attendent sans `\n`, le client est déconnecté (`Input line too long`). Son buffer ne peut pas grossir jusqu'à épuiser la mémoire du serveur.

### 🔸 **Clients lents : le buffer de sortie**

Sur un socket non bloquant, `send()` peut n'envoyer qu'une partie des données. `writeTo()` retire ce qui est parti, et le reste attend le prochain `POLLOUT`.

Un client suspendu avec `Ctrl+Z` ne lit plus. Son socket se remplit, `poll()` ne le signale plus inscriptible, et son buffer de sortie grossit. Le serveur ne l'attend pas. Quand le client reprend, il reçoit tout ce qu'il a manqué. C'est pour ça que le buffer de sortie n'est pas plafonné.

### 🔸 **Déconnexion différée**

Un client n'est jamais fermé au milieu d'une commande. `disconnect()` suit un ordre précis :

1. Envoyer `QUIT` aux voisins **tant que le client est encore dans ses canaux**. Sinon `sendToNeighbours` ne trouverait personne.
2. Le retirer de tous les canaux et de toutes les invitations, et supprimer les canaux devenus vides. Aucun `Channel` ne garde de pointeur vers un client fermé.
3. Mettre `ERROR :Closing Link: …` en file, puis appeler `markClosing()`.

Le `close()` arrive plus tard, dans `closeFinishedClients()`, une fois le message `ERROR` envoyé. Le `Client&` utilisé par la commande en cours reste valide jusqu'à la fin de la commande. Appeler `disconnect()` deux fois ne fait rien.

Les indices de `_pollFds` restent eux aussi valides pendant la boucle : rien n'est effacé pendant qu'on la parcourt.

### 🔸 **Découper une ligne IRC**

```text
:nick!user@host PRIVMSG #42 :hello everyone
```

| Champ | Valeur |
|-------|--------|
| `prefix` | `nick!user@host` (les clients n'en envoient généralement pas) |
| `command` | `PRIVMSG`, toujours convertie en majuscules |
| `params` | `["#42", "hello everyone"]` |

Le paramètre après ` :` est le **dernier** et peut contenir des espaces. `PRIVMSG bob :` donne un texte vide (`412`). `PRIVMSG bob` ne donne pas de texte du tout (`412` aussi).

Le dispatcher cherche la commande dans une `std::map<std::string, CommandHandler>`. Tous les handlers ont la même signature :

```cpp
typedef void (*CommandHandler)(Server& server, Client& client, const Message& msg);
```

Après chaque commande, si le client n'est pas encore enregistré, `tryRegister()` vérifie si `PASS`, `NICK` et `USER` sont maintenant toutes acceptées, et envoie `001` à `004`.

### 🔸 **Noms insensibles à la casse**

`Alice` et `alice` sont le même pseudo. `#Salon` et `#salon` sont le même canal.

Les noms sont **stockés tels que tapés**, pour l'affichage, et **comparés** via `ircLower()`. Les canaux sont rangés dans une `std::map` dont la clé est le nom en minuscules : une recherche est un seul `find()`.

### 🔸 **Modes de canal**

| Mode | Paramètre | Effet |
|------|-----------|-------|
| `+i` / `-i` | — | Sur invitation. Un `JOIN` sans invitation échoue avec `473` |
| `+t` / `-t` | — | Seuls les opérateurs peuvent changer le topic |
| `+k` / `-k` | clé | `JOIN` demande la clé, sinon `475` |
| `+o` / `-o` | pseudo | Donne ou retire le statut d'opérateur |
| `+l` / `-l` | limite | Un `JOIN` au-delà de la limite échoue avec `471` |

Plusieurs lettres peuvent être combinées : `MODE #42 +itk secret`. Les paramètres sont pris dans l'ordre. Le changement réellement appliqué est annoncé à tout le canal, ex. `:alice!alice@127.0.0.1 MODE #42 +itk secret`.

`MODE #42` seul affiche les modes actuels (`324`). La clé n'est montrée qu'aux opérateurs. Les autres voient `*`.

### 🔸 **Signaux**

| Signal | Comportement |
|--------|--------------|
| `SIGINT` (`Ctrl+C`), `SIGQUIT` (`Ctrl+\`) | Le gestionnaire lève seulement un drapeau `volatile sig_atomic_t`. `run()` le voit et revient. Le destructeur ferme tous les sockets |
| `SIGPIPE` | Ignoré. Sinon, un `send()` vers un client qui vient de partir tuerait tout le serveur. `send()` renvoie `-1` à la place, et ce client est déconnecté |

`MSG_NOSIGNAL` n'est pas utilisé : il n'existe pas sur macOS.

### 🔸 **Ce qu'attend irssi**

irssi envoie quelques commandes que le sujet ne demande pas. Le serveur répond juste assez pour que le client continue :

| irssi envoie | Le serveur répond | Pourquoi |
|--------------|-------------------|----------|
| `CAP LS 302` | `CAP * LS :` | Liste de capacités vide. irssi envoie `CAP END` et s'enregistre |
| `WHO #42` | `315` | Fin de la liste. Sinon irssi affiche `421` après chaque `JOIN` |
| `MOTD` | `422` | Pas de message du jour |
| `MODE #42 b` | `368` | Fin de la liste des bans. Les bans ne sont pas implémentés |

---

## ⚙️ **Compilation et tests**

### 🔧 Compilation

Le `Makefile` est dans le dossier `ft_irc/`.

```bash
cd ft_irc
make        # compile ./ircserv
make clean  # supprime les fichiers objet (obj/)
make re     # recompilation complète
make fclean # supprime les fichiers objet et le binaire
```

Options du compilateur : `c++ -Wall -Wextra -Werror -std=c++98`

Les fichiers objet vont dans `obj/`. `-MMD -MP` génère les dépendances aux headers : modifier un `.hpp` recompile les fichiers qui l'incluent.

---

### ▶️ Utilisation

- #### ✅ Lancer le serveur

  ```bash
  ./ircserv <port> <password>
  ./ircserv 6667 pw
  ```

  Le serveur affiche `ircserv: listening on all interfaces`. `Ctrl+C` l'arrête avec `ircserv: shutting down`.

- #### ✅ Avec irssi (client de référence)

  ```text
  irssi
  /set nick alice
  /set user_name alice
  /set real_name Alice
  /connect 127.0.0.1 6667 pw
  /join #42
  ```

  irssi envoie lui-même `CAP`, `PASS`, `NICK` et `USER`. Le numérique `001` veut dire que le client est enregistré. Le premier à rejoindre `#42` en devient l'opérateur. `/quit` ferme la connexion.

- #### ✅ Avec nc (TCP brut)

  `nc` ne connaît pas IRC : chaque ligne est envoyée telle quelle. `-C` termine chaque ligne par `\r\n`.

  ```bash
  nc -C 127.0.0.1 6667
  ```

  ```text
  PASS pw
  NICK alice
  USER alice 0 * :Alice
  ```

  Le serveur répond avec `001` à `004`. Ensuite :

  ```text
  PING hello                → :ircserv PONG ircserv :hello
  JOIN #42                  → JOIN, 353 (@alice), 366
  PRIVMSG #42 :hello        → à tous les autres membres
  PRIVMSG bob :hi           → à bob seulement
  TOPIC #42 :welcome
  MODE #42 +itk secret
  MODE #42 +l 2
  INVITE charlie #42        → 341
  KICK #42 bob :bye
  QUIT :see you
  ```

- #### ✅ Commande partielle

  S'enregistrer d'abord. Puis taper `com`, appuyer sur `Ctrl+D`, taper `man`, appuyer sur `Ctrl+D`, taper `d` et appuyer sur `Entrée`.

  Rien n'est répondu après les deux premiers fragments. Le troisième complète la ligne, et le serveur répond une seule fois avec `421 COMMAND`. Un autre client reçoit toujours ses réponses pendant ce temps.

  Sur macOS, faire ce test **sans `-C`** : avec `-C`, chaque `Ctrl+D` termine la ligne et chaque fragment devient une commande à part.

- #### ✅ Client qui disparaît

  `Ctrl+C` dans une fenêtre `nc` ferme cette connexion. Le serveur retire le client, prévient ses canaux avec `QUIT`, et continue de tourner. Les lettres tapées sans `Entrée` avant `Ctrl+C` sont jetées avec le client.

- #### ✅ Client qui ne lit plus

  `Ctrl+Z` suspend `nc` sans fermer le socket. Depuis un autre client du même canal :

  ```text
  PRIVMSG #42 :one
  PRIVMSG #42 :two
  PRIVMSG #42 :three
  ```

  Le serveur n'attend pas. `fg` relance `nc`, qui affiche alors les trois messages.

- #### ✅ Fuites

  ```bash
  leaks -atExit -- ./ircserv 6667 pw
  ```

  Arrêter le serveur avec `Ctrl+C`. `Client` et `Channel` sont rangés par valeur dans des `std::map` : il n'y a aucun `new`, donc rien à `delete`.
