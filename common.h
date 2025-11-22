#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <pthread.h>
#include <dirent.h>
#include <semaphore.h>
#include <stdbool.h>
#include <time.h>
#include <errno.h>

#define BUFFER_SIZE 8192
#define MAX_PATH 512
#define MAX_FILENAME 256
#define MAX_USERNAME 64
#define MAX_COMMAND 32
#define MAX_CLIENTS 100
#define MAX_SS 20
#define MAX_FILES 1000
#define MAX_USERS 100

#define NM_PORT 5555
#define SS_BASE_PORT 6000

#define READ_PERM 1
#define WRITE_PERM 2

#define ERR_SUCCESS 0
#define ERR_FILE_NOT_FOUND 1
#define ERR_ACCESS_DENIED 2
#define ERR_FILE_EXISTS 3
#define ERR_SS_UNAVAILABLE 4
#define ERR_INVALID_OP 5
#define ERR_FILE_LOCKED 6

typedef struct {
    char cmd[MAX_COMMAND];
    char filename[MAX_FILENAME];
    char username[MAX_USERNAME];
    char data[BUFFER_SIZE];
    int flags;
    int sentence_num;
    int word_index;
    int error;
    int ss_port;
} Packet;

typedef struct {
    char filename[MAX_FILENAME];
    char owner[MAX_USERNAME];
    int ss_id;
    time_t modified;
    size_t size;
    int words;
    int chars;
} FileMeta;

typedef struct {
    char username[MAX_USERNAME];
    int perms;
} Access;

#endif
