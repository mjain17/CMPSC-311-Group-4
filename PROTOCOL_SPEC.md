
# CMPSC 311 Final Project
# Network Communication Protocol

## 1. Overview

This document describes the communication protocol used by the chat application.

The protocol defines how messages are structured, sent, and received between the client and server using TCP sockets.

The protocol is implemented in `protocol.c` and `protocol.h`.

## 2. Message Types

The protocol defines four message types:

| Message type | Value | Use in the chat application |
| --- | ---: | --- |
| `MSG_LOGIN` | 1 | The client sends its username to ask for registration. |
| `MSG_CHAT` | 2 | The client sends chat text. The server uses this type to broadcast messages and join or leave notices. The client opens the chat window when it receives its own join notice. |
| `MSG_LOGOUT` | 3 | The client sends empty payload to leave the chatroom. |
| `MSG_ERROR` | 4 | The server sends an error, like a duplicate username, or a shutdown notice.     |

The protocol checks message types when sending and receiving messages. Unknown message types are rejected.

## 3. Message Header

Each message begins with a fixed-size header.

The header is defined in `protocol.h`:

```c
struct MessageHeader {
    uint32_t type;
    uint32_t payload_length;
};
```

The header contains two fields:

- `type`: Identifies the message type.
- `payload_length`: Specifies the number of bytes in the message content.

Each field uses 32 bits, so the complete header is 8 bytes long.

## 4. Message Format

Each message contains two parts:

1. Message Header
2. Message Payload

The payload contains the actual message content.

For a  payload with things inside, the receiver adds a null terminator after the last byte. For example, “Hello” has a 5-byte payload. The receiver allocates 6 bytes so it can store the text as a C string.

## 5. Network Byte Ordering

The protocol uses network byte ordering to make sure numeric header fields are transmitted consistently.

The following functions are used:

- `htonl()`: Converts a 32-bit value to network byte order.
- `ntohl()`: Converts a 32-bit value from network byte order.

Both the message type and payload length are converted before sending. They are converted back after receiving.

## 6. Sending and Receiving

The protocol provides two main functions:

- `protocol_send_message()`: Sends a message header followed by its payload.
- `protocol_receive_message()`: Receives a complete header and payload.

The helper functions `send_all()` and `receive_all()` handle partial TCP transfers by continuing until all requested bytes have been transferred or an error occurs.

Both helper functions also handle interrupted operations by checking `EINTR`.

The sending function uses `MSG_NOSIGNAL` to avoid generating a `SIGPIPE` signal when sending to a disconnected socket.

## 7. Payload Limit

The maximum payload size is 4096 bytes.

The protocol rejects messages with payloads larger than this limit.

The receiving function checks the payload length before allocating memory.

## 8. Memory Management

The receiving function allocates memory for a non-empty payload using `malloc()`.

A null terminator is added after the received payload.

The caller must release the allocated memory using `free()` after processing the message.

For an empty payload, the returned payload pointer is `NULL`.

If receiving fails after memory allocation, the protocol frees the allocated memory before returning an error.

## 9. Testing

The protocol was tested using `socketpair()` to check communication between two connected sockets.

The test program checks the following cases:

1. Normal message transmission.
2. Empty message transmission.
3. Maximum payload size.
4. Rejection of oversized messages.
5. Rejection of invalid input.
6. Handling of incomplete message headers.
7. Handling of incomplete message payloads.
8. Handling of fragmented messages.
9. Rejection of invalid message types.

All nine tests completed successfully.

The tests confirm that the protocol can send and receive messages, handle partial TCP transfers, reject invalid input, and enforce the maximum payload size.

The nine local tests check the protocol functions directly. On December 6, 2026, we also tested the protocol with the finished GTK client and server on two Ubuntu VMs. Both clients registered and  exchanged messages. After the client on VM B disconnected and rejoined, both windows displayed “Manan: Back online” and “Jonathan: Reconnect Confirmed”.
