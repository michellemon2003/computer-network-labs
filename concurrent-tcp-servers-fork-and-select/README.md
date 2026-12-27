# Concurrent TCP Servers in C: Signals, `fork()` and `select()`

> Coursework lab (Computer Networks). The course supplied the requirements, example outputs and partial code for the `select()` exercise. The assigned tasks were implemented using course materials and AI assistance. I ran the experiments and verified the results, and documented the implementation with AI assistance to support my understanding.

Environment: Ubuntu Linux virtual machine running via Oracle VirtualBox, C with POSIX sockets.

## Summary

The servers in the [previous lab](../socket-programming-unix-and-tcp/) could serve only one client: while they waited for that client, nobody else was handled. This lab solves the problem in two different ways, after a short exercise on signals.

| Part | Program | What it shows |
| :--- | :--- | :--- |
| Q1 | `SignalExample.c` | catching `CTRL+C` with a signal handler |
| Q2 | Echo server | **one process per client**, using `fork()` |
| Q3 | Message server | **one process for all clients**, using `select()` |

## Repository layout

```text
concurrent-tcp-servers-fork-and-select/
├── Q1/
│   └── SignalExample.c
├── Q2/
│   ├── server.c        # fork-based echo server, port 8082
│   └── client.c
├── Q3/
│   ├── server.c        # select-based server for 3 clients, port 8083
│   └── client.c        # send only
└── README.md
```

## Q1. Handling `CTRL+C`

The program registers a handler for `SIGINT` and sleeps for 1000 seconds. Pressing `CTRL+C` interrupts the sleep, runs the handler and exits normally, so `Wake up!` is never printed.

The handler prints with `write()` rather than `printf()`, because `printf()` is not safe inside a signal handler. The assignment requires `exit()`, which has the same problem; `_exit()` would be the strict choice.

## Q2. Echo server with `fork()`

```text
parent:  accept() ► client_cnt++ ► fork() ► close client socket ► accept() again
child:                                └───► close listening socket ► echo until "quit" ► exit
```

* **Each side closes the socket it does not need.** After `fork()` both processes hold both sockets. If the parent kept the client socket open, the connection would not fully close when the child finished.
* **Finished children are cleaned up automatically.** `signal(SIGCHLD, SIG_IGN)` tells Linux not to keep them as zombie processes.
* **`client_cnt` counts all connections so far**, not the ones currently open. The assignment does not require decreasing it.

## Q3. Message server with `select()`

The server accepts three clients, then waits on all of them at once in a single process:

1. Rebuild the `fd_set`. This is needed every time, because `select()` overwrites it.
2. Call `select()` with no timeout, so it sleeps until at least one client has sent something.
3. Check each socket with `FD_ISSET` and call `recv()` only on those that are ready.

**Difference from the course template: disconnected clients.** A closed connection always counts as "ready", and `recv()` returns 0. The template does not check for this, so `select()` would return immediately, over and over. My version closes that socket, removes it from the set, and exits once all three clients have left.

## `fork()` and `select()` compared

| | `fork()` (Q2) | `select()` (Q3) |
| :--- | :--- | :--- |
| Processes | one per client | one in total |
| Code per client | simple blocking loop | must track the state of every socket |
| If one client's handler crashes | other clients continue | the whole server stops |
| Sharing data between clients | needs inter-process communication | easy, same memory |
| Main cost | a process per connection | scans all sockets each time; limited to `FD_SETSIZE` (usually 1024) |

The echo service suits `fork()`, because its clients never interact. A real chat room would suit `select()`, because one process can see every client.

## Verification

* **Q1:** `CTRL+C` prints `Handler is called.` and returns to the shell.
* **Q2:** three clients connected at the same time and sent messages in mixed order (1, 2, 3, 2, 1). The server counted 1, 2, 3, and each client received only its own messages.
* **Q3:** three clients connected and sent one message each. `select()` returned 1 each time, and the server named the correct client.

## Limitations and observations

These come from reading the code; I did not test them.

* **Q3 does not separate messages.** TCP does not keep message boundaries, and this server prints whatever `recv()` returns. It works when people type one line at a time; a complete version would keep a buffer per client and split it at newlines.
* **Q3 needs exactly three clients.** Nothing is printed until all three have connected, and nobody can join later. Adding the listening socket to the `fd_set` would fix both.
* **Q3 is one-way.** Clients only send, as the assignment specifies, so it is not yet a full chat room.
* **Q2 has no limit on clients**, so many connections would mean many processes.
* **Local use only.** Both servers listen on `127.0.0.1`.

## What this project demonstrates

* Two standard ways to build a concurrent server, and when each one fits.
* Managing processes and sockets: closing unused descriptors, avoiding zombies and handling disconnects.
* Recognising the limits of a simple design and how to improve it.

## Reproduce

These programs need Linux or WSL.

```bash
# Q1: press CTRL+C after it starts
cd Q1 && gcc -Wall -Wextra -o SignalExample SignalExample.c && ./SignalExample

# Q2 (same steps for Q3)
cd Q2
gcc -Wall -Wextra -o server server.c
gcc -Wall -Wextra -o client client.c
./server                 # terminal 1
./client                 # terminals 2, 3 and 4; type "quit" to leave
```
