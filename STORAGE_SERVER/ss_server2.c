#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

void *client_connect(void *arg)
{
    int port = 3001;
    char *ip = "127.0.0.1";

    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size;
    char buffer[1024];

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    printf(":) :) :) [+]TCP server socket created.\n");

    memset(&server_addr, '\0', sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = port;
    server_addr.sin_addr.s_addr = inet_addr(ip);

    bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr));

    printf(":) :) :)[+]Bind to the port number: %d\n", port);

    listen(server_sock, 1);
    printf("Listening...\n");

    while (1)
    {
        // printf("===3000==== came in");
        addr_size = sizeof(client_addr);
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &addr_size);
        printf(":) :) :)[+]Client connected.\n");

        bzero(buffer, 1024);
        recv(client_sock, buffer, sizeof(buffer), 0);
        // sleep(2);
        printf(":) :) :)[<-]Client: %s\n", buffer);

        bzero(buffer, 1024);
        strcpy(buffer, "Hello Client, I am Storage Server"); // Here we are sending the port number of Storage Server to the Client
        printf(":) :) :)[->]SS: %s\n", buffer);
        send(client_sock, buffer, strlen(buffer), 0);
        // sleep(2);

        close(client_sock);
        printf(":) :) :)=Disconnected from client\n");
    }
}
void *naming_server(void *arg)
{
    int port = 4000;
    char *ip = "127.0.0.1";
    int sock;
    struct sockaddr_in addr;
    socklen_t addr_size;
    char buffer[1024];

    sock = socket(AF_INET, SOCK_STREAM, 0);
    printf(":) :) :)TCP server socket created.\n");

    memset(&addr, '\0', sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = port;
    addr.sin_addr.s_addr = inet_addr(ip);

    connect(sock, (struct sockaddr *)&addr, sizeof(addr));
    printf(":) :) :)Connected to the server.\n");

    while (1)
    {

        bzero(buffer, 1024);
        strcpy(buffer, "HELLO Naming Server, this is Storage Server Acting as a client.");
        printf(":) :) :)[->]NM: %s\n", buffer);
        send(sock, buffer, strlen(buffer), 0);
        // sleep(2);
        bzero(buffer, 1024);
        recv(sock, buffer, sizeof(buffer), 0);
        // sleep(2);
        printf(":) :) :)[<-]SS: %s\n", buffer);

        if (strcmp(buffer, "###") == 0)     //exit
        {
            break;
        }
    }

    close(sock);
    printf(":) :) :)Disconnected from the server.\n");
}
int main()
{

    pthread_t ns, client;
    pthread_create(&ns, NULL, naming_server, NULL);
    pthread_create(&client, NULL, client_connect, NULL);

    pthread_join(ns, NULL);
    pthread_join(client, NULL);
    return 0;
}
