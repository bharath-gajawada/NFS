#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#define MAX_PATH 100
#define MAX_FILES 100

// Storage Server

struct Files {
    char access_type;       // Donot do anything for now. Susheel will handle this for concurrency.
    char path_name[MAX_PATH];
    int Accessablility;     // Read=100  Write=010  Execute=001
};

typedef struct Files Files;
typedef struct Files* PtrFiles;

struct FileArray {
    PtrFiles file_array;
    int size;
};

typedef struct FileArray F_array;
typedef struct FileArray* Ptr_F_array;

int main()
{
    char* ip = "127.0.0.1";
    int port = 2000;

    int sock_s, sock_c, sock_ns;
    struct sockaddr_in addr_s, addr_ns, addr_c;
    socklen_t addr_size;

    int Message;

    Ptr_F_array file_array_main = (Ptr_F_array) malloc (sizeof(F_array));
    file_array_main->file_array = (PtrFiles) malloc (sizeof(Files) * MAX_FILES);
    file_array_main->size = MAX_FILES;

    if(Fill_with_files(file_array_main) < 0)
    {
        printf("[+] Files are successfully scanned by the Storage Servers [+]\n");
    }

    // When Ever Storage Server connects with the Name_server it will be sending its files to the Naming server;
}