#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#define PORT 5050
#define BUF_SIZE 2048

static int read_response(int fd, char *out, size_t out_size)
{
    size_t used = 0;
    out[0] = '\0';

    while (used + 1 < out_size) {
        ssize_t n = recv(fd, out + used, out_size - used - 1, 0);
        if (n <= 0) {
            return used > 0 ? 0 : -1;
        }
        used += (size_t)n;
        out[used] = '\0';
        fputs(out + used - n, stdout);
        fflush(stdout);

        if (strstr(out, "Enter user ID:") != NULL ||
            strstr(out, "Select item number to reserve:") != NULL ||
            strstr(out, "Session closed.") != NULL ||
            strstr(out, "AUTH_FAIL:") != NULL) {
            return 0;
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    const char *server_ip = "127.0.0.1";
    int sock_fd;
    struct sockaddr_in addr;
    char input[128];
    char buffer[BUF_SIZE];

    if (argc >= 2) {
        server_ip = argv[1];
    }

    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, server_ip, &addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid server IP\n");
        close(sock_fd);
        return 1;
    }

    if (connect(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(sock_fd);
        return 1;
    }

    if (read_response(sock_fd, buffer, sizeof(buffer)) < 0) {
        close(sock_fd);
        return 1;
    }

    if (fgets(input, sizeof(input), stdin) == NULL) {
        close(sock_fd);
        return 1;
    }
    send(sock_fd, input, strlen(input), 0);

    if (read_response(sock_fd, buffer, sizeof(buffer)) < 0) {
        close(sock_fd);
        return 1;
    }

    if (strstr(buffer, "AUTH_FAIL:") != NULL) {
        close(sock_fd);
        return 0;
    }

    if (fgets(input, sizeof(input), stdin) == NULL) {
        close(sock_fd);
        return 1;
    }
    send(sock_fd, input, strlen(input), 0);

    read_response(sock_fd, buffer, sizeof(buffer));
    close(sock_fd);
    return 0;
}
