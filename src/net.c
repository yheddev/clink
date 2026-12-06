#include "net.h"

#include <errno.h>
#include <stdio.h>       
#include <sys/socket.h>  

//SEND ALL REQUESTED BYTES TO A SOCKET
int send_all(int to_fd, const char *buffer, size_t length) {
	/*
		code '0' when bytes are successfully sent
		code '-1' when bytes are NOT successfully sent
	*/
	size_t sent_total = 0;

	while (sent_total < length) {
		ssize_t sent = send(to_fd, buffer + sent_total, length - sent_total, MSG_NOSIGNAL);

		if (sent == -1 && errno == EINTR) {
			continue;
		}

		if (sent <= 0) {
			if (sent == 0) {
				errno = EIO;
			}
			perror("send");
			return -1;
		}
		sent_total += (size_t)sent;
	}

	return 0;
}
