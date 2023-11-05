#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// Client server

int main()
{
    char* ip = "127.0.2.0";
    int port = 3000;

    int sock;
    struct sockaddr_in addr;
    socklen_t addr_size;

    int Message;
}