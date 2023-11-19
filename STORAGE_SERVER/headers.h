#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <sys/time.h>

#define Kilo_byte 1024
#define EXIT_CODE "###"
#define MAX_SS_CONNECTS 10
#define TESTING "KV"

struct Connection_Details {
    int port;
    char IP_address[15];
    int Server_socket;
    int Client_socket;
    int Comm_socket;
};

typedef struct Connection_Details Connection_Details;

struct Storage_server_data {
    int port_number;
    char Location[Kilo_byte];
    // bool Working;
};

struct Port_message {
    int port_number;
    char Message[Kilo_byte];
};

typedef struct Port_message Port_message;
typedef Port_message* Ptr_message;
typedef struct Storage_server_data Storage_server_data;
typedef struct Storage_server_data* PtrSS_Array;

Connection_Details Establish_Connection_as_Server (Connection_Details Details);

Connection_Details Establish_Connection_as_Client (Connection_Details Details);

Connection_Details Accept_Connection (Connection_Details Details);

void Close_connection (Connection_Details Details);

void Add_Data(Storage_server_data Data);

int Find_Location (char* string);

void Update_Ports_Availability(int port, bool Status);
void Print_Data();