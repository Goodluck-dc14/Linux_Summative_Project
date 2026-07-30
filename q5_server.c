#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#define PORT 5050
#define MAX_CLIENTS 8
#define BACKLOG 8
#define BUF_SIZE 256
#define MAX_USERS 5
#define MAX_EQUIPMENT 5

typedef struct {
    char id[32];
    int in_use;
} User;

typedef struct {
    char name[64];
    int reserved;
    char reserved_by[32];
} Equipment;

static User valid_users[MAX_USERS] = {
    {"STU001", 0},
    {"STU002", 0},
    {"RES001", 0},
    {"RES002", 0},
    {"LABADMIN", 0}
};

static Equipment equipment[MAX_EQUIPMENT] = {
    {"Microscope-A", 0, ""},
    {"Spectrometer-B", 0, ""},
    {"Centrifuge-C", 0, ""},
    {"Oscilloscope-D", 0, ""},
    {"3DPrinter-E", 0, ""}
};

static int connected_count = 0;
static pthread_mutex_t state_lock = PTHREAD_MUTEX_INITIALIZER;

static void trim_newline(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

static int send_msg(int fd, const char *msg)
{
    size_t len = strlen(msg);
    ssize_t sent = send(fd, msg, len, 0);
    return sent < 0 ? -1 : 0;
}

static int recv_line(int fd, char *buf, size_t size)
{
    size_t i = 0;
    while (i + 1 < size) {
        char c;
        ssize_t n = recv(fd, &c, 1, 0);
        if (n <= 0) {
            return -1;
        }
        if (c == '\n') {
            break;
        }
        if (c != '\r') {
            buf[i++] = c;
        }
    }
    buf[i] = '\0';
    return 0;
}

static int authenticate_user(const char *user_id)
{
    int i;
    for (i = 0; i < MAX_USERS; i++) {
        if (strcmp(valid_users[i].id, user_id) == 0) {
            return i;
        }
    }
    return -1;
}

static void print_server_status(void)
{
    int i;
    printf("---- Server Status ----\n");
    printf("Connected users: %d\n", connected_count);
    for (i = 0; i < MAX_USERS; i++) {
        if (valid_users[i].in_use) {
            printf("  Active: %s\n", valid_users[i].id);
        }
    }
    printf("Equipment reservation status:\n");
    for (i = 0; i < MAX_EQUIPMENT; i++) {
        if (equipment[i].reserved) {
            printf("  [%d] %s -> reserved by %s\n", i + 1, equipment[i].name, equipment[i].reserved_by);
        } else {
            printf("  [%d] %s -> available\n", i + 1, equipment[i].name);
        }
    }
    printf("-----------------------\n");
    fflush(stdout);
}

static void build_equipment_list(char *out, size_t out_size)
{
    int i;
    size_t used = 0;
    used += (size_t)snprintf(out + used, out_size - used, "Available equipment:\n");
    for (i = 0; i < MAX_EQUIPMENT; i++) {
        used += (size_t)snprintf(out + used, out_size - used, "%d. %s (%s)\n",
                                 i + 1,
                                 equipment[i].name,
                                 equipment[i].reserved ? "reserved" : "available");
        if (used >= out_size) {
            break;
        }
    }
    snprintf(out + used, out_size - used, "Select item number to reserve:\n");
}

static void *client_handler(void *arg)
{
    int client_fd = *(int *)arg;
    free(arg);

    char buf[BUF_SIZE];
    char response[1024];
    int user_index = -1;
    char user_id[32];

    if (send_msg(client_fd, "Enter user ID:\n") < 0) {
        close(client_fd);
        return NULL;
    }

    if (recv_line(client_fd, buf, sizeof(buf)) < 0) {
        close(client_fd);
        return NULL;
    }
    trim_newline(buf);
    strncpy(user_id, buf, sizeof(user_id) - 1);
    user_id[sizeof(user_id) - 1] = '\0';

    pthread_mutex_lock(&state_lock);
    user_index = authenticate_user(user_id);
    if (user_index < 0) {
        pthread_mutex_unlock(&state_lock);
        send_msg(client_fd, "AUTH_FAIL: Unauthorized user\n");
        close(client_fd);
        return NULL;
    }
    if (valid_users[user_index].in_use) {
        pthread_mutex_unlock(&state_lock);
        send_msg(client_fd, "AUTH_FAIL: User already connected\n");
        close(client_fd);
        return NULL;
    }
    valid_users[user_index].in_use = 1;
    connected_count++;
    print_server_status();
    pthread_mutex_unlock(&state_lock);

    send_msg(client_fd, "AUTH_OK: Authentication successful\n");

    pthread_mutex_lock(&state_lock);
    build_equipment_list(response, sizeof(response));
    pthread_mutex_unlock(&state_lock);
    send_msg(client_fd, response);

    if (recv_line(client_fd, buf, sizeof(buf)) < 0) {
        pthread_mutex_lock(&state_lock);
        valid_users[user_index].in_use = 0;
        connected_count--;
        print_server_status();
        pthread_mutex_unlock(&state_lock);
        close(client_fd);
        return NULL;
    }

    int choice = atoi(buf);
    pthread_mutex_lock(&state_lock);
    if (choice < 1 || choice > MAX_EQUIPMENT) {
        snprintf(response, sizeof(response), "RESERVE_FAIL: Invalid equipment selection\n");
    } else if (equipment[choice - 1].reserved) {
        snprintf(response, sizeof(response),
                 "RESERVE_FAIL: %s is already reserved by %s\n",
                 equipment[choice - 1].name,
                 equipment[choice - 1].reserved_by);
    } else {
        equipment[choice - 1].reserved = 1;
        strncpy(equipment[choice - 1].reserved_by, user_id, sizeof(equipment[choice - 1].reserved_by) - 1);
        equipment[choice - 1].reserved_by[sizeof(equipment[choice - 1].reserved_by) - 1] = '\0';
        snprintf(response, sizeof(response),
                 "RESERVE_OK: %s reserved successfully for %s\n",
                 equipment[choice - 1].name, user_id);
    }
    print_server_status();
    pthread_mutex_unlock(&state_lock);

    send_msg(client_fd, response);

    snprintf(response, sizeof(response), "Session closed. Goodbye, %s\n", user_id);
    send_msg(client_fd, response);

    pthread_mutex_lock(&state_lock);
    valid_users[user_index].in_use = 0;
    connected_count--;
    print_server_status();
    pthread_mutex_unlock(&state_lock);

    close(client_fd);
    return NULL;
}

int main(void)
{
    int server_fd;
    struct sockaddr_in addr;
    int opt = 1;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("Lab equipment booking server listening on port %d\n", PORT);
    printf("Valid users: STU001 STU002 RES001 RES002 LABADMIN\n");
    fflush(stdout);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int *client_fd = malloc(sizeof(int));
        pthread_t tid;

        if (client_fd == NULL) {
            continue;
        }

        *client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (*client_fd < 0) {
            free(client_fd);
            if (errno == EINTR) {
                continue;
            }
            perror("accept");
            continue;
        }

        if (pthread_create(&tid, NULL, client_handler, client_fd) != 0) {
            close(*client_fd);
            free(client_fd);
            continue;
        }
        pthread_detach(tid);
    }

    close(server_fd);
    return 0;
}
