#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{

  char *ip = "127.0.0.1";
  int port = 5566;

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
  printf("Bind to the port number: %d\n", port);

  if (listen(server_sock, 5) < 0)
  {
    perror("Error listening");
    close(server_sock);
    exit(EXIT_FAILURE);
  }

  printf("Listening...\n");

  while (1)
  {
    printf("Camne in\n");
    addr_size = sizeof(client_addr);
    client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &addr_size);
    if (client_sock < 0)
    {
      perror("Error accepting connection");
      close(server_sock);
      exit(EXIT_FAILURE);
    }
    printf("Client connected.\n");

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
    else
    {
      printf("Client: %s\n", buffer);
    }

    bzero(buffer, 1024);
    strcpy(buffer, "HI, THIS IS SERVER. HAVE A NICE DAY!!!");
    printf("Server: %s\n", buffer);
    if (send(client_sock, buffer, strlen(buffer), 0) < 0)
    {
      perror("Error sending data");
      close(client_sock);
      exit(EXIT_FAILURE);
    }

    close(client_sock);
    printf("Client disconnected.\n\n");
  }

  return 0;
}