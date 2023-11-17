#include "headers.h"

void *storage_server(void *arg)
{

  // storage server
  Connection_Details Details;
  strcpy(Details.IP_address, "127.0.0.1");
  Details.port = *(int *)arg + 4000;
  // Details.port = 4000;

  Details = Establish_Connection_as_Server(Details);
  printf("connection Done\n");

  char buffer[1024];
  while (1)
  {
    printf("Searching ...\n");
    Details = Accept_Connection(Details);
    printf("Someone Found\n");
    while (1)
    {
      //
      bzero(buffer, 1024);
      int a = recv(Details.Comm_socket, buffer, sizeof(buffer), 0);
      printf("[<-]: %s\n", buffer);

      bzero(buffer, 1024);
      strcpy(buffer, EXIT_CODE); // Here we are sending the port number of Storage Server to the Client
      a = send(Details.Comm_socket, buffer, strlen(buffer), 0);
      printf("[->]: %s\n", buffer);

      if (strcmp(buffer, EXIT_CODE) == 0)
      {
        close(Details.Comm_socket);
        break;
      }

      sleep(1);
    }
  printf("[+]Storage server disconnected.\n\n");
  }
}

void *client_connect(void *arg)
{
  // client connection
  Connection_Details Details;
  strcpy(Details.IP_address, "127.0.0.1");
  Details.port = 5000;

  Details = Establish_Connection_as_Server(Details);

  char buffer[Kilo_byte];
  while (1)
  {
    Details = Accept_Connection(Details);

    bzero(buffer, 1024);
    recv(Details.Comm_socket, buffer, sizeof(buffer), 0);
    printf("[<-]: %s\n", buffer);

    bzero(buffer, 1024);
    strcpy(buffer, "Hi client, I'm naming server"); // Here we are sending the port number of Storage Server to the Client
    send(Details.Comm_socket, buffer, strlen(buffer), 0);
    printf("[->]: %s\n", buffer);

    close(Details.Comm_socket);
    // printf("[+]Client disconnected.\n\n");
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
  // pthread_create(&ss, NULL, storage_server, p2);
  // pthread_create(&client, NULL, client_connect, p2);
  pthread_join(ss, NULL);
  pthread_join(client, NULL);
  // pthread_join(client, NULL);
  // pthread_join(ss, NULL);
  // storage_server(NULL);
  return 0;
}
