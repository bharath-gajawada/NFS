#include "common.h"

typedef struct FileNode {
    FileMeta meta;
    Access access[MAX_USERS];
    int access_count;
    sem_t lock;
    int sentence_locks[1000];
    char undo_stack[10][BUFFER_SIZE];
    int undo_top;
    struct FileNode *next;
} FileNode;

typedef struct {
    int ss_id;
    char ip[16];
    int nm_port;
    int client_port;
    bool active;
    pthread_t thread;
} SSInfo;

typedef struct {
    char username[MAX_USERNAME];
    int sock;
    pthread_t thread;
} ClientConn;

FileNode *file_list = NULL;
SSInfo ss_array[MAX_SS];
int ss_count = 0;
ClientConn clients[MAX_CLIENTS];
int client_count = 0;

pthread_mutex_t file_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t ss_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t client_lock = PTHREAD_MUTEX_INITIALIZER;

void log_message(const char *msg) {
    time_t now = time(NULL);
    char *time_str = ctime(&now);
    time_str[strlen(time_str)-1] = '\0';
    printf("[%s] %s\n", time_str, msg);
}

FileNode* find_file(const char *filename) {
    FileNode *curr = file_list;
    while (curr) {
        if (strcmp(curr->meta.filename, filename) == 0) return curr;
        curr = curr->next;
    }
    return NULL;
}

int check_access(FileNode *node, const char *username, int perm) {
    if (strcmp(node->meta.owner, username) == 0) return 1;
    for (int i = 0; i < node->access_count; i++) {
        if (strcmp(node->access[i].username, username) == 0) {
            return (node->access[i].perms & perm) != 0;
        }
    }
    return 0;
}

void add_file(FileMeta *meta) {
    pthread_mutex_lock(&file_lock);
    FileNode *node = malloc(sizeof(FileNode));
    node->meta = *meta;
    node->access_count = 0;
    node->undo_top = -1;
    sem_init(&node->lock, 0, 1);
    memset(node->sentence_locks, 0, sizeof(node->sentence_locks));
    node->next = file_list;
    file_list = node;
    pthread_mutex_unlock(&file_lock);
}

void handle_view(int sock, Packet *pkt) {
    char response[BUFFER_SIZE] = "";
    FileNode *curr = file_list;
    
    pthread_mutex_lock(&file_lock);
    while (curr) {
        bool show = false;
        if (pkt->flags & 1) {
            show = true;
        } else {
            show = check_access(curr, pkt->username, READ_PERM);
        }
        
        if (show) {
            if (pkt->flags & 2) {
                char line[512];
                snprintf(line, sizeof(line), "%s owner=%s size=%zu words=%d chars=%d\n",
                    curr->meta.filename, curr->meta.owner, curr->meta.size, 
                    curr->meta.words, curr->meta.chars);
                strcat(response, line);
            } else {
                strcat(response, curr->meta.filename);
                strcat(response, "\n");
            }
        }
        curr = curr->next;
    }
    pthread_mutex_unlock(&file_lock);
    
    pkt->error = ERR_SUCCESS;
    strcpy(pkt->data, response);
    send(sock, pkt, sizeof(Packet), 0);
}

void handle_info(int sock, Packet *pkt) {
    FileNode *node = find_file(pkt->filename);
    if (!node) {
        pkt->error = ERR_FILE_NOT_FOUND;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    if (!check_access(node, pkt->username, READ_PERM)) {
        pkt->error = ERR_ACCESS_DENIED;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    char info[BUFFER_SIZE];
    snprintf(info, sizeof(info), 
        "File: %s\nOwner: %s\nSize: %zu bytes\nWords: %d\nCharacters: %d\nModified: %s",
        node->meta.filename, node->meta.owner, node->meta.size,
        node->meta.words, node->meta.chars, ctime(&node->meta.modified));
    
    pkt->error = ERR_SUCCESS;
    strcpy(pkt->data, info);
    send(sock, pkt, sizeof(Packet), 0);
}

void handle_create(int sock, Packet *pkt) {
    FileNode *existing = find_file(pkt->filename);
    if (existing) {
        pkt->error = ERR_FILE_EXISTS;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    int ss_id = ss_count > 0 ? 0 : -1;
    if (ss_id < 0 || !ss_array[ss_id].active) {
        pkt->error = ERR_SS_UNAVAILABLE;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    int ss_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in ss_addr;
    ss_addr.sin_family = AF_INET;
    ss_addr.sin_port = htons(ss_array[ss_id].nm_port);
    inet_pton(AF_INET, ss_array[ss_id].ip, &ss_addr.sin_addr);
    
    if (connect(ss_sock, (struct sockaddr*)&ss_addr, sizeof(ss_addr)) < 0) {
        pkt->error = ERR_SS_UNAVAILABLE;
        close(ss_sock);
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    send(ss_sock, pkt, sizeof(Packet), 0);
    recv(ss_sock, pkt, sizeof(Packet), 0);
    close(ss_sock);
    
    if (pkt->error == ERR_SUCCESS) {
        FileMeta meta;
        strcpy(meta.filename, pkt->filename);
        strcpy(meta.owner, pkt->username);
        meta.ss_id = ss_id;
        meta.modified = time(NULL);
        meta.size = 0;
        meta.words = 0;
        meta.chars = 0;
        add_file(&meta);
    }
    
    send(sock, pkt, sizeof(Packet), 0);
}

void handle_delete(int sock, Packet *pkt) {
    FileNode *node = find_file(pkt->filename);
    if (!node) {
        pkt->error = ERR_FILE_NOT_FOUND;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    if (strcmp(node->meta.owner, pkt->username) != 0) {
        pkt->error = ERR_ACCESS_DENIED;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    int ss_id = node->meta.ss_id;
    if (!ss_array[ss_id].active) {
        pkt->error = ERR_SS_UNAVAILABLE;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    int ss_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in ss_addr;
    ss_addr.sin_family = AF_INET;
    ss_addr.sin_port = htons(ss_array[ss_id].nm_port);
    inet_pton(AF_INET, ss_array[ss_id].ip, &ss_addr.sin_addr);
    
    if (connect(ss_sock, (struct sockaddr*)&ss_addr, sizeof(ss_addr)) < 0) {
        pkt->error = ERR_SS_UNAVAILABLE;
        close(ss_sock);
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    send(ss_sock, pkt, sizeof(Packet), 0);
    recv(ss_sock, pkt, sizeof(Packet), 0);
    close(ss_sock);
    
    if (pkt->error == ERR_SUCCESS) {
        pthread_mutex_lock(&file_lock);
        FileNode **curr = &file_list;
        while (*curr) {
            if (strcmp((*curr)->meta.filename, pkt->filename) == 0) {
                FileNode *temp = *curr;
                *curr = (*curr)->next;
                free(temp);
                break;
            }
            curr = &(*curr)->next;
        }
        pthread_mutex_unlock(&file_lock);
    }
    
    send(sock, pkt, sizeof(Packet), 0);
}

void handle_read(int sock, Packet *pkt) {
    FileNode *node = find_file(pkt->filename);
    if (!node) {
        pkt->error = ERR_FILE_NOT_FOUND;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    if (!check_access(node, pkt->username, READ_PERM)) {
        pkt->error = ERR_ACCESS_DENIED;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    int ss_id = node->meta.ss_id;
    if (!ss_array[ss_id].active) {
        pkt->error = ERR_SS_UNAVAILABLE;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    pkt->error = ERR_SUCCESS;
    pkt->ss_port = ss_array[ss_id].client_port;
    send(sock, pkt, sizeof(Packet), 0);
}

void handle_write(int sock, Packet *pkt) {
    FileNode *node = find_file(pkt->filename);
    if (!node) {
        pkt->error = ERR_FILE_NOT_FOUND;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    if (!check_access(node, pkt->username, WRITE_PERM)) {
        pkt->error = ERR_ACCESS_DENIED;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    int ss_id = node->meta.ss_id;
    if (!ss_array[ss_id].active) {
        pkt->error = ERR_SS_UNAVAILABLE;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    pkt->error = ERR_SUCCESS;
    pkt->ss_port = ss_array[ss_id].client_port;
    send(sock, pkt, sizeof(Packet), 0);
}

void handle_access(int sock, Packet *pkt) {
    FileNode *node = find_file(pkt->filename);
    if (!node) {
        pkt->error = ERR_FILE_NOT_FOUND;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    if (strcmp(node->meta.owner, pkt->username) != 0) {
        pkt->error = ERR_ACCESS_DENIED;
        send(sock, pkt, sizeof(Packet), 0);
        return;
    }
    
    if (strcmp(pkt->cmd, "ADDACCESS") == 0) {
        int found = -1;
        for (int i = 0; i < node->access_count; i++) {
            if (strcmp(node->access[i].username, pkt->data) == 0) {
                found = i;
                break;
            }
        }
        
        if (found >= 0) {
            node->access[found].perms = pkt->flags;
        } else if (node->access_count < MAX_USERS) {
            strcpy(node->access[node->access_count].username, pkt->data);
            node->access[node->access_count].perms = pkt->flags;
            node->access_count++;
        }
    } else if (strcmp(pkt->cmd, "REMACCESS") == 0) {
        for (int i = 0; i < node->access_count; i++) {
            if (strcmp(node->access[i].username, pkt->data) == 0) {
                for (int j = i; j < node->access_count-1; j++) {
                    node->access[j] = node->access[j+1];
                }
                node->access_count--;
                break;
            }
        }
    }
    
    pkt->error = ERR_SUCCESS;
    send(sock, pkt, sizeof(Packet), 0);
}

void handle_list(int sock, Packet *pkt) {
    char response[BUFFER_SIZE] = "Registered users:\n";
    pthread_mutex_lock(&client_lock);
    for (int i = 0; i < client_count; i++) {
        strcat(response, clients[i].username);
        strcat(response, "\n");
    }
    pthread_mutex_unlock(&client_lock);
    
    pkt->error = ERR_SUCCESS;
    strcpy(pkt->data, response);
    send(sock, pkt, sizeof(Packet), 0);
}

void* client_handler(void *arg) {
    int sock = *(int*)arg;
    free(arg);
    
    Packet pkt;
    recv(sock, &pkt, sizeof(Packet), 0);
    
    pthread_mutex_lock(&client_lock);
    if (client_count < MAX_CLIENTS) {
        clients[client_count].sock = sock;
        strcpy(clients[client_count].username, pkt.username);
        client_count++;
    }
    pthread_mutex_unlock(&client_lock);
    
    char logmsg[256];
    snprintf(logmsg, sizeof(logmsg), "Client %s connected", pkt.username);
    log_message(logmsg);
    
    pkt.error = ERR_SUCCESS;
    send(sock, &pkt, sizeof(Packet), 0);
    
    while (1) {
        memset(&pkt, 0, sizeof(Packet));
        int n = recv(sock, &pkt, sizeof(Packet), 0);
        if (n <= 0) break;
        
        snprintf(logmsg, sizeof(logmsg), "Request: %s %s from %s", 
            pkt.cmd, pkt.filename, pkt.username);
        log_message(logmsg);
        
        if (strcmp(pkt.cmd, "VIEW") == 0) handle_view(sock, &pkt);
        else if (strcmp(pkt.cmd, "INFO") == 0) handle_info(sock, &pkt);
        else if (strcmp(pkt.cmd, "CREATE") == 0) handle_create(sock, &pkt);
        else if (strcmp(pkt.cmd, "DELETE") == 0) handle_delete(sock, &pkt);
        else if (strcmp(pkt.cmd, "READ") == 0) handle_read(sock, &pkt);
        else if (strcmp(pkt.cmd, "WRITE") == 0) handle_write(sock, &pkt);
        else if (strcmp(pkt.cmd, "STREAM") == 0) handle_read(sock, &pkt);
        else if (strcmp(pkt.cmd, "ADDACCESS") == 0) handle_access(sock, &pkt);
        else if (strcmp(pkt.cmd, "REMACCESS") == 0) handle_access(sock, &pkt);
        else if (strcmp(pkt.cmd, "LIST") == 0) handle_list(sock, &pkt);
        else {
            pkt.error = ERR_INVALID_OP;
            send(sock, &pkt, sizeof(Packet), 0);
        }
    }
    
    pthread_mutex_lock(&client_lock);
    for (int i = 0; i < client_count; i++) {
        if (clients[i].sock == sock) {
            snprintf(logmsg, sizeof(logmsg), "Client %s disconnected", clients[i].username);
            log_message(logmsg);
            for (int j = i; j < client_count-1; j++) {
                clients[j] = clients[j+1];
            }
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&client_lock);
    
    close(sock);
    return NULL;
}

void* ss_handler(void *arg) {
    int ss_id = *(int*)arg;
    free(arg);
    
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(SS_BASE_PORT + ss_id);
    addr.sin_addr.s_addr = INADDR_ANY;
    
    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    bind(sock, (struct sockaddr*)&addr, sizeof(addr));
    listen(sock, 5);
    
    char logmsg[256];
    snprintf(logmsg, sizeof(logmsg), "Waiting for SS on port %d", SS_BASE_PORT + ss_id);
    log_message(logmsg);
    
    struct sockaddr_in ss_addr;
    socklen_t len = sizeof(ss_addr);
    int ss_sock = accept(sock, (struct sockaddr*)&ss_addr, &len);
    
    Packet pkt;
    recv(ss_sock, &pkt, sizeof(Packet), 0);
    
    pthread_mutex_lock(&ss_lock);
    ss_array[ss_id].active = true;
    inet_ntop(AF_INET, &ss_addr.sin_addr, ss_array[ss_id].ip, 16);
    ss_array[ss_id].nm_port = pkt.flags;
    ss_array[ss_id].client_port = pkt.sentence_num;
    pthread_mutex_unlock(&ss_lock);
    
    snprintf(logmsg, sizeof(logmsg), "SS %d connected from %s", ss_id, ss_array[ss_id].ip);
    log_message(logmsg);
    
    pkt.error = ERR_SUCCESS;
    send(ss_sock, &pkt, sizeof(Packet), 0);
    
    close(ss_sock);
    close(sock);
    return NULL;
}

int main() {
    log_message("Name Server starting");
    
    for (int i = 0; i < MAX_SS; i++) {
        ss_array[i].ss_id = i;
        ss_array[i].active = false;
    }
    
    for (int i = 0; i < 3; i++) {
        pthread_t t;
        int *id = malloc(sizeof(int));
        *id = i;
        pthread_create(&t, NULL, ss_handler, id);
        pthread_detach(t);
        ss_count++;
    }
    
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(NM_PORT);
    addr.sin_addr.s_addr = INADDR_ANY;
    
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    bind(server_sock, (struct sockaddr*)&addr, sizeof(addr));
    listen(server_sock, 10);
    
    log_message("Name Server ready on port 5555");
    
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int *client_sock = malloc(sizeof(int));
        *client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &len);
        
        pthread_t t;
        pthread_create(&t, NULL, client_handler, client_sock);
        pthread_detach(t);
    }
    
    close(server_sock);
    return 0;
}
