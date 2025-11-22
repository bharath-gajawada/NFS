CC = gcc
CFLAGS = -Wall -pthread -g
TARGETS = naming_server storage_server client

all: $(TARGETS)

naming_server: naming_server.c common.h
	$(CC) $(CFLAGS) -o naming_server naming_server.c

storage_server: storage_server.c common.h
	$(CC) $(CFLAGS) -o storage_server storage_server.c

client: client.c common.h
	$(CC) $(CFLAGS) -o client client.c

clean:
	rm -f $(TARGETS)
	rm -rf storage0 storage1 storage2

.PHONY: all clean
