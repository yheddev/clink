#include "net.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>
#include <poll.h>

#define SERVER_IP_ADDRESS "127.0.0.1"

//READ ONE CHUNK FROM A SOCKET AND FORWARD IT TO ANOTHER
static int forward_once(int from_fd, int to_fd) {
	/*
		code '1' when bytes are successfully sent
		code '-1' in case of a read or send error
		code 0 at end of input stream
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

	int result = forward_once(first_client_fd, second_client_fd);
	
	close(first_client_fd);
	close(second_client_fd);
	close(fd);
	
	return result == -1 ? 1 : 0;
} 

