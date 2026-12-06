#ifndef CLIENT_MANAGER_H
#define CLIENT_MANAGER_H

#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

#define MAX_CLIENTS 60
#define MAX_USERNAME_LEN 30

typedef struct 

{
    int sockfd;
    char username[MAX_USERNAME_LEN + 1];
    char ip[INET_ADDRSTRLEN];
    uint16_t port;
    bool active;
    bool registered;
    pthread_mutex_t send_mutex;
} 

ClientInfo;

void init_client_manager(void);
void cleanup_client_manager(void);
int add_client(int sockfd, const char *ip, uint16_t port);
int register_client(int index, const char *raw_name, char *out_name, int out_size,
                    const char **err_reason);
int get_client_username(int index, char *out_name, int out_size);
int send_to_client(int index, uint32_t msg_type, const char *text);
void broadcast_chat(const char *message, int exclude_fd);
void remove_client(int index, int announce_leave);
void close_all_clients(const char *notice);
void note_thread_started(void);
void note_thread_finished(void);
void wait_for_all_threads(void);

#endif