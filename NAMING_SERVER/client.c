#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{

  char *ip = "127.32.32.0";
  int port = 3001;

  int sock;
  struct sockaddr_in addr;
  socklen_t addr_size;
  char buffer[1024];
  int n;

  sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock < 0)
  {
    perror("Socket error");
    exit(1);
  }
  printf("TCP server socket created.\n");

  memset(&addr, '\0', sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = port;
  addr.sin_addr.s_addr = inet_addr(ip);

  connect(sock, (struct sockaddr *)&addr, sizeof(addr));
  printf("Connected to the server.\n");

  // printf("Port : %d | IP : %d\n", htons(addr.sin_port), addr.sin_addr.s_addr);

  bzero(buffer, 1024);
  strcpy(buffer, "HELLO, THIS IS CLIENT.");
  printf("Client: %s\n", buffer);
  if (send(sock, buffer, strlen(buffer), 0) < 0)
  {
    perror("Error sending data");
    close(sock);
    exit(EXIT_FAILURE);
  }

  bzero(buffer, 1024);
  int bytesReceived = recv(sock, buffer, sizeof(buffer), 0);
  if (bytesReceived == -1)
  {
    perror("Error receiving data");
    close(sock);
    exit(EXIT_FAILURE);
  }
  else if (bytesReceived == 0)
  {
    printf("Remote peer has closed the connection\n");
  }
  else
  {
    printf("Server: %s\n", buffer);
  }

  close(sock);
  printf("Disconnected from the server.\n");

  return 0;
}