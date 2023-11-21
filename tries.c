#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define ALPHABET_SIZE 26

// A better hash function for a string with linear probing
int hash(const char* str, int size) {
    int hashValue = 0;
    while (*str) {
        hashValue = (hashValue * 31) + *str++;
    }
    return hashValue % size;
}

// Trie node structure
struct TrieNode {
    char name[50]; // Assuming a maximum name length of 50 characters
    int number;     // Additional integer field
    struct TrieNode* children[ALPHABET_SIZE];
    bool isEndOfWord;
};

// Function to create a new trie node
struct TrieNode* createNode(const char* name, int number) {
    struct TrieNode* newNode = (struct TrieNode*)malloc(sizeof(struct TrieNode));
    if (newNode) {
        strncpy(newNode->name, name, sizeof(newNode->name) - 1);
        newNode->name[sizeof(newNode->name) - 1] = '\0';
        newNode->number = number;
        newNode->isEndOfWord = false;
        for (int i = 0; i < ALPHABET_SIZE; i++) {
            newNode->children[i] = NULL;
        }
    }
    return newNode;
}

// Function to insert a file or directory path into the trie using linear probing
void insert(struct TrieNode* root, const char* path, int number) {
    struct TrieNode* current = root;
    char* dummy = (char*)malloc(sizeof(char)*strlen(path));
    strcpy(dummy,path);
    char* token = strtok(dummy, "/");
    while (token != NULL) {
        int index = hash(token, ALPHABET_SIZE);
        // Linear probing to find the next available index
        while (current->children[index] != NULL) {
            // if (strncmp(current->children[index]->name, token, strlen(current->children[index]->name)) == 0) {
            //     break;
            // }
            index = (index + 1) % ALPHABET_SIZE;
        }
        current->children[index] = createNode(token, number);
        current = current->children[index];
        token = strtok(NULL, "/");
    }
    current->isEndOfWord = true;
}

// Function to search for a file or directory path in the trie
bool search(struct TrieNode* root, const char* path) {
    struct TrieNode* current = root;
    char* dummy = (char*)malloc(sizeof(char)*strlen(path));
    strcpy(dummy,path);
    char* token = strtok(dummy, "/");
    while (token != NULL) {
        int index = hash(token, ALPHABET_SIZE);
        if (!current->children[index]) {
            return false; // The path is not present in the trie
        }
        current = current->children[index];
        token = strtok(NULL, "/");
    }
    if(current != NULL && current->isEndOfWord)
    {
        return current->number;
    }
    else
    {
        return -1;
    }
}

// Function to check if a node has no children
bool isLeafNode(struct TrieNode* node) {
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (node->children[i]) {
            return false;
        }
    }
    return true;
}

// Function to delete a file or directory path from the trie using linear probing
bool deletePath(struct TrieNode* root, const char* path) {
    struct TrieNode* current = root;
    char* dummy = (char*)malloc(sizeof(char)*strlen(path));
    strcpy(dummy,path);
    char* token = strtok(dummy, "/");
    struct TrieNode* parent = NULL;
    struct TrieNode* grandparent = NULL;
    int parent_index = -1;

    while (token != NULL) {
        int index = hash(token, ALPHABET_SIZE);
        // Linear probing to find the next available index
        while (current->children[index] != NULL) {
            if (strncmp(current->children[index]->name, token, strlen(current->children[index]->name)) == 0) {
                break;
            }
            index = (index + 1) % ALPHABET_SIZE;
        }

        if (!current->children[index]) {
            return false; // The path is not present in the trie
        }

        grandparent = parent;
        parent = current;
        parent_index = index;
        current = current->children[index];
        token = strtok(NULL, "/");
    }

    // If the end of the path is reached
    if (current->isEndOfWord) {
        current->isEndOfWord = false;
        // If the node has no children, it can be safely deleted
        if (isLeafNode(current)) {
            free(current);
            parent->children[parent_index] = NULL;
        }
        return true;
    }

    return false;
}

// Driver program
int main() {
    // Create the root of the trie
    struct TrieNode* root = createNode("root", 0);

    // Insert some file and directory paths into the trie
    insert(root, "documents/file1.txt", 1);
    insert(root, "documents/file2.txt", 2);
    insert(root, "documents/subfolder/file3.txt", 3);
    insert(root, "pictures/photo.jpg", 4);

    // Search for paths in the trie
    printf("Search results:\n");
    printf("Does \"documents/file1.txt\" exist? %d\n", search(root, "documents/file1.txt"));
    printf("Does \"documents/file3.txt\" exist? %d\n", search(root, "documents/file3.txt"));
    printf("Does \"music/song.mp3\" exist? %d\n", search(root, "music/song.mp3"));

    // // Delete paths from the trie
    if (deletePath(root, "documents/file1.txt")) {
        printf("Path \"documents/file1.txt\" deleted successfully.\n");
    } else {
        printf("Path \"documents/file1.txt\" not found in the trie.\n");
    }

    // Search again after deletion
    printf("\nSearch results after deletion:\n");
    printf("Does \"documents/file1.txt\" exist? %d\n", search(root, "documents/file1.txt"));
    printf("Does \"documents/file2.txt\" exist? %d\n", search(root, "documents/file2.txt"));

    // Free the memory used by the trie
    free(root);

    return 0;
}
