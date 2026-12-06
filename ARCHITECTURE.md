# Group 4 chat application

## How a message travels

Each person uses a GTK window to enter a username, the server’s IP address, and a port. The design uses one central server. When a user sends a message, their client sends it to the server over TCP. The server looks up the registered users and forwards the message to their clients. Each client then adds the message to its chat history.

Allen built the original GTK login and chat windows. I built the finished networked client on Ubuntu and verified that it could send messages, receive replies, and reconnect across two VMs. The client opens the chat window when it receives its join notice.

When someone clicks Send, `send_message_clicked()` passes the text to `send_frame()`. A background worker sends it through the shared protocol. On the receiving side, `read_worker()` reads a complete message, and `read_done()` adds it to the chat window. The sender sees the same broadcast as everyone else.

## How the program reads a message

For example, someone sends “Hello”. The protocol sends an 8-byte header followed by the five bytes in “Hello”. The first four bytes of the header identify it as a chat message. The next four tell the receiver to get ready for five bytes of text. Both numbers use network byte order so each computer reads them the same way.

TCP can deliver only part of a message in one read. If the first read returns three bytes of the header, receive_all keeps those three and asks for the remaining five. Once the header is complete, protocol_receive_message checks the type and the 4,096-byte payload limit before reserving memory for the text. For “Hello”, it reserves six bytes: five for the letters and one for the C string terminator. The caller frees that memory after using the message. The four message types are listed in [the protocol specification](PROTOCOL_SPEC.md).

## How the server handles people joining and leaving

The server waits on the port we choose when we start it, such as ./server 5000. When someone connects, the server gives that connection its own thread so it can listen for messages from that user while other people keep chatting. The client manager keeps track of each user’s socket, IP address, port, and registered username. It locks the user list when checking a name and registering it, so two people trying to claim the same name at the same time can’t both get it.

When a registered user sends a message, the server adds their name to the front and sends it to everyone in the room, including the sender. Each connection has its own send lock so that if two people send messages at the same time, their messages reach each recipient as separate, complete messages. When someone leaves, the server removes them from the list and tells the remaining users. On Ctrl+C, the server sends a shutdown notice, wakes the client threads, and waits for them to finish before it destroys the locks.

## How we tested it

Running `make test` with the shared header and corrected protocol source passed all nine protocol tests. One test sends “Hello World” in pieces through a local pair of sockets. It splits even the header across three writes. The receiver reconstructs the message and checks the text, type, and length.

On December 5, 2026, I tested the finished client on two Ubuntu VMs. I ran `./server 5000` on VM A (172.16.36.160) and `./client` on both VMs. VM B connected from 172.16.36.187. I sent “Hello from VM A” as Jonathan and replied “Reply from VM B” as Manan. After I closed and reopened the client on VM B, both windows showed “Manan: Back online” and “Jonathan: Reconnect Confirmed”.
