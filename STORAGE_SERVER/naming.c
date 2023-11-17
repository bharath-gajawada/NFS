#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

void *storage_server(void *arg)
{

  // storage server
  char *ip = "127.0.0.1";
  int port = *(int*) arg; 
  port += 4000;    

  int server_sock, client_sock;
  struct sockaddr_in server_addr, client_addr;
  socklen_t addr_size;
  char buffer[1024];
  
  server_sock = socket(AF_INET, SOCK_STREAM, 0);
  printf("[+}TCP server socket created.\n");

  memset(&server_addr, '\0', sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = port;
  server_addr.sin_addr.s_addr = inet_addr(ip);

  bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));

  printf("[+]Bind to the port number: %d\n", port);

  listen(server_sock, 1);
  printf("Listening...\n");

  while(1){
    addr_size = sizeof(client_addr);
    client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_size);
    printf("[+]SS connected.\n");

    bzero(buffer, 1024);
    recv(client_sock, buffer, sizeof(buffer), 0);
    printf("[<-]SS: %s\n", buffer);
    // sleep(2);

    bzero(buffer, 1024);
    strcpy(buffer, "###");                     // Here we are sending the port number of Storage Server to the Client
    send(client_sock, buffer, strlen(buffer), 0);
    printf("[->]NM: %s\n", buffer);
    // sleep(2);

    if(strcmp(buffer, "###") == 0)
    {
      break;
    }

  }                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               
    close(client_sock);
    printf("[+]Storage server disconnected.\n\n");
}

void *client_connect(void *arg)
{
    //client connection
  char *ip = "127.0.0.1";
  int port = *(int*) arg; 
  port+=5000;    

  int server_sock, client_sock;
  struct sockaddr_in server_addr, client_addr;
  socklen_t addr_size;
  char buffer[1024];

  server_sock = socket(AF_INET, SOCK_STREAM, 0);
  printf("[+}TCP server socket created.\n");

  memset(&server_addr, '\0', sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_port = port;
  server_addr.sin_addr.s_addr = inet_addr(ip);

  bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));

  printf("[+]Bind to the port number: %d\n", port);

  listen(server_sock, 1);
  printf("Listening...\n");

  while(1){
    addr_size = sizeof(client_addr);
    client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_size);
    printf("[+]Client connected.\n");

    bzero(buffer, 1024);
    recv(client_sock, buffer, sizeof(buffer), 0);
    printf("[<-]Client: %s\n", buffer);
    // sleep(2);

    bzero(buffer, 1024);
    strcpy(buffer, "Hi client, I'm naming server");                     // Here we are sending the port number of Storage Server to the Client
    send(client_sock, buffer, strlen(buffer), 0);
    printf("[->]NM: %s\n", buffer);
    // sleep(2);

    close(client_sock);
    printf("[+]Client disconnected.\n\n");
  }
}
int main()
{

  pthread_t ss, client;
  int a = 0;
  int b = 1;
  int *p1 = &a;
  int *p2 = &b;
  pthread_create(&ss, NULL, storage_server, p1);
  pthread_create(&client, NULL, client_connect, p1);
  pthread_create(&ss, NULL, storage_server, p2);
  pthread_create(&client, NULL, client_connect, p2);
  pthread_join(client, NULL);
  pthread_join(ss, NULL);
  pthread_join(client, NULL);
  pthread_join(ss, NULL);
  return 0;
}
