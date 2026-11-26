
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "protocol.h"

static int valid_message_type(uint32_t type)
{
    return type == MSG_LOGIN ||
           type == MSG_CHAT ||
           type == MSG_LOGOUT ||
           type == MSG_ERROR;
}

static int send_all(int sockfd, const void *buffer, size_t length)
{
    size_t total_sent = 0;
    const char *data = buffer;

    while (total_sent < length) {
        ssize_t bytes_sent = send(sockfd, data + total_sent,
                                  length - total_sent, MSG_NOSIGNAL);

        if (bytes_sent < 0) {
            if (errno == EINTR) {
                continue;
            }

            return -1;
        }

        if (bytes_sent == 0) {
            return -1;
        }

        total_sent += bytes_sent;
    }

    return 0;
}

static int receive_all(int sockfd, void *buffer, size_t length)
{
    size_t total_received = 0;
    char *data = buffer;

    while (total_received < length) {
        ssize_t bytes_received = recv(sockfd, data + total_received,
                                      length - total_received, 0);

        if (bytes_received < 0) {
            if (errno == EINTR) {
                continue;
            }

            return -1;
        }

        if (bytes_received == 0) {
            return -1;
        }

        total_received += bytes_received;
    }

    return 0;
}

int protocol_send_message(int sockfd, uint32_t type,
                          const char *payload, uint32_t payload_length)
{
    struct MessageHeader header;

    if (!valid_message_type(type)) {
        return -1;
    }

    if (payload_length > MAX_PAYLOAD_SIZE) {
        return -1;
    }

    if (payload_length > 0 && payload == NULL) {
        return -1;
    }

    header.type = htonl(type);
    header.payload_length = htonl(payload_length);

    if (send_all(sockfd, &header, sizeof(header)) == -1) {
        return -1;
    }

    if (payload_length > 0) {
        if (send_all(sockfd, payload, payload_length) == -1) {
            return -1;
        }
    }

    return 0;
}

int protocol_receive_message(int sockfd, struct MessageHeader *header,
                             char **payload)
{
    struct MessageHeader received_header;

    if (header == NULL || payload == NULL) {
        return -1;
    }

    *payload = NULL;

    if (receive_all(sockfd, &received_header,
                    sizeof(received_header)) == -1) {
        return -1;
    }

    header->type = ntohl(received_header.type);
    header->payload_length = ntohl(received_header.payload_length);

    if (!valid_message_type(header->type)) {
        return -1;
    }

    if (header->payload_length > MAX_PAYLOAD_SIZE) {
        return -1;
    }

    if (header->payload_length > 0) {
        *payload = malloc(header->payload_length + 1);

        if (*payload == NULL) {
            return -1;
        }

        if (receive_all(sockfd, *payload,
                        header->payload_length) == -1) {
            free(*payload);
            *payload = NULL;
            return -1;
        }

        (*payload)[header->payload_length] = '\0';
    }

    return 0;