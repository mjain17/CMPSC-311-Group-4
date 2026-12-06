#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "client_manager.h"
#include "protocol.h"

static ClientInfo clients[MAX_CLIENTS];
static pthread_mutex_t list_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t thread_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t thread_cond = PTHREAD_COND_INITIALIZER;
static int active_threads = 0;

static void clean_username(const char *input, char *output, int max_len)
{
    int out_pos = 0;

    if (input != NULL) {
        for (int i = 0; input[i] != '\0' && out_pos < max_len - 1; i++) {
            char ch = input[i];
            if (ch >= 32 && ch != 127 && ch != '\n' && ch != '\r') {
                output[out_pos++] = ch;
            }
        }
    }

    output[out_pos] = '\0';

    if (out_pos == 0) {
        snprintf(output, max_len, "user");
    }
}

static int equals_ignore_case(const char *a, const char *b)
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

void init_client_manager(void)
{
    pthread_mutex_lock(&list_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].sockfd = -1;
        clients[i].username[0] = '\0';
        clients[i].ip[0] = '\0';
        clients[i].port = 0;
        clients[i].active = false;
        clients[i].registered = false;
        pthread_mutex_init(&clients[i].send_mutex, NULL);
    }
    pthread_mutex_unlock(&list_mutex);
}

void cleanup_client_manager(void)
{
    for (int i = 0; i < MAX_CLIENTS; i++) {
        pthread_mutex_destroy(&clients[i].send_mutex);
    }
    pthread_mutex_destroy(&list_mutex);
    pthread_cond_destroy(&thread_cond);
    pthread_mutex_destroy(&thread_mutex);
}

int add_client(int sockfd, const char *ip, uint16_t port)
{
    int slot = -1;

    pthread_mutex_lock(&list_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!clients[i].active) {
            clients[i].sockfd = sockfd;
            clients[i].username[0] = '\0';
            if (ip != NULL) {
                snprintf(clients[i].ip, sizeof(clients[i].ip), "%s", ip);
            } else {
                clients[i].ip[0] = '\0';
            }
            clients[i].port = port;
            clients[i].active = true;
            clients[i].registered = false;
            slot = i;
            break;
        }
    }
    pthread_mutex_unlock(&list_mutex);

    return slot;
}

int register_client(int index, const char *raw_name, char *out_name, int out_size,
                    const char **err_reason)
{
    char clean_name[MAX_USERNAME_LEN + 1];
    clean_username(raw_name, clean_name, sizeof(clean_name));

    pthread_mutex_lock(&list_mutex);
    if (index < 0 || index >= MAX_CLIENTS || !clients[index].active) {
        pthread_mutex_unlock(&list_mutex);
        if (err_reason != NULL) {
            *err_reason = "Client session not active.";
        }
        return -1;
    }

    if (clients[index].registered) {
        pthread_mutex_unlock(&list_mutex);
        if (err_reason != NULL) {
            *err_reason = "Already registered.";
        }
        return -1;
    }

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (i != index && clients[i].active && clients[i].registered) {
            if (equals_ignore_case(clients[i].username, clean_name)) {
                pthread_mutex_unlock(&list_mutex);
                if (err_reason != NULL) {
                    *err_reason = "Username is already taken.";
                }
                return -1;
            }
        }
    }

    snprintf(clients[index].username, sizeof(clients[index].username), "%s", clean_name);
    clients[index].registered = true;
    pthread_mutex_unlock(&list_mutex);

    if (out_name != NULL && out_size > 0) {
        snprintf(out_name, out_size, "%s", clean_name);
    }
    return 0;
}

int get_client_username(int index, char *out_name, int out_size)
{
    if (out_name == NULL || out_size <= 0) {
        return -1;
    }

    pthread_mutex_lock(&list_mutex);
    if (index < 0 || index >= MAX_CLIENTS ||
        !clients[index].active || !clients[index].registered) {
        pthread_mutex_unlock(&list_mutex);
        return -1;
    }

    snprintf(out_name, out_size, "%s", clients[index].username);
    pthread_mutex_unlock(&list_mutex);
    return 0;
}

int send_to_client(int index, uint32_t msg_type, const char *text)
{
    if (text == NULL || index < 0 || index >= MAX_CLIENTS) {
        return -1;
    }

    size_t len = strlen(text);
    if (len > MAX_PAYLOAD_SIZE) {
        len = MAX_PAYLOAD_SIZE;
    }

    pthread_mutex_lock(&list_mutex);
    if (!clients[index].active || clients[index].sockfd < 0) {
        pthread_mutex_unlock(&list_mutex);
        return -1;
    }
    int fd = clients[index].sockfd;
    pthread_mutex_lock(&clients[index].send_mutex);
    pthread_mutex_unlock(&list_mutex);

    int rc = protocol_send_message(fd, msg_type, text, (uint32_t)len);

    pthread_mutex_unlock(&clients[index].send_mutex);
    return rc;
}

void broadcast_chat(const char *message, int exclude_fd)
{
    if (message == NULL) {
        return;
    }

    size_t len = strlen(message);
    if (len > MAX_PAYLOAD_SIZE) {
        len = MAX_PAYLOAD_SIZE;
    }

    int target_fds[MAX_CLIENTS];
    int target_slots[MAX_CLIENTS];
    int count = 0;

    pthread_mutex_lock(&list_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && clients[i].registered &&
            clients[i].sockfd >= 0 && clients[i].sockfd != exclude_fd) {
            target_fds[count] = clients[i].sockfd;
            target_slots[count] = i;
            count++;
        }
    }
    pthread_mutex_unlock(&list_mutex);

    for (int i = 0; i < count; i++) {
        int slot = target_slots[i];
        int fd = target_fds[i];

        pthread_mutex_lock(&list_mutex);
        bool still_same = (clients[slot].active && clients[slot].sockfd == fd);
        if (still_same) {
            pthread_mutex_lock(&clients[slot].send_mutex);
        }
        pthread_mutex_unlock(&list_mutex);

        if (still_same) {
            protocol_send_message(fd, MSG_CHAT, message, (uint32_t)len);
            pthread_mutex_unlock(&clients[slot].send_mutex);
        }
    }
}

void remove_client(int index, int announce_leave)
{
    int fd_to_close = -1;
    bool was_registered = false;
    char saved_name[MAX_USERNAME_LEN + 1] = "";

    pthread_mutex_lock(&list_mutex);
    if (index >= 0 && index < MAX_CLIENTS && clients[index].active) {
        fd_to_close = clients[index].sockfd;
        was_registered = clients[index].registered;
        snprintf(saved_name, sizeof(saved_name), "%s", clients[index].username);

        clients[index].sockfd = -1;
        clients[index].username[0] = '\0';
        clients[index].ip[0] = '\0';
        clients[index].port = 0;
        clients[index].active = false;
        clients[index].registered = false;
    }
    pthread_mutex_unlock(&list_mutex);

    if (fd_to_close >= 0) {
        pthread_mutex_lock(&clients[index].send_mutex);
        close(fd_to_close);
        pthread_mutex_unlock(&clients[index].send_mutex);
    }

    if (announce_leave && was_registered) {
        char leave_msg[MAX_USERNAME_LEN + 64];
        snprintf(leave_msg, sizeof(leave_msg), "%s left the chat.", saved_name);
        printf("%s\n", leave_msg);
        fflush(stdout);
        broadcast_chat(leave_msg, -1);
    }
}

void close_all_clients(const char *notice)
{
    size_t len = (notice != NULL) ? strlen(notice) : 0;
    if (len > MAX_PAYLOAD_SIZE) {
        len = MAX_PAYLOAD_SIZE;
    }

    for (int i = 0; i < MAX_CLIENTS; i++) {
        pthread_mutex_lock(&list_mutex);
        int fd = clients[i].active ? clients[i].sockfd : -1;
        bool is_active = clients[i].active;
        if (is_active) {
            pthread_mutex_lock(&clients[i].send_mutex);
        }
        pthread_mutex_unlock(&list_mutex);

        if (is_active && fd >= 0) {
            if (len > 0) {
                protocol_send_message(fd, MSG_ERROR, notice, (uint32_t)len);
            }
            shutdown(fd, SHUT_RDWR);
            close(fd);
            pthread_mutex_unlock(&clients[i].send_mutex);

            pthread_mutex_lock(&list_mutex);
            clients[i].sockfd = -1;
            clients[i].username[0] = '\0';
            clients[i].ip[0] = '\0';
            clients[i].port = 0;
            clients[i].active = false;
            clients[i].registered = false;
            pthread_mutex_unlock(&list_mutex);
        }
    }
}

void note_thread_started(void)
{
    pthread_mutex_lock(&thread_mutex);
    active_threads++;
    pthread_mutex_unlock(&thread_mutex);
}

void note_thread_finished(void)
{
    pthread_mutex_lock(&thread_mutex);
    if (active_threads > 0) {
        active_threads--;
    }
    if (active_threads == 0) {
        pthread_cond_signal(&thread_cond);
    }
    
    pthread_mutex_unlock(&thread_mutex);
}

void wait_for_all_threads(void)

{
    pthread_mutex_lock(&thread_mutex);
    while (active_threads > 0) {
        pthread_cond_wait(&thread_cond, &thread_mutex);
    }
    
    pthread_mutex_unlock(&thread_mutex);


}