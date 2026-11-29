#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HASH_SIZE 2000

typedef struct Node
{
    int key;
    char *data;
    struct Node *prev;
    struct Node *next;
    struct Node *hashNext;
} Node;

typedef struct Cache
{
    int capacity;
    int size;
    Node *head;
    Node *tail;
    Node *map[HASH_SIZE];
} Cache;

Cache cache;

int hash(int key)
{
    return (int)key % HASH_SIZE;
}

Node *findNode(int key)
{
    Node *node = cache.map[hash(key)];

    while (node != NULL && node->key != key)
    {
        node = node->hashNext;
    }
    return node;
}

void removeFromQueue(Node *node)
{
    if (node->prev != NULL)
    {
        node->prev->next = node->next;
    }
    else
    {
        cache.head = node->next;
    }

    if (node->next != NULL)
    {
        node->next->prev = node->prev;
    }
    else
    {
        cache.tail = node->prev;
    }
}

void addToFront(Node *node)
{
    node->prev = NULL;
    node->next = cache.head;

    if (cache.head != NULL)
    {
        cache.head->prev = node;
    }
    else
    {
        cache.tail = node;
    }
    cache.head = node;
}

void freeCache(void)
{
    Node *node = cache.head;

    while (node != NULL)
    {
        Node *next = node->next;
        free(node->data);
        free(node);
        node = next;
    }

    cache.head = NULL;
    cache.tail = NULL;
    cache.size = 0;
    cache.capacity = 0;

    for (int i = 0; i < HASH_SIZE; i++)
    {
        cache.map[i] = NULL;
    }
}

void createCache(int capacity)
{
    if (capacity < 1 || capacity > 1000)
    {
        printf("Capacity must be between 1 and 1000.\n");
        return;
    }

    freeCache();
    cache.capacity = capacity;
}

char *get(int key)
{
    Node *node = findNode(key);

    if (node == NULL)
    {
        return NULL;
    }

    removeFromQueue(node);
    addToFront(node);
    return node->data;
}

void evictLRU(void)
{
    Node *node = cache.tail;
    int index = hash(node->key);
    Node *current = cache.map[index];

    if (current == node)
    {
        cache.map[index] = node->hashNext;
    }
    else
    {
        while (current->hashNext != node)
        {
            current = current->hashNext;
        }
        current->hashNext = node->hashNext;
    }

    removeFromQueue(node);
    free(node->data);
    free(node);
    cache.size--;
}

void put(int key, const char *value)
{
    if (cache.capacity == 0)
    {
        return;
    }

    Node *node = findNode(key);
    char *copy = malloc(strlen(value) + 1);

    if (copy == NULL)
    {
        printf("Memory allocation failed.\n");
        return;
    }
    strcpy(copy, value);

    if (node != NULL)
    {
        free(node->data);
        node->data = copy;
        removeFromQueue(node);
        addToFront(node);
        return;
    }

    node = malloc(sizeof(Node));
    if (node == NULL)
    {
        free(copy);
        printf("Memory allocation failed.\n");
        return;
    }

    if (cache.size == cache.capacity)
    {
        evictLRU();
    }

    node->key = key;
    node->data = copy;
    int index = hash(key);
    node->hashNext = cache.map[index];
    cache.map[index] = node;
    addToFront(node);
    cache.size++;
}

int main(void)
{
    char command[20];
    char data[1000];
    int key;
    int capacity;

    while (scanf("%19s", command) == 1)
    {
        if (strcmp(command, "exit") == 0)
        {
            break;
        }
        else if (strcmp(command, "createCache") == 0)
        {
            if (scanf("%d", &capacity) != 1)
            {
                break;
            }
            createCache(capacity);
        }
        else if (strcmp(command, "put") == 0)
        {
            if (scanf("%d %999s", &key, data) != 2)
            {
                break;
            }
            put(key, data);
        }
        else if (strcmp(command, "get") == 0)
        {
            if (scanf("%d", &key) != 1)
            {
                break;
            }

            char *value = get(key);
            if (value == NULL)
            {
                printf("NULL\n");
            }
            else
            {
                printf("%s\n", value);
            }
        }
    }

    freeCache();
    return 0;
}