#include "common.h"

int ss_id = 0;
char storage_dir[MAX_PATH] = "./storage";

void log_ss(const char *msg) {
    time_t now = time(NULL);
    char *time_str = ctime(&now);
    time_str[strlen(time_str)-1] = '\0';
    printf("[SS%d %s] %s\n", ss_id, time_str, msg);
}

void count_words_chars(const char *content, int *words, int *chars) {
    *words = 0;
    *chars = strlen(content);
    bool in_word = false;
    for (int i = 0; content[i]; i++) {
        if (content[i] == ' ' || content[i] == '\n' || content[i] == '\t') {
            in_word = false;
        } else if (!in_word) {
            in_word = true;
            (*words)++;
        }
    }
}

void handle_create(Packet *pkt) {
    char filepath[MAX_PATH];
    snprintf(filepath, sizeof(filepath), "%s/%s", storage_dir, pkt->filename);
    
    int fd = open(filepath, O_CREAT | O_EXCL | O_WRONLY, 0644);
    if (fd < 0) {
        pkt->error = (errno == EEXIST) ? ERR_FILE_EXISTS : ERR_INVALID_OP;
        return;
    }
    close(fd);
    
    pkt->error = ERR_SUCCESS;
    log_ss("File created");
}

void handle_delete(Packet *pkt) {
    char filepath[MAX_PATH];
    snprintf(filepath, sizeof(filepath), "%s/%s", storage_dir, pkt->filename);
    
    if (unlink(filepath) < 0) {
        pkt->error = (errno == ENOENT) ? ERR_FILE_NOT_FOUND : ERR_INVALID_OP;
        return;
    }
    
    pkt->error = ERR_SUCCESS;
    log_ss("File deleted");
}

void handle_read(int sock, Packet *pkt) {
    char filepath[MAX_PATH];
    snprintf(filepath, sizeof(filepath), "%s/%s", storage_dir, pkt->filename);
    
    int fd = open(filepath, O_RDONLY);
    if (fd < 0) {
        pkt->error = ERR_FILE_NOT_FOUND;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    char buffer[BUFFER_SIZE];
    int n = read(fd, buffer, sizeof(buffer)-1);
    close(fd);
    
    if (n < 0) {
        pkt->error = ERR_INVALID_OP;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    buffer[n] = '\0';
    pkt->error = ERR_SUCCESS;
    strcpy(pkt->data, buffer);
    send(sock, pkt, sizeof(Packet), 0);
}

void handle_write(int sock, Packet *pkt) {
    char filepath[MAX_PATH];
    snprintf(filepath, sizeof(filepath), "%s/%s", storage_dir, pkt->filename);
    
    Packet resp;
    memset(&resp, 0, sizeof(Packet));
    resp.error = ERR_SUCCESS;
    send(sock, &resp, sizeof(Packet), 0);
    
    while (1) {
        memset(pkt, 0, sizeof(Packet));
        recv(sock, pkt, sizeof(Packet), 0);
        
        if (strcmp(pkt->cmd, "ETIRW") == 0) break;
        
        int fd = open(filepath, O_RDONLY);
        char content[BUFFER_SIZE] = "";
        if (fd >= 0) {
            read(fd, content, sizeof(content)-1);
            close(fd);
        }
        
        int sent = 0, word = 0;
        char *token = strtok(content, " \n\t");
        char new_content[BUFFER_SIZE] = "";
        
        while (token) {
            if (word == pkt->word_index) {
                strcat(new_content, pkt->data);
            } else {
                strcat(new_content, token);
            }
            strcat(new_content, " ");
            word++;
            token = strtok(NULL, " \n\t");
        }
        
        fd = open(filepath, O_WRONLY | O_TRUNC);
        if (fd >= 0) {
            write(fd, new_content, strlen(new_content));
            close(fd);
            resp.error = ERR_SUCCESS;
        } else {
            resp.error = ERR_INVALID_OP;
        }
        
        send(sock, &resp, sizeof(Packet), 0);
    }
    
    resp.error = ERR_SUCCESS;
    send(sock, &resp, sizeof(Packet), 0);
}

void handle_stream(int sock, Packet *pkt) {
    char filepath[MAX_PATH];
    snprintf(filepath, sizeof(filepath), "%s/%s", storage_dir, pkt->filename);
    
    int fd = open(filepath, O_RDONLY);
    if (fd < 0) {
        pkt->error = ERR_FILE_NOT_FOUND;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    char buffer[BUFFER_SIZE];
    int n = read(fd, buffer, sizeof(buffer)-1);
    close(fd);
    
    if (n < 0) {
        pkt->error = ERR_INVALID_OP;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    buffer[n] = '\0';
    
    char *word = strtok(buffer, " \n\t");
    while (word) {
        memset(pkt, 0, sizeof(Packet));
        strcpy(pkt->data, word);
        pkt->error = ERR_SUCCESS;
        send(sock, pkt, sizeof(Packet), 0);
        usleep(100000);
        word = strtok(NULL, " \n\t");
    }
    
    memset(pkt, 0, sizeof(Packet));
    strcpy(pkt->cmd, "END");
    send(sock, pkt, sizeof(Packet), 0);
}

void* client_handler(void *arg) {
    int sock = *(int*)arg;
    free(arg);
    
    Packet pkt;
    
    while (1) {
        memset(&pkt, 0, sizeof(Packet));
        int n = recv(sock, &pkt, sizeof(Packet), 0);
        if (n <= 0) break;
        
        char logmsg[256];
        snprintf(logmsg, sizeof(logmsg), "Request: %s %s", pkt.cmd, pkt.filename);
        log_ss(logmsg);
        
        if (strcmp(pkt.cmd, "READ") == 0) {
            handle_read(sock, &pkt);
        } else if (strcmp(pkt.cmd, "WRITE") == 0) {
            handle_write(sock, &pkt);
        } else if (strcmp(pkt.cmd, "STREAM") == 0) {
            handle_stream(sock, &pkt);
        }
    }
    
    close(sock);
    return NULL;
}

void* nm_handler(void *arg) {
    int sock = *(int*)arg;
    free(arg);
    
    Packet pkt;
    
    while (1) {
        memset(&pkt, 0, sizeof(Packet));
        int n = recv(sock, &pkt, sizeof(Packet), 0);
        if (n <= 0) break;
        
        if (strcmp(pkt.cmd, "CREATE") == 0) {
            handle_create(&pkt);
        } else if (strcmp(pkt.cmd, "DELETE") == 0) {
            handle_delete(&pkt);
        }
        
        send(sock, &pkt, sizeof(Packet), 0);
    }
    
    close(sock);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Usage: %s <ss_id> <nm_port> <client_port>\n", argv[0]);
        return 1;
    }
    
    ss_id = atoi(argv[1]);
    int nm_port = atoi(argv[2]);
    int client_port = atoi(argv[3]);
    
    snprintf(storage_dir, sizeof(storage_dir), "./storage%d", ss_id);
    mkdir(storage_dir, 0755);
    
    log_ss("Storage Server starting");
    
    int nm_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in nm_addr;
    nm_addr.sin_family = AF_INET;
    nm_addr.sin_port = htons(SS_BASE_PORT + ss_id);
    inet_pton(AF_INET, "127.0.0.1", &nm_addr.sin_addr);
    
    sleep(1);
    if (connect(nm_sock, (struct sockaddr*)&nm_addr, sizeof(nm_addr)) < 0) {
        log_ss("Failed to connect to Name Server");
        return 1;
    }
    
    Packet reg_pkt;
    memset(&reg_pkt, 0, sizeof(Packet));
    strcpy(reg_pkt.cmd, "REGISTER");
    reg_pkt.flags = nm_port;
    reg_pkt.sentence_num = client_port;
    send(nm_sock, &reg_pkt, sizeof(Packet), 0);
    recv(nm_sock, &reg_pkt, sizeof(Packet), 0);
    
    if (reg_pkt.error != ERR_SUCCESS) {
        log_ss("Registration failed");
        close(nm_sock);
        return 1;
    }
    
    log_ss("Registered with Name Server");
    
    int nm_server = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(nm_port);
    addr.sin_addr.s_addr = INADDR_ANY;
    
    int opt = 1;
    setsockopt(nm_server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    bind(nm_server, (struct sockaddr*)&addr, sizeof(addr));
    listen(nm_server, 5);
    
    int client_server = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_port = htons(client_port);
    setsockopt(client_server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    bind(client_server, (struct sockaddr*)&addr, sizeof(addr));
    listen(client_server, 5);
    
    log_ss("Ready for connections");
    
    pthread_t t;
    while (1) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(nm_server, &readfds);
        FD_SET(client_server, &readfds);
        int maxfd = (nm_server > client_server) ? nm_server : client_server;
        
        select(maxfd + 1, &readfds, NULL, NULL, NULL);
        
        if (FD_ISSET(nm_server, &readfds)) {
            int *sock = malloc(sizeof(int));
            *sock = accept(nm_server, NULL, NULL);
            pthread_create(&t, NULL, nm_handler, sock);
            pthread_detach(t);
        }
        
        if (FD_ISSET(client_server, &readfds)) {
            int *sock = malloc(sizeof(int));
            *sock = accept(client_server, NULL, NULL);
            pthread_create(&t, NULL, client_handler, sock);
            pthread_detach(t);
        }
    }
    
    close(nm_sock);
    close(nm_server);
    close(client_server);
    return 0;
}
