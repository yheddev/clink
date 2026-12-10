#include "net.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERVER_IP_ADDRESS "127.0.0.1"

// HANDLE TERMINAL INPUT AND INCOMING SERVER DATA
static int chat_loop(int socket_fd)
{
    /*
     * Returns 0 when standard input or the socket reaches EOF.
     * Returns -1 on a polling or I/O error.
     */
    struct pollfd inputs[] = {
        { .fd = STDIN_FILENO, .events = POLLIN },
        { .fd = socket_fd,    .events = POLLIN }
    };

    char buffer[1024];

    for (;;) {
        if (poll(inputs, 2, -1) == -1) {
            if (errno == EINTR) {
                continue;
            }

            perror("poll");
            return -1;
        }

        for (size_t i = 0; i < 2; ++i) {
            short revents = inputs[i].revents;
            int source_fd = inputs[i].fd;

            if ((revents & POLLNVAL) != 0) {
                fprintf(stderr, "poll: invalid descriptor %d\n", source_fd);
                return -1;
            }

            if ((revents & (POLLIN | POLLHUP)) == 0) {
                if ((revents & POLLERR) != 0) {
                    fprintf(stderr, "poll: error on fd %d\n", source_fd);
                    return -1;
                }

                continue;
            }

            ssize_t count;
            do {
                count = read(source_fd, buffer, sizeof buffer);
            } while (count == -1 && errno == EINTR);

            if (count == -1) {
                perror("read");
                return -1;
            }

            if (count == 0) {
                return 0;
            }

            size_t length = (size_t)count;

            // SEND TERMINAL INPUT TO THE SERVER
            if (i == 0) {
                if (send_all(socket_fd, buffer, length) == -1) {
                    return -1;
                }

                continue;
            }

            // DISPLAY INCOMING DATA
            // Flush stdout so incoming bytes appear immediately.
            if (fwrite(buffer, 1, length, stdout) != length ||
                fflush(stdout) == EOF) {
                perror("stdout");
                return -1;
            }
        }
    }
}

int main(void)
{
    // SETTING UP THE CLIENT
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(5000)
    };

    if (inet_pton(AF_INET, SERVER_IP_ADDRESS, &addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid IPv4 address\n");
        close(fd);
        return 1;
    }

    // CONNECTING TO THE SERVER
    if (connect(fd, (const struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("connect");
        close(fd);
        return 1;
    }

    printf("Client connected to server. fd: %d\n", fd);

    int result = chat_loop(fd);
    close(fd);
    return result == -1 ? 1 : 0;
}
