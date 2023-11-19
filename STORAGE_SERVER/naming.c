#include "headers.h"

PtrSS_Array G_SS_array;
int Array_index = 0;

bool Array[10000];

Port_message messages[MAX_SS_CONNECTS];

sem_t SS_Lock;
sem_t port_array;
sem_t message_array_lock;

char* Select_what_to_send(int port)
{
  sem_wait(&message_array_lock);
  char* retstr = EXIT_CODE;
  for(int i=0;i<MAX_SS_CONNECTS;i++){
    if(messages[i].port_number == port){
      retstr = messages[i].Message;
      break;
    }
  }
  sem_post(&message_array_lock);
  return retstr;
}

void update_message(char* message, int port)
{
  for(int i=0;i<MAX_SS_CONNECTS;i++){
    if(messages[i].port_number == port){
      bzero(messages[i].Message, Kilo_byte);
      strcpy(messages[i].Message,message);
      break;
    }
  }
}

void initialize_message_array()
{
  for(int i=0; i<MAX_SS_CONNECTS; i++)
  {
    messages[i].port_number = 4000+i;
    strcpy(messages[i].Message,EXIT_CODE);
  }
}

void Add_Data(Storage_server_data Data)
{
  // printf("hhh\n");
    sem_wait(&SS_Lock);
    printf("jhchhc\n");
    G_SS_array[Array_index] = Data;
    Array_index++;
    sem_post(&SS_Lock);
}

void Print_Data()
{
  printf(" ---- Files array Right Now ----\n");
  for (int i = 0; i < Array_index; i++)
  {
    printf("Port = %d | Location = %s | Working = %d \n",G_SS_array[i].port_number, G_SS_array[i].Location, Array[G_SS_array[i].port_number]);
  }
  printf("==============================================================\n\n");
}

int Find_Location (char* string){
  int retval = 0;
  sem_wait(&SS_Lock);
  for(int i=0;i<Array_index;i++){
    if(strncmp(G_SS_array[i].Location,string,strlen(G_SS_array[i].Location)) == 0 && Array[i] == true){
      retval = G_SS_array[i].port_number;
      break;
    }
  }
  sem_post(&SS_Lock);
  return retval;
}
void Update_Ports_Availability(int port, bool Status)
{
  sem_wait(&SS_Lock);
  Array[port] = Status;
  sem_post(&SS_Lock);
}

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


    // Recieving Path from 
    bzero(buffer, 1024);
    recv(Details.Comm_socket, buffer, sizeof(buffer), 0);

    
    // Storing the Port and the Path in a Dummy Variable
    Storage_server_data dummy;
    dummy.port_number = Details.port;
    strcpy(dummy.Location, buffer);


    // Adding the Dummy in Memory
    Add_Data(dummy);
    Update_Ports_Availability(Details.port, true);
    Print_Data();

    //testing place
    update_message("Hello World", Details.port);
    
    while (1)
    {
      bzero(buffer, 1024);
      strcpy(buffer, Select_what_to_send(Details.port)); // Here we are sending the port number of Storage Server to the Client
      send(Details.Comm_socket, buffer, strlen(buffer), 0);
      update_message(TESTING, Details.port);

      printf("[->]: %s\n", buffer);

      if (strcmp(buffer, EXIT_CODE) == 0)
      {
        close(Details.Comm_socket);
        break;
      }

      fd_set read_fds;
      struct timeval timeout;
      FD_ZERO(&read_fds);
      FD_SET(Details.Client_socket, &read_fds);

      timeout.tv_sec = 5;
      timeout.tv_usec = 0;

      if(select(Details.Client_socket + 1, &read_fds, NULL, NULL, &timeout)<0)
      {
        close(Details.Client_socket);
        break;
      }

      recv(Details.Comm_socket, buffer, sizeof(buffer), 0);
    }

    update_message(EXIT_CODE, Details.port);
    Update_Ports_Availability(Details.port, false);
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

    int port = Find_Location(buffer);

    send(Details.Comm_socket, &port, sizeof(int) , 0);

    close(Details.Comm_socket);
    // printf("[+]Client disconnected.\n\n");
  }
}

int main()
{
  initialize_message_array();

  G_SS_array = (PtrSS_Array) malloc (sizeof(Storage_server_data) * MAX_SS_CONNECTS);

  sem_init(&SS_Lock,0,1);
  sem_init(&port_array,0,1);
  sem_init(&message_array_lock, 0, 1);
  pthread_t ss, client;
  int a = 0;
  int b = 1;
  int *p1 = &a;
  int *p2 = &b;
  pthread_create(&ss, NULL, storage_server, p1);
  pthread_create(&client, NULL, client_connect, p1);
  pthread_join(ss, NULL);
  pthread_join(client, NULL);
  return 0;
}
