#include "headers.h"

int main()
{
    Connection_Details details;
    details.port = 5000;
    strcpy(details.IP_address, "127.0.0.1");
    details = Establish_Connection_as_Client(details);
    printf("--- Established Connection with naming server---\n");
    char buffer[Kilo_byte];
    bzero(buffer, 1024);
    strcpy(buffer, "HELLO Naming Server, this is client.");

    send(details.Comm_socket, buffer, strlen(buffer), 0);
    bzero(buffer, 1024);
    printf("sent\n");
    recv(details.Comm_socket, buffer, sizeof(buffer), 0);
    printf("[ %d ( <- ) ::: %s \n]", details.port, buffer);
    close(details.Comm_socket);
    printf("Disconnected from the naming server.\n");
    
    Connection_Details details2;
    // details2.port = atoi(buffer);
    details2.port = 3000;

    strcpy(details2.IP_address, "127.0.0.1");
    details2 = Establish_Connection_as_Client(details2);
    printf("--- Established Connection with storage server---\n");
    bzero(buffer, 1024);
    strcpy(buffer, "HELLO Storage Server, this is client.");

    send(details2.Comm_socket, buffer, strlen(buffer), 0);
    bzero(buffer, 1024);
    recv(details2.Comm_socket, buffer, sizeof(buffer), 0);
    printf("[ %d ( <- ) ::: %s \n]", details2.port, buffer);
    close(details2.Comm_socket);
    printf("Disconnected from the storage server.\n");
    return 0;
}
