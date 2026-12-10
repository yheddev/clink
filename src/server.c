#include "net.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>
#include <poll.h>

#define SERVER_IP_ADDRESS "127.0.0.1"

// READ ONE CHUNK FROM A SOCKET AND FORWARD IT TO ANOTHER
static int forward_once(int from_fd, int to_fd) {
	/*
	 * Returns 1 after successfully forwarding a chunk of data.
	 * Returns 0 when the input stream reaches EOF.
	 * Returns -1 on a read or send error.
	 */
	char buffer[1024];
	
	ssize_t bytes_read;
	do {
		bytes_read = read(from_fd, buffer, sizeof buffer);
	} while (bytes_read == -1 && errno == EINTR);

	if (bytes_read == -1) {
		perror("read");
		return -1;
	}

	if (bytes_read == 0) {
			return 0;
		}

	size_t length = (size_t)bytes_read;

	int result = send_all(to_fd, buffer, length);
	if (result == -1) {
		return -1;
	}

	return 1;
}

// RELAY DATA BETWEEN TWO CONNECTED CLIENTS
static int relay_clients(int first_fd, int second_fd)
{
	/*
	 * Returns 0 when either client's input stream reaches EOF.
	 * Returns -1 on a polling, read, or send error.
	 */
	 
    struct pollfd clients[] = {
        { .fd = first_fd,  .events = POLLIN },
        { .fd = second_fd, .events = POLLIN }
    };

    for (;;) {
        if (poll(clients, 2, -1) == -1) {
            if (errno == EINTR) {
                continue;
            }

            perror("poll");
            return -1;
        }

        for (size_t i = 0; i < 2; ++i) {
            short revents = clients[i].revents;
            int source_fd = clients[i].fd;

            if ((revents & POLLNVAL) != 0) {
                fprintf(stderr, "poll: invalid descriptor %d\n", source_fd);
                return -1;
            }

            if ((revents & (POLLIN | POLLHUP)) == 0) {
                if ((revents & POLLERR) != 0) {
                    fprintf(stderr, "poll: socket error on fd %d\n", source_fd);
                    return -1;
                }

                continue;
            }

            int recipient_fd = clients[1 - i].fd;
            int result = forward_once(source_fd, recipient_fd);

            if (result <= 0) {
                return result;
            }
        }
    }
}

int main(void) {

	// SETTING UP THE SERVER
	int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (listen_fd == -1){
		perror("socket");
		return 1;
	}	

	struct sockaddr_in addr = {
		.sin_family = AF_INET,
		.sin_port = htons(5000)	
	};

	if (inet_pton(AF_INET, SERVER_IP_ADDRESS, &addr.sin_addr) != 1) {
		fprintf(stderr, "Invalid IPv4 address");
		close(listen_fd);
		return 1;
	}

	if (bind(listen_fd, (struct sockaddr *)&addr, sizeof addr) == -1){
		perror("bind");
	    close(listen_fd);
	    return 1;
	}

	if (listen(listen_fd, 2) == -1) {
	    perror("listen");
	    close(listen_fd);
	    return 1;
	}
	
	puts("Waiting for connections");

	// FIRST CLIENT	
	int first_client_fd = accept(listen_fd, NULL, NULL);
	if (first_client_fd == -1) {
	    perror("accept first client");
	    close(listen_fd);
	    return 1;
	}
	printf("First client connected. fd = %d\n", first_client_fd);

	// SECOND CLIENT
	int second_client_fd = accept(listen_fd, NULL, NULL);
	if (second_client_fd == -1) {
	    perror("accept second client");
	    close(first_client_fd);
	    close(listen_fd);
	    return 1;
	}
	printf("Second client connected. fd = %d\n", second_client_fd);

	int result = relay_clients(first_client_fd, second_client_fd);
	
	close(first_client_fd);
	close(second_client_fd);
	close(listen_fd);
	
	return result == -1 ? 1 : 0;
} 

