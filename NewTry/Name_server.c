#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// Naming Server

int main()
{
    char* ip = "127.0.1.0";
    int port_c = 3000;
    int port_s = 2000;

    int sock_ns, sock_c, sock_s;
    struct sockaddr_in addr_ns, addr_c, addr_s;
    socklen_t addr_size;

    int Message;
}