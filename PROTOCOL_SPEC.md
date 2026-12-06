# CMPSC 311 Final Project
## Network Communication Protocol

## 1. Overview

This document describes the communication protocol used by the chat application.

The protocol defines how messages are structured, sent, and received between the client and server using sockets.

The protocol is implemented in `protocol.c` and `protocol.h`.

## 2. Message Types

The protocol defines four message types:

| Message Type | Value | Description |
|---|---:|---|
| MSG_LOGIN | 1 | Client joins the chatroom |
| MSG_CHAT | 2 | Client sends a chat message |
| MSG_LOGOUT | 3 | Client leaves the chatroom |
| MSG_ERROR | 4 | Server reports an error |

The protocol checks the message type when sending and receiving messages. Unknown message types are rejected.

## 3. Message Header

Each message starts with a fixed-size header.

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

For example, a chat message containing "Hello" has a payload length of 5 bytes.

After receiving the payload, the protocol adds a null terminator so that the message can be handled as a C string.

## 5. Network Byte Ordering

The protocol uses network byte ordering to make sure numeric header fields are sent in a consistent format.

The following functions are used:

- `htonl()`: Converts a 32-bit value to network byte order.
- `ntohl()`: Converts a 32-bit value from network byte order.

Both the message type and payload length are converted before sending. They are converted back after receiving.

## 6. Sending and Receiving

The protocol provides two main functions:

- `protocol_send_message()`: Sends a message header followed by its payload.
- `protocol_receive_message()`: Receives a complete header and payload.

The helper functions `send_all()` and `receive_all()` handle partial transfers. They use loops to continue sending or receiving until all requested bytes have been transferred or an error occurs.

This is important because a socket may send or receive only part of a message at a time.

If an error occurs or the connection closes before the complete message is received, the function returns an error.

## 7. Payload Limit

The maximum payload size is 4096 bytes.

The protocol rejects messages with payloads larger than this limit.

The receiving function checks the payload length before allocating memory.

## 8. Memory Management

The receiving function allocates memory for a non-empty payload using `malloc()`.

A null terminator is added after the received payload.

The caller must release the allocated memory using `free()` after processing the message.

For an empty payload, the returned payload pointer is `NULL`.

If receiving fails after memory has been allocated, the protocol frees the allocated memory before returning an error.

## 9. Testing

The protocol was tested using `socketpair()` to create two connected local stream sockets.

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

The tests check that the protocol can send and receive messages, handle partial data transfers, reject invalid input, and enforce the maximum payload size.

These tests verify the protocol functions locally. The protocol will also need to be integrated and tested with the central server and client as part of the complete group application.
