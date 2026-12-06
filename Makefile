CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g -pthread

.PHONY: all client server clean

all: client server

client: build/clink

server: build/clink-server

build/clink: src/client.c src/net.c src/ui.c src/msg_queue.c \
             src/net.h src/ui.h src/msg_queue.h | build
	$(CC) $(CFLAGS) src/client.c src/net.c src/ui.c src/msg_queue.c -o $@

build/clink-server: src/server.c src/net.c src/msg_queue.c \
                    src/net.h src/msg_queue.h | build
	$(CC) $(CFLAGS) src/server.c src/net.c src/msg_queue.c -o $@

build:
	mkdir -p build

clean:
	rm -f build/clink build/clink-server


