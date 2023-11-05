#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define MAX_PATH 100
#define MAX_FILES 100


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