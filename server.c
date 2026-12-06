#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "client_manager.h"
#include "protocol.h"

#define BACKLOG 16

typedef struct {
    int sockfd;
    char ip[INET_ADDRSTRLEN];
    uint16_t port;
    int client_index;
} ThreadArgs;

static volatile sig_atomic_t keep_running = 1;
static int server_fd = -1;

static void handle_sigint(int sig)
{
    (void)sig;
    keep_running = 0;
    if (server_fd >= 0) {
        close(server_fd);
        server_fd = -1;
    }
}

static void *handle_client(void *arg)
{
    ThreadArgs *args = (ThreadArgs *)arg;
    int sockfd = args->sockfd;
    int index = args->client_index;
    char ip[INET_ADDRSTRLEN];
    uint16_t port = args->port;

    snprintf(ip, sizeof(ip), "%s", args->ip);
    free(args);

    while (keep_running) {
        struct MessageHeader header;
        char *payload = NULL;

        int status = protocol_receive_message(sockfd, &header, &payload);
        if (status == -1) {
            break;
        }

        if (header.type == MSG_LOGIN) {
            char name[MAX_USERNAME_LEN + 1];
            const char *err_reason = NULL;
            if (register_client(index, payload, name, sizeof(name), &err_reason) == 0) {
                char join_msg[MAX_USERNAME_LEN + 96];
                snprintf(join_msg, sizeof(join_msg), "%s (%s:%u) joined the chat.",
                         name, ip, (unsigned)port);
                printf("%s\n", join_msg);
                fflush(stdout);
                broadcast_chat(join_msg, -1);
            } else {
                const char *msg = (err_reason != NULL) ? err_reason : "Login failed.";
                send_to_client(index, MSG_ERROR, msg);
            }
        } else if (header.type == MSG_CHAT) {
            char sender[MAX_USERNAME_LEN + 1];
            if (get_client_username(index, sender, sizeof(sender)) != 0) {
                send_to_client(index, MSG_ERROR, "Please log in first.");
            } else if (payload != NULL && header.payload_length > 0) {
                char chat_line[MAX_PAYLOAD_SIZE + MAX_USERNAME_LEN + 8];
                snprintf(chat_line, sizeof(chat_line), "%s: %.*s",
                         sender, (int)(MAX_PAYLOAD_SIZE - MAX_USERNAME_LEN - 4), payload);
                broadcast_chat(chat_line, -1);
            }
        } else if (header.type == MSG_LOGOUT) {
            free(payload);
            break;
        }

        free(payload);
    }

    remove_client(index, 1);
    note_thread_finished();
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        printf("Usage: %s <port>\n", argv[0]);
        return 1;
    }

    int port_num = atoi(argv[1]);
    if (port_num <= 0 || port_num > 65535) {
        printf("Invalid port number.\n");
        return 1;
    }
    uint16_t port = (uint16_t)port_num;

    /* Ignore SIGPIPE because protocol_send_message calls send() with flags = 0 */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        return 1;
    }

    int reuse = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen failed");
        close(server_fd);
        return 1;
    }

    init_client_manager();
    printf("Server running on port %u...\n", (unsigned)port);
    fflush(stdout);

    while (keep_running) {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &addr_len);

        if (client_fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            if (keep_running) {
                perror("accept failed");
            }
            break;
        }

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
        uint16_t client_port = ntohs(client_addr.sin_port);

        int slot = add_client(client_fd, client_ip, client_port);
        if (slot < 0) {
            const char *full_msg = "Server is full.";
            protocol_send_message(client_fd, MSG_ERROR, full_msg, (uint32_t)strlen(full_msg));
            close(client_fd);
            continue;
        }

        ThreadArgs *args = malloc(sizeof(ThreadArgs));
        if (args == NULL) {
            remove_client(slot, 0);
            continue;
        }

        args->sockfd = client_fd;
        snprintf(args->ip, sizeof(args->ip), "%s", client_ip);
        args->port = client_port;
        args->client_index = slot;

        note_thread_started();

        pthread_t tid;
        if (pthread_create(&tid, NULL, handle_client, args) != 0) {
            perror("pthread_create failed");
            note_thread_finished();
            remove_client(slot, 0);
            free(args);
            continue;
        }

        pthread_detach(tid);
    }

    close_all_clients("Server is shutting down.");
    if (server_fd >= 0) {
        close(server_fd);
        
    }

    
    wait_for_all_threads();
    cleanup_client_manager();

    printf("Server shut down.\n");
    return 0;


}