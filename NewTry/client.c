#include "headers.h"

// Client server

int main()
{
    char* ip = "127.0.2.0";
    int port = 3000;

    int sock;
    struct sockaddr_in addr;
    socklen_t addr_size;

    int Message;

    sock = socket(AF_INET, SOCK_STREAM, 0);

}