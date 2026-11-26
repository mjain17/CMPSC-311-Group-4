#ifndef PROTOCOL_H
#define PROTOCOL_H


#include <stdint.h>


#define MAX_PAYLOAD_SIZE 4096


enum MessageType {
   MSG_LOGIN = 1,
   MSG_CHAT = 2,
   MSG_LOGOUT = 3,
   MSG_ERROR = 4
};


struct MessageHeader {
   uint32_t type;
   uint32_t payload_length;
};


int protocol_send_message(int sockfd, uint32_t type,
                         const char *payload, uint32_t payload_length);


int protocol_receive_message(int sockfd, struct MessageHeader *header,
                            char **payload);


#endif
