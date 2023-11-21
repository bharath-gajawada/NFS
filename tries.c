#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALPHABET_SIZE 26

struct TrieNode {
    struct TrieNode* children[ALPHABET_SIZE];
    int isEndOfPath;
};

// Function to initialize a new TrieNode
struct TrieNode* createNode() {
    struct TrieNode* node = (struct TrieNode*)malloc(sizeof(struct TrieNode));
    if (node) {
        for (int i = 0; i < ALPHABET_SIZE; i++) {
            node->children[i] = NULL;
        }
        node->isEndOfPath = 0;
    }
    return node;
}

// Function to insert a file path into the trie
void insertPath(struct TrieNode* root, const char* path) {
    int length = strlen(path);
    struct TrieNode* node = root;

    for (int level = 0; level < length; level++) {
        int index = path[level] - 'a';

        if (!node->children[index]) {
            node->children[index] = createNode();
        }

        node = node->children[index];
    }

    node->isEndOfPath = 1;
}

// Function to search for a file path in the trie
int searchPath(struct TrieNode* root, const char* path) {
    int length = strlen(path);
    struct TrieNode* node = root;

    for (int level = 0; level < length; level++) {
        int index = path[level] - 'a';

        if (!node->children[index]) {
            return 0; // Path not found
        }

        node = node->children[index];
    }

    return (node != NULL && node->isEndOfPath);
}

// Example usage
int main() {
    struct TrieNode* root = createNode();

    insertPath(root, "/home/user/documents");
    insertPath(root, "/home/user/pictures");
    insertPath(root, "/a/a/a");
    if (searchPath(root, "/home/user/documents")) {
        printf("Path found!\n");
    } else {
        printf("Path not found.\n");
    }

    if (searchPath(root, "/a/a/a")) {
        printf("Path found!\n");
    } else {
        printf("Path not found.\n");
    }

    // Don't forget to free the allocated memory
    // (This would typically be done when cleaning up the entire trie)
    free(root);

    return 0;
}
