#include "common.h"

char username[MAX_USERNAME];
int nm_sock = -1;

void print_error(int error) {
    switch (error) {
        case ERR_SUCCESS: break;
        case ERR_FILE_NOT_FOUND: printf("Error: File not found\n"); break;
        case ERR_ACCESS_DENIED: printf("Error: Access denied\n"); break;
        case ERR_FILE_EXISTS: printf("Error: File already exists\n"); break;
        case ERR_SS_UNAVAILABLE: printf("Error: Storage server unavailable\n"); break;
        case ERR_INVALID_OP: printf("Error: Invalid operation\n"); break;
        case ERR_FILE_LOCKED: printf("Error: File is locked\n"); break;
        default: printf("Error: Unknown error\n");
    }
}

int connect_nm() {
    nm_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(NM_PORT);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    
    if (connect(nm_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        printf("Error: Cannot connect to Name Server\n");
        return -1;
    }
    
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.username, username);
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error != ERR_SUCCESS) {
        printf("Error: Registration failed\n");
        close(nm_sock);
        return -1;
    }
    
    return 0;
}

void cmd_view(char *args) {
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "VIEW");
    strcpy(pkt.username, username);
    
    if (strstr(args, "-a")) pkt.flags |= 1;
    if (strstr(args, "-l")) pkt.flags |= 2;
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error == ERR_SUCCESS) {
        printf("%s", pkt.data);
    } else {
        print_error(pkt.error);
    }
}

void cmd_read(char *filename) {
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "READ");
    strcpy(pkt.filename, filename);
    strcpy(pkt.username, username);
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error != ERR_SUCCESS) {
        print_error(pkt.error);
        return;
    }
    
    int ss_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(pkt.ss_port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    
    if (connect(ss_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        printf("Error: Cannot connect to Storage Server\n");
        close(ss_sock);
        return;
    }
    
    strcpy(pkt.cmd, "READ");
    send(ss_sock, &pkt, sizeof(Packet), 0);
    recv(ss_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error == ERR_SUCCESS) {
        printf("%s\n", pkt.data);
    } else {
        print_error(pkt.error);
    }
    
    close(ss_sock);
}

void cmd_create(char *filename) {
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "CREATE");
    strcpy(pkt.filename, filename);
    strcpy(pkt.username, username);
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error == ERR_SUCCESS) {
        printf("File created successfully\n");
    } else {
        print_error(pkt.error);
    }
}

void cmd_write(char *filename) {
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "WRITE");
    strcpy(pkt.filename, filename);
    strcpy(pkt.username, username);
    
    printf("Enter sentence number: ");
    scanf("%d", &pkt.sentence_num);
    getchar();
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error != ERR_SUCCESS) {
        print_error(pkt.error);
        return;
    }
    
    int ss_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(pkt.ss_port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    
    if (connect(ss_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        printf("Error: Cannot connect to Storage Server\n");
        close(ss_sock);
        return;
    }
    
    strcpy(pkt.cmd, "WRITE");
    send(ss_sock, &pkt, sizeof(Packet), 0);
    recv(ss_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error != ERR_SUCCESS) {
        print_error(pkt.error);
        close(ss_sock);
        return;
    }
    
    printf("Enter word updates (word_index content), type 'ETIRW' to finish:\n");
    while (1) {
        char line[256];
        fgets(line, sizeof(line), stdin);
        line[strcspn(line, "\n")] = 0;
        
        if (strcmp(line, "ETIRW") == 0) {
            memset(&pkt, 0, sizeof(Packet));
            strcpy(pkt.cmd, "ETIRW");
            send(ss_sock, &pkt, sizeof(Packet), 0);
            recv(ss_sock, &pkt, sizeof(Packet), 0);
            break;
        }
        
        int idx;
        char content[BUFFER_SIZE];
        sscanf(line, "%d %[^\n]", &idx, content);
        
        memset(&pkt, 0, sizeof(Packet));
        pkt.word_index = idx;
        strcpy(pkt.data, content);
        send(ss_sock, &pkt, sizeof(Packet), 0);
        recv(ss_sock, &pkt, sizeof(Packet), 0);
        
        if (pkt.error != ERR_SUCCESS) {
            print_error(pkt.error);
        }
    }
    
    printf("Write completed\n");
    close(ss_sock);
}

void cmd_delete(char *filename) {
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "DELETE");
    strcpy(pkt.filename, filename);
    strcpy(pkt.username, username);
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error == ERR_SUCCESS) {
        printf("File deleted successfully\n");
    } else {
        print_error(pkt.error);
    }
}

void cmd_info(char *filename) {
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "INFO");
    strcpy(pkt.filename, filename);
    strcpy(pkt.username, username);
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error == ERR_SUCCESS) {
        printf("%s\n", pkt.data);
    } else {
        print_error(pkt.error);
    }
}

void cmd_stream(char *filename) {
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "STREAM");
    strcpy(pkt.filename, filename);
    strcpy(pkt.username, username);
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error != ERR_SUCCESS) {
        print_error(pkt.error);
        return;
    }
    
    int ss_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(pkt.ss_port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    
    if (connect(ss_sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        printf("Error: Cannot connect to Storage Server\n");
        close(ss_sock);
        return;
    }
    
    strcpy(pkt.cmd, "STREAM");
    send(ss_sock, &pkt, sizeof(Packet), 0);
    
    while (1) {
        recv(ss_sock, &pkt, sizeof(Packet), 0);
        if (strcmp(pkt.cmd, "END") == 0) break;
        printf("%s ", pkt.data);
        fflush(stdout);
    }
    printf("\n");
    
    close(ss_sock);
}

void cmd_list() {
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "LIST");
    strcpy(pkt.username, username);
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error == ERR_SUCCESS) {
        printf("%s", pkt.data);
    } else {
        print_error(pkt.error);
    }
}

void cmd_addaccess(char *args) {
    char filename[MAX_FILENAME], target_user[MAX_USERNAME];
    int perms = 0;
    
    if (sscanf(args, "-R %s %s", filename, target_user) == 2) {
        perms = READ_PERM;
    } else if (sscanf(args, "-W %s %s", filename, target_user) == 2) {
        perms = READ_PERM | WRITE_PERM;
    } else {
        printf("Usage: ADDACCESS -R/-W <filename> <username>\n");
        return;
    }
    
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "ADDACCESS");
    strcpy(pkt.filename, filename);
    strcpy(pkt.username, username);
    strcpy(pkt.data, target_user);
    pkt.flags = perms;
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error == ERR_SUCCESS) {
        printf("Access granted\n");
    } else {
        print_error(pkt.error);
    }
}

void cmd_remaccess(char *args) {
    char filename[MAX_FILENAME], target_user[MAX_USERNAME];
    
    if (sscanf(args, "%s %s", filename, target_user) != 2) {
        printf("Usage: REMACCESS <filename> <username>\n");
        return;
    }
    
    Packet pkt;
    memset(&pkt, 0, sizeof(Packet));
    strcpy(pkt.cmd, "REMACCESS");
    strcpy(pkt.filename, filename);
    strcpy(pkt.username, username);
    strcpy(pkt.data, target_user);
    
    send(nm_sock, &pkt, sizeof(Packet), 0);
    recv(nm_sock, &pkt, sizeof(Packet), 0);
    
    if (pkt.error == ERR_SUCCESS) {
        printf("Access removed\n");
    } else {
        print_error(pkt.error);
    }
}

int main() {
    printf("Enter username: ");
    fgets(username, sizeof(username), stdin);
    username[strcspn(username, "\n")] = 0;
    
    if (connect_nm() < 0) {
        return 1;
    }
    
    printf("Connected to NFS. Type 'help' for commands.\n");
    
    char input[512];
    while (1) {
        printf("%s> ", username);
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\n")] = 0;
        
        if (strlen(input) == 0) continue;
        
        char cmd[MAX_COMMAND];
        char args[512];
        sscanf(input, "%s %[^\n]", cmd, args);
        
        if (strcmp(cmd, "VIEW") == 0) cmd_view(args);
        else if (strcmp(cmd, "READ") == 0) cmd_read(args);
        else if (strcmp(cmd, "CREATE") == 0) cmd_create(args);
        else if (strcmp(cmd, "WRITE") == 0) cmd_write(args);
        else if (strcmp(cmd, "DELETE") == 0) cmd_delete(args);
        else if (strcmp(cmd, "INFO") == 0) cmd_info(args);
        else if (strcmp(cmd, "STREAM") == 0) cmd_stream(args);
        else if (strcmp(cmd, "LIST") == 0) cmd_list();
        else if (strcmp(cmd, "ADDACCESS") == 0) cmd_addaccess(args);
        else if (strcmp(cmd, "REMACCESS") == 0) cmd_remaccess(args);
        else if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "quit") == 0) break;
        else if (strcmp(cmd, "help") == 0) {
            printf("Commands:\n");
            printf("  VIEW [-a] [-l]        List files\n");
            printf("  READ <file>           Read file\n");
            printf("  CREATE <file>         Create file\n");
            printf("  WRITE <file>          Write to file\n");
            printf("  DELETE <file>         Delete file\n");
            printf("  INFO <file>           File information\n");
            printf("  STREAM <file>         Stream file\n");
            printf("  LIST                  List users\n");
            printf("  ADDACCESS -R/-W <file> <user>  Grant access\n");
            printf("  REMACCESS <file> <user>        Remove access\n");
            printf("  exit/quit             Exit client\n");
        } else {
            printf("Unknown command. Type 'help' for commands.\n");
        }
    }
    
    close(nm_sock);
    return 0;
}
