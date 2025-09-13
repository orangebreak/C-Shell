# Makefile for networking client and server

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -I.
OPENSSL_CFLAGS = $(shell pkg-config --cflags openssl 2>/dev/null || echo "-I/usr/local/include -I/opt/homebrew/include")
OPENSSL_LIBS = $(shell pkg-config --libs openssl 2>/dev/null || echo "-L/usr/local/lib -L/opt/homebrew/lib -lssl -lcrypto")

TARGETS = client server

all: $(TARGETS)

client: client.o sham.h
	$(CC) $(CFLAGS) -o client client.o

server: server.o sham.h
	$(CC) $(CFLAGS) -o server server.o $(OPENSSL_LIBS)

client.o: client.c sham.h
	$(CC) $(CFLAGS) -c client.c

server.o: server.c sham.h
	$(CC) $(CFLAGS) $(OPENSSL_CFLAGS) -c server.c

clean:
	rm -f *.o $(TARGETS)

.PHONY: all clean
