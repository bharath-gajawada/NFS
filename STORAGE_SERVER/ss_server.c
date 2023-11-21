#include "headers.h"
serverfiles file_array[MAX_FILES_IN_SS];
storage_files Ptr_Files = file_array;

char* Reading (char* path)
{
    // printf("@@@@   %s    @@@@\n", path);
    char read_text[10000];

    int file_descriptor = open(path, O_RDONLY, 0777);

    read(file_descriptor,read_text, sizeof(read_text) );

    return read_text;
}

void writing (char* path, char* text)
{
    // printf("@@@   %s   |||    %s    @@@", path, text);
    int file_descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    
    write(file_descriptor, text, strlen(text));

    close(file_descriptor);
}

void creation(char* token){
    printf("-- Creation -- : %s\n",token);

}

void deletion (char* token)
{
    printf("\n\nDELETION DONE : %s\n\n", token);
}

void *client_connect(void *arg)
{
    Connection_Details details;
    char Data[Kilo_byte * 2];
    details.port = 3000;
    strcpy(details.IP_address, "127.0.0.1");

    details = Establish_Connection_as_Server(details);
    printf("--- Established Connection ---\n");

    while (1)
    {
        char response[1000];
        details = Accept_Connection(details);
        printf("--- New Client Arrived ---\n");
        bzero(Data, Kilo_byte * 2);
        recv(details.Comm_socket, Data, sizeof(Data), 0);
        printf("[ %d ( <- ) ::: %s \n]", details.port, Data);

        char* token1 = strtok(Data, "#");
        if(strncmp(token1, "READ", 4) == 0)
        {
            // Reading should be done Here by tokenizing
            token1 = strtok(NULL, "#");
            char *path = (char*) malloc (sizeof(char)*1000);
            strcpy(path, token1);
            strcpy(response, Reading(path));
        }
        else if(strncmp(token1, "WRITE", 5) == 0)
        {
            // Writing Should be done Here By tokenizing
            token1 = strtok(NULL, "#");
            char *path = (char*) malloc (sizeof(char)*1000);
            strcpy(path, token1);
            char *writable = (char*) malloc (sizeof(char) * Kilo_byte * 10);
            token1 = strtok(NULL, "#");
            strcpy(writable, token1);
            writing(path, writable);
            strcpy(response, "Writing Done Successfully");
        }

        send(details.Comm_socket, response, strlen(response), 0);

        close(details.Client_socket);
    }
}
void *naming_server(void *arg)
{
    Connection_Details details;
    details.port = 4000;
    strcpy(details.IP_address, "127.0.0.1");

    details = Establish_Connection_as_Client(details);
    printf("--- Connected to the Naming Server ---\n");

    char buffer[1024];
    // int rand = 5;
    // int* ptr = &rand;
    // send(details.Comm_socket, ptr, sizeof(int), 0);
    // bzero(buffer,sizeof(buffer));
    // recv(details.Comm_socket, buffer, sizeof(buffer), 0);
    int a; // = send(details.Comm_socket, file_array, sizeof(file_array)*MAX_FILES_IN_SS, 0);

    while (1)
    {
        bzero(buffer, 1024);
        a = recv(details.Comm_socket, buffer, sizeof(buffer), 0);

        char* token = strtok(buffer, " ");
        if(strncmp(token, "CREATE", 6) == 0)
        {
            token = strtok(NULL, " ");
            printf("String = %s\n", token);
            creation(token);
        }
        else if(strncmp(token, "DELETE", 6) == 0)
        {
            token = strtok(NULL, " ");
            printf("String = %s\n", token);
            deletion(token);
        }

        printf("[ %d ( <<< ) ::::: %s \n]", details.port, buffer);

        if (strcmp(buffer, EXIT_CODE) == 0) // exit
        {
            break;
        }
        sleep(1);

        strcpy(buffer,TESTING);
        send(details.Comm_socket, buffer, strlen(buffer), 0);
        // break;
    }

    close(details.Comm_socket);
    printf("--- Disconnected from the server ---\n");
}


int main()
{
    strcpy(file_array[0].path,"/a/a.txt");
    file_array[0].permissions = READ_WRITE;
    file_array[0].size = 10;
    strcpy(file_array[0].path,"/b/b.txt");
    file_array[0].permissions = READ_PERMIT;
    file_array[0].size = 7;
    strcpy(file_array[0].path,"/c/c.txt");
    file_array[0].permissions = WRITE_PERMIT;
    file_array[0].size = 21;


    pthread_t ns, client;
    pthread_create(&ns, NULL, naming_server, NULL);
    pthread_create(&client, NULL, client_connect, NULL);

    pthread_join(client, NULL);
    pthread_join(ns, NULL);
    return 0;
}
