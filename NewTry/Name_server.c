#include "headers.h"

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

    sock_ns = socket(AF_INET, SOCK_STREAM, 0); // Socket Created
    sock_c = socket(AF_INET, SOCK_STREAM, 0);
    sock_s = socket(AF_INET, SOCK_STREAM, 0);
}