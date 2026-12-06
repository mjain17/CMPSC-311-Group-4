# Group 4 contribution log

CMPSC 311 · Section 001  
Project timeline: September 29–December 6, 2026

## Who worked on what

| Member | Contribution | Related files | Git commit IDs |
| --- | --- | --- | --- |
| Manan | Built the server that registers users and broadcasts messages. Added duplicate-username checks and updated shutdown so the server waits for client threads to finish. | `server.c`, `client_manager.c`, `client_manager.h` | Unconfirmed |
| Aadarsh | Defined the message format, wrote the functions that send and receive complete messages, and wrote nine protocol tests. | `protocol.c`, `protocol.h`, `test_protocol.c`, `PROTOCOL_SPEC.md` | Unconfirmed |
| Allen | Built the original GTK login and chat windows, including the username, server IP, and port fields, the message history, and the Send button. | Original `client.c` | Unconfirmed |
| Jonathan Mariotti | Coordinated the build and documentation, collected the team’s files, and built the finished client and server on Ubuntu. Ran the protocol tests and verified messaging and reconnection across two VMs. | `Makefile`, `README.md`, `ARCHITECTURE.md`, `CONTRIBUTIONS.md`. Tested the integrated `client.c`, `client_session.c`, and `client_session.h`. | Unconfirmed |

## Activity log

| Date | Who | Work and result |
| --- | --- | --- |
| Sept 29, 2026 | Group 4 | Start of the project timeline. |
| Nov 24, 2026 | Aadarsh | Shared the protocol source, header, specification, and test program. |
| Dec 5, 2026 | Manan | Shared the updated server and client manager. The update rejects duplicate usernames and waits for active client threads before cleaning up. |
| Dec 5, 2026 | Protocol and server review | A missing closing brace was restored in the review copy of `protocol.c`. All nine protocol tests passed. Two local test clients also exchanged messages, received a shutdown notice, and disconnected when the server stopped. |
| Dec 6, 2026 | Jonathan  | Built the client and server on Ubuntu, ran `make test`, and confirmed that all nine tests passed and the GTK login window opened. |
| Dec 6, 2026 | Jonathan  | Ran the server on VM A at `172.16.36.160` using port `5000`. Connected one client from VM A and a second from VM B at `172.16.36.187`. Sent “Hello from VM A” and received “Reply from VM B”. |
| Dec 6, 2026 | Jonathan  | Closed and reopened the client on VM B. After it rejoined, both chat windows displayed “Manan: Back online” and “Jonathan: Reconnect Confirmed”. |

Jonathan operated both VMs during the December 6 test. “Jonathan” and “Manan” were the chat usernames.