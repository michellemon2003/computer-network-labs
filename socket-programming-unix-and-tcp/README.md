# Socket Programming in C: Unix Domain Sockets, TCP Chat and a Multi-Service Server

> Coursework lab (Computer Networks). The course supplied the requirements, `get_localtime.c` and the two sample files served by the file-transfer service. The assigned tasks were implemented using course materials and AI assistance. I ran the experiments and verified the results, and documented the implementation with AI assistance to support my understanding.

Environment: Ubuntu Linux virtual machine running via Oracle VirtualBox, C with POSIX sockets.

## Summary

The earlier labs worked *below* the transport layer, on frames, ARP and IP forwarding. This lab moves above it and uses sockets the way applications do. It has three client-server programs, each adding one idea:

| Part | Program | Socket type | New idea |
| :--- | :--- | :--- | :--- |
| Q1 | One-way messaging | `AF_UNIX` / `SOCK_STREAM` | communication between processes through a socket file |
| Q2 | Turn-based 1:1 chat | `AF_INET` / `SOCK_STREAM` | two-way traffic over TCP |
| Q3 | Multi-service server | `AF_INET` / `SOCK_STREAM` | an application protocol that carries both text and binary files |

The main lesson is that **TCP delivers a stream of bytes, not messages**. The two sides have to agree on where each message ends.

## Repository layout

```text
socket-programming-unix-and-tcp/
├── Q1/
│   ├── server.c            # prints what the client sends
│   └── client.c
├── Q2/
│   ├── server.c            # turn-based chat, port 8080
│   └── client.c
├── MultiService/           # Q3, port 8081
│   ├── server/
│   │   ├── server.c        # time, file download, echo
│   │   ├── Book.txt        # provided sample file (text)
│   │   └── Linux.png       # provided sample file (binary)
│   └── client/
│       └── client.c        # downloads are saved here
├── get_localtime.c         # provided example
└── README.md
```

## Q1. One-way messaging over a Unix domain socket

The server binds to `./sock_addr` instead of an IP address and port. While it runs, the socket is visible in `ls` as a file. The client sends each line typed by the user, and `\quit` ends both programs.

The server calls `unlink()` before `bind()`, because a socket file left behind by a crash would otherwise cause "Address already in use". It removes the file again on exit.

## Q2. Turn-based chat over TCP

Client and server take strict turns: client, server, client, and so on. Received messages are shown with `[You]`, and either side can end the chat with `\quit`.

The order needs no extra synchronisation, because each side blocks on reading until the other has sent its line. The drawback is that nobody can send two messages in a row. The [next lab](../concurrent-tcp-servers-fork-and-select/) looks at ways to serve several clients without being stuck on one.

## Q3. Multi-service server

After connecting, the client receives a menu from the server:

```text
[Service List]
1. Get Current Time
2. Download File
3. Echo Server
Enter:
```

### Protocol

| Step | Client sends | Server replies |
| :--- | :--- | :--- |
| Connect | - | service menu, ending with the line `Enter:` |
| Time | `\service 1` | one line with the local time |
| Download | `\service 2`, then `1`, `2` or `3` | file menu, then `FILE <size>` and exactly `<size>` bytes, or `ERROR` |
| Echo | `\service 3`, then any lines | the same line back, until `\quit` |

The service menu is sent again after each service.

### Two kinds of framing on one connection

* **Text ends with a newline**, so the receiver reads line by line. The menu has several lines, so the client reads until `Enter:`.
* **Files are sent with their size first.** A newline cannot mark the end of a PNG, because that byte can appear anywhere in the data. Closing the connection would mark the end, but the menu has to follow on the same connection. With the size known, the client reads exactly that many bytes, and the next byte is the start of the menu.

Both programs copy files in chunks of up to 4096 bytes, so a file is never loaded into memory as a whole. If the connection breaks during a download, the client deletes the incomplete file.

## Verification

| Part | Checked | Result |
| :--- | :--- | :--- |
| Q1 | `ls` while running | `sock_addr` is listed |
| Q1 | `hello world`, `nice to meet you`, `\quit` | all received in order; both programs exit |
| Q2 | three messages from each side | correct order on both terminals |
| Q3 | time service | time shown, then the menu again |
| Q3 | download both files | `Book.txt` (799,640 bytes) and `Linux.png` (166,463 bytes) appear in the client folder |
| Q3 | three echo messages, then `\quit` | each returned with `[You]`, then the menu again |

## Limitations and observations

These come from reading the code; I did not test them.

* **One client per run.** Each server accepts a single connection and exits when it ends.
* **Lines are limited to 1023 bytes.** A longer line is read in pieces and treated as several messages, which would break the turn order in Q2.
* **Local use only.** The TCP servers listen on `127.0.0.1`, with no encryption or authentication.
* **The file list is fixed in both programs.** The client never sends a file name, so it cannot request other files, but adding one means changing both sides.

## What this project demonstrates

* The full socket life cycle in C, for both Unix domain and TCP sockets.
* Designing a small application protocol and choosing the framing to fit the data.
* Handling errors and cleaning up sockets, files and partial downloads.

## Reproduce

Run each server and client in separate terminals, starting the server first. These programs need Linux or WSL.

```bash
# Q1 (same steps for Q2)
cd Q1
gcc -Wall -Wextra -o server server.c
gcc -Wall -Wextra -o client client.c
./server                 # terminal 1
./client                 # terminal 2

# Q3: run each program from its own folder, because file paths are relative
cd MultiService/server && gcc -Wall -Wextra -o server server.c && ./server    # terminal 1
cd MultiService/client && gcc -Wall -Wextra -o client client.c && ./client    # terminal 2
```
