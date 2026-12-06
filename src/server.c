#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERVER_IP_ADDRESS "127.0.0.1"

int main(void) {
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
	
	int first_client_fd = accept(fd, NULL, NULL);
	if (first_client_fd == -1) {
	    perror("accept first client");
	    close(fd);
	    return 1;
	}
	printf("First client connected. fd = %d\n", first_client_fd);
	
	int second_client_fd = accept(fd, NULL, NULL);
	if (second_client_fd == -1) {
	    perror("accept second client");
	    close(first_client_fd);
	    close(fd);
	    return 1;
	}
	printf("Second client connected. fd = %d\n", second_client_fd);
	
	close(first_client_fd);
	close(second_client_fd);
	close(fd);
	return 0;
}
