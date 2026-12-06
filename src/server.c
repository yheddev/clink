#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>

#define SERVER_IP_ADDRESS "127.0.0.1"

int main(void) {

	//SETTING UP THE SERVER
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd == -1){
		perror("socket");
		return 1;
	}	

	struct sockaddr_in addr = {
		.sin_family = AF_INET,
		.sin_port = htons(5000)	
	};

	if (inet_pton(AF_INET, SERVER_IP_ADDRESS, &addr.sin_addr) != 1) {
		fprintf(stderr, "Invalid IPv4 address");
		close(fd);
		return 1;
	}

	if (bind(fd, (struct sockaddr *)&addr, sizeof addr) == -1){
		perror("bind");
	    close(fd);
	    return 1;
	}

	if (listen(fd, 2) == -1) {
	    perror("listen");
	    close(fd);
	    return 1;
	}
	
	puts("Waiting for connections");

	//FIRST CLIENT	
	int first_client_fd = accept(fd, NULL, NULL);
	if (first_client_fd == -1) {
	    perror("accept first client");
	    close(fd);
	    return 1;
	}
	printf("First client connected. fd = %d\n", first_client_fd);

	//SECOND CLIENT
	int second_client_fd = accept(fd, NULL, NULL);
	if (second_client_fd == -1) {
	    perror("accept second client");
	    close(first_client_fd);
	    close(fd);
	    return 1;
	}
	printf("Second client connected. fd = %d\n", second_client_fd);

	//MESSAGE TRANSFER
	int status = 1;
    char buffer[1024];

    ssize_t bytes_read;
    do {
        bytes_read = read(first_client_fd, buffer, sizeof buffer);
    } while (bytes_read == -1 && errno == EINTR);

    if (bytes_read == -1) {
        perror("read from first client");
        goto cleanup;
    }

    size_t length = (size_t)bytes_read;
    size_t sent_total = 0;

    while (sent_total < length) {
        ssize_t sent = send(second_client_fd, buffer + sent_total,
                            length - sent_total, MSG_NOSIGNAL);

        if (sent == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("send to second client");
            goto cleanup;
        }

        if (sent == 0) {
            fputs("send made no progress\n", stderr);
            goto cleanup;
        }

        sent_total += (size_t)sent;
    }

    status = 0;

cleanup:
    close(first_client_fd);
    close(second_client_fd);
    close(fd);
    return status;
}

