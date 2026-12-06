# CMPSC 311 Group 4 | Distributed chat

The goal is a C chatroom where users on separate computers register with one server and exchange messages through a GTK 4 client. The shared protocol puts a type and byte count ahead of each message. See [the architecture](ARCHITECTURE.md), [the wire format](PROTOCOL_SPEC.md), and [the contribution log](CONTRIBUTIONS.md).

## Integration status

The shared snapshot contains a GTK interface and protocol tests. The client currently appends messages to its own history. Its “Connected” label appears after input validation. The server source, shared header, and client network integration are needed to verify a conversation across machines. The uploaded protocol source also ends before its final closing brace. Use the protocol owner's complete revision.

## Build on Linux

Use a C11 compiler, GNU Make, and POSIX threads. Building the GUI also requires pkg-config and GTK 4 development files. On Ubuntu or Debian, the packages are:

```sh
sudo apt install build-essential pkg-config libgtk-4-dev
```

Run these commands from the directory containing the Makefile. Keep server.c, client.c, protocol.c, protocol.h, and test_protocol.c there. If the browser named a download “protocol (1).c”, obtain the complete version and save it as protocol.c. If the final server or client has multiple source files, update SERVER_SOURCES or CLIENT_SOURCES in the Makefile.

| Command | Result |
|---|---|
| `make test` | Builds and runs the protocol tests. Requires the protocol source, header, and test file. |
| `make server` | Builds the server on a Linux host. |
| `make client` | Builds the graphical client. Run it in a graphical desktop session. |
| `make` | Builds both applications. |
| `make clean` | Removes the three generated executables. |

## Run on two machines

1. Put the same project revision on machines A and B. Use two computers on a mutually reachable LAN, or two VMs with bridged networking. On A run `make`; on B run `make client`.
2. On A run `ip -br -4 addr` and identify the LAN address of the active Wi-Fi or Ethernet interface. Start the server with the team's chosen port. **Server launch syntax is pending Person 1's source.** If it takes a positional port, the command would be `./server 5000`. Confirm the actual command before the demo.
3. On A run `ss -ltn` and confirm the chosen port is listening on its LAN address or a wildcard address. A listener bound only to 127.0.0.1 is reachable only from A.
4. Run `./client` on each machine. Enter distinct usernames, A's LAN IP, and the same port. Click **Connect**. Successful registration must be confirmed by the integrated application.
5. Send “hello from A” and check that B displays it once with the right sender. Reply from B while A has text in its input field. Verify that A receives the reply and can keep typing.
6. Close B's client and reconnect. Verify messages still travel both ways. Stop the server with Ctrl+C and observe the clients' disconnect behavior.

If B cannot connect, check the listener address and port on A, then verify the LAN permits connections between the two hosts. If both windows open but messages stay local, check that both machines built the networked client revision.

## Package for Canvas

From a clean checkout of the final commit, run the build and rehearse the two-machine procedure above. Once the complete source, Makefile, and documents are committed, run the following from the repository root, replacing SECTION with the course section identifier:

```sh
git archive --format=zip --output=../SECTION_group04_chat.zip HEAD
```

Extract the archive into an empty directory and run `make` and `make test` there. Git archive includes committed files only. Confirm the contribution log names all members and the architecture describes the merged implementation.
