#ifndef CLINK_NET_H
#define CLINK_NET_H

#include <stddef.h>

int send_all(int to_fd, const char *buffer, size_t length);

#endif
