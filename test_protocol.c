

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>


#include "protocol.h"


int test_message(const char *message, uint32_t length)
{
   int sockets[2];
   struct MessageHeader header;
   char *received_message = NULL;


   if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1) {
       return -1;
   }


   if (protocol_send_message(sockets[0], MSG_CHAT,
                             message, length) == -1) {
       close(sockets[0]);
       close(sockets[1]);
       return -1;
   }


   if (protocol_receive_message(sockets[1], &header,
                                &received_message) == -1) {
       close(sockets[0]);
       close(sockets[1]);
       return -1;
   }


   int result = 0;


   if (header.type != MSG_CHAT ||
       header.payload_length != length) {
       result = -1;
   }


   if (length > 0 &&
       (received_message == NULL ||
        memcmp(received_message, message, length) != 0)) {
       result = -1;
   }


   free(received_message);
   close(sockets[0]);
   close(sockets[1]);


   return result;
}


int test_incomplete_header(void)
{
   int sockets[2];
   struct MessageHeader header;
   char *payload = NULL;
   uint32_t partial_header = htonl(MSG_CHAT);


   if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1) {
       return -1;
   }


   if (send(sockets[0], &partial_header,
            sizeof(partial_header), 0) != sizeof(partial_header)) {
       close(sockets[0]);
       close(sockets[1]);
       return -1;
   }


   close(sockets[0]);


   int result = protocol_receive_message(sockets[1],
                                          &header, &payload);


   free(payload);
   close(sockets[1]);


   return result == -1 ? 0 : -1;
}


int test_incomplete_payload(void)
{
   int sockets[2];
   struct MessageHeader header;
   char *payload = NULL;


   struct MessageHeader test_header;
   test_header.type = htonl(MSG_CHAT);
   test_header.payload_length = htonl(10);


   if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1) {
       return -1;
   }


   if (send(sockets[0], &test_header,
            sizeof(test_header), 0) != sizeof(test_header)) {
       close(sockets[0]);
       close(sockets[1]);
       return -1;
   }


   if (send(sockets[0], "Hello", 5, 0) != 5) {
       close(sockets[0]);
       close(sockets[1]);
       return -1;
   }


   close(sockets[0]);


   int result = protocol_receive_message(sockets[1],
                                          &header, &payload);


   free(payload);
   close(sockets[1]);


   return result == -1 ? 0 : -1;
}


int test_fragmented_message(void)
{
   int sockets[2];
   struct MessageHeader header;
   char *payload = NULL;


   struct MessageHeader sent_header;
   sent_header.type = htonl(MSG_CHAT);
   sent_header.payload_length = htonl(11);


   const char *message = "Hello World";


   if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1) {
       return -1;
   }


   pid_t pid = fork();


   if (pid == -1) {
       close(sockets[0]);
       close(sockets[1]);
       return -1;
   }


   if (pid == 0) {
       close(sockets[1]);


       struct timespec delay;
       delay.tv_sec = 0;
       delay.tv_nsec = 10000000;


       if (send(sockets[0], &sent_header, 3, 0) != 3) {
           exit(1);
       }


       nanosleep(&delay, NULL);


       if (send(sockets[0], (char *)&sent_header + 3, 2, 0) != 2) {
           exit(1);
       }


       nanosleep(&delay, NULL);


       if (send(sockets[0], (char *)&sent_header + 5, 3, 0) != 3) {
           exit(1);
       }


       nanosleep(&delay, NULL);


       if (send(sockets[0], message, 4, 0) != 4) {
           exit(1);
       }


       nanosleep(&delay, NULL);


       if (send(sockets[0], message + 4, 7, 0) != 7) {
           exit(1);
       }


       close(sockets[0]);
       exit(0);
   }


   close(sockets[0]);


   int result = protocol_receive_message(sockets[1],
                                          &header, &payload);


   int status;
   pid_t waited = waitpid(pid, &status, 0);


   if (result == -1 || waited == -1 ||
       !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
       free(payload);
       close(sockets[1]);
       return -1;
   }


   if (header.type != MSG_CHAT ||
       header.payload_length != 11 ||
       payload == NULL ||
       strcmp(payload, message) != 0) {
       result = -1;
   } else {
       result = 0;
   }


   free(payload);
   close(sockets[1]);


   return result;
}


int test_invalid_message_type(void)
{
   int sockets[2];
   struct MessageHeader header;
   struct MessageHeader invalid_header;
   char *payload = NULL;


   invalid_header.type = htonl(99);
   invalid_header.payload_length = htonl(0);


   if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1) {
       return -1;
   }


   if (send(sockets[0], &invalid_header,
            sizeof(invalid_header), 0) != sizeof(invalid_header)) {
       close(sockets[0]);
       close(sockets[1]);
       return -1;
   }


   int result = protocol_receive_message(sockets[1],
                                          &header, &payload);


   free(payload);
   close(sockets[0]);
   close(sockets[1]);


   return result == -1 ? 0 : -1;
}


int main(void)
{
   char large_message[MAX_PAYLOAD_SIZE];
   int result = 0;


   printf("Starting protocol tests...\n\n");


   if (test_message("Hello from the client!", 22) == 0) {
       printf("Test 1: Normal message PASSED\n");
   } else {
       printf("Test 1: Normal message FAILED\n");
       result = 1;
   }


   if (test_message(NULL, 0) == 0) {
       printf("Test 2: Empty message PASSED\n");
   } else {
       printf("Test 2: Empty message FAILED\n");
       result = 1;
   }


   memset(large_message, 'A', sizeof(large_message));


   if (test_message(large_message, MAX_PAYLOAD_SIZE) == 0) {
       printf("Test 3: Maximum payload PASSED\n");
   } else {
       printf("Test 3: Maximum payload FAILED\n");
       result = 1;
   }


   if (protocol_send_message(1, MSG_CHAT,
                             "A", MAX_PAYLOAD_SIZE + 1) == -1) {
       printf("Test 4: Oversized message rejected PASSED\n");
   } else {
       printf("Test 4: Oversized message rejected FAILED\n");
       result = 1;
   }


   if (protocol_send_message(1, MSG_CHAT, NULL, 5) == -1) {
       printf("Test 5: Invalid input rejected PASSED\n");
   } else {
       printf("Test 5: Invalid input rejected FAILED\n");
       result = 1;
   }


   if (test_incomplete_header() == 0) {
       printf("Test 6: Incomplete header PASSED\n");
   } else {
       printf("Test 6: Incomplete header FAILED\n");
       result = 1;
   }


   if (test_incomplete_payload() == 0) {
       printf("Test 7: Incomplete payload PASSED\n");
   } else {
       printf("Test 7: Incomplete payload FAILED\n");
       result = 1;
   }


   if (test_fragmented_message() == 0) {
       printf("Test 8: Fragmented message PASSED\n");
   } else {
       printf("Test 8: Fragmented message FAILED\n");
       result = 1;
   }


   if (test_invalid_message_type() == 0) {
       printf("Test 9: Invalid message type rejected PASSED\n");
   } else {
       printf("Test 9: Invalid message type rejected FAILED\n");
       result = 1;
   }


   printf("\n");


   if (result == 0) {
       printf("ALL TESTS PASSED!\n");
   } else {
       printf("SOME TESTS FAILED!\n");
   }


   return result;
}
