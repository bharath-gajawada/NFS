#include "headers.h"

// Storage Server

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

    sock_ns = socket(AF_INET, SOCK_STREAM, 0); // Socket Created
    sock_c = socket(AF_INET, SOCK_STREAM, 0);
    sock_s = socket(AF_INET, SOCK_STREAM, 0);
}