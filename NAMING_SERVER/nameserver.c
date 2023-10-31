#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <arpa/inet.h>

bool detector(char *message)
{
    if (strcmp(message, "1001"))
    {
        return 1;
    }
    else if (strcmp(message, "1002"))
    {
        return 0;
    }
    else
    {
        return -1;
    }
}

int main()
{

    char *ip = "32.32.32.0";
    int port = 3000;

    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size;
    char buffer[1024];

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0)
    {
        perror("Socket error");
        exit(1);
    }
    printf("TCP server socket created.\n");

    memset(&server_addr, '\0', sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = port;
    server_addr.sin_addr.s_addr = inet_addr(ip);

    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("Bind error");
        exit(EXIT_FAILURE);
    }

    if (listen(server_sock, 5) < 0)
    {
        perror("Error listening");
        close(server_sock);
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        addr_size = sizeof(client_addr);
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &addr_size);
        if (client_sock < 0)
        {
            perror("Error accepting connection");
            close(server_sock);
            exit(EXIT_FAILURE);
        }

        bzero(buffer, 1024);
        int bytesReceived = recv(client_sock, buffer, sizeof(buffer), 0);
        if (bytesReceived == -1)
        {
            perror("Error receiving data");
            close(client_sock);
            exit(EXIT_FAILURE);
        }
        else if (bytesReceived == 0)
        {
            printf("Remote peer has closed the connection\n");
        }

        if (detector(buffer))
        {
            bzero(buffer, 1024);
            strcpy(buffer, "HI, THIS IS SERVER. HAVE A NICE DAY!!!");
            if (send(client_sock, buffer, strlen(buffer), 0) < 0)
            {
                perror("Error sending data");
                close(client_sock);
                exit(EXIT_FAILURE);
            }
        }

        close(client_sock);
    }

    return 0;
}