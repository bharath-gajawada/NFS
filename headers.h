#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>

#define Kilo_byte 1024

struct Connection_Details {
    int port;
    char IP_address[15];
    int Server_socket;
    int Client_socket;
    int Comm_socket;
};

typedef struct Connection_Details Connection_Details;

Connection_Details Establish_Connection_as_Server (Connection_Details Details);

Connection_Details Establish_Connection_as_Client (Connection_Details Details);

Connection_Details Accept_Connection (Connection_Details Details);

void Close_connection (Connection_Details Details);

void Send_Data(Connection_Details Details, char* Buffer);

void Recieve_Data(Connection_Details Details, char* Buffer);