#include<stdio.h>
#include<stdlib.h>
#include<string.h>

#define HASH_SIZE 2003
#define MAX 100

typedef struct Node{
    int key;
    char value[MAX];
    struct Node*prev;
    struct Node*next;
}Node;

typedef struct HashEntry{
    int key;
    Node *node;
    struct HashEntry*next;
}HashEntry;

typedef struct LRUCache{
    int capacity;
    int size;
    Node*head;
    Node*tail;
    HashEntry * table[HASH_SIZE];
}LRUCache;

int hashFunction(int key){
    return ((key%HASH_SIZE)+HASH_SIZE)%HASH_SIZE;
}

HashEntry * searchHashMap(LRUCache*cache,int key){
    int index = hashFunction(key);
    HashEntry *temp = cache->table[index];

    while(temp!=NULL){
        if(temp->key ==key){
            return temp;
        }
        temp = temp->next;
    }
    return NULL;
}

void insertHashMap(LRUCache *cache,int key,Node*node){
    int index = hashFunction(key);
    HashEntry *newEntry =(HashEntry*)malloc(sizeof(HashEntry));
    newEntry->key = key;
    newEntry->node = node;
    newEntry->next = cache->table[index];
    cache->table[index] = newEntry;
}


void deleteHashMap(LRUCache*cache ,int key){
    int index = hashFunction(key);
    HashEntry*temp = cache->table[index];
    HashEntry*prev = NULL;

    while(temp!=NULL){
        if(temp->key ==key){
            if(prev==NULL){
                cache->table[index] = temp->next;
            }
            else{
                prev->next = temp->next;
            }
            free(temp);
            return;
        }
        prev = temp;
        temp = temp->next;
    }
}


LRUCache * createCache(int capacity){
    LRUCache *cache = (LRUCache*)malloc(sizeof(LRUCache));

    cache->capacity = capacity;
    cache->size =0;
    cache->head = (Node*)malloc(sizeof(Node));
    cache->tail = (Node*)malloc(sizeof(Node));
    cache->head->prev = NULL;
    cache->head->next = cache->tail;

    cache->tail->prev = cache->head;
    cache->tail->next = NULL;

    for(int i=0;i<HASH_SIZE;i++){
        cache->table[i] = NULL;
    }
    return cache;
}

void addtoFront(LRUCache*cache,Node*node){
    node->next = cache->head->next;
    node->prev = cache->head;
    cache->head->next->prev = node;
    cache->head->next = node;
}

void removeNode(Node*node){
    Node*prevNode = node->prev;
    Node *nextNode = node->next;
    prevNode->next = nextNode;
    nextNode->prev = prevNode;
}


void movetoFront(LRUCache*cache,Node*node){
    removeNode(node);
    addtoFront(cache,node);
}


void removeLRU(LRUCache*cache){
    Node* lruNode = cache->tail->prev;
    removeNode(lruNode);
    deleteHashMap(cache,lruNode->key);
    free(lruNode);
    cache->size--;
}


char*get(LRUCache*cache ,int key){
    HashEntry *entry = searchHashMap(cache,key);
    if(entry ==NULL){
        return NULL;
    }
    Node *node = entry->node;
    movetoFront(cache,node);
    return node->value;
}


void put(LRUCache *cache,int key,char *value){
    HashEntry*entry = searchHashMap(cache,key);
    if(entry!=NULL){
        Node *node = entry->node;
        strcpy(node->value,value);
        movetoFront(cache,node);
        return;
    }

    if(cache->size == cache->capacity){
        removeLRU(cache);
    }

    Node*newNode = (Node*)malloc(sizeof(Node));
    newNode->key = key;
    strcpy(newNode->value,value);
    addtoFront(cache,newNode);
    insertHashMap(cache,key,newNode);
    cache->size++;
}


int main(){
    int capacity;
    scanf("%d",&capacity);

    LRUCache *cache = createCache(capacity);
    char command[10];
    int key;
    char value[MAX];
    while(1){
        scanf("%9s",command);

        if(strcmp(command,"PUT")==0){
            scanf("%d %99s",&key,value);
            put(cache,key,value);
        }
        else if(strcmp(command,"GET")==0){
            scanf("%d",&key);
            char *result = get(cache,key);
            if(result==NULL){
                printf("NULL\n");
            }else{
                printf("%s\n",result);
            }
        }
        else if(strcmp(command,"EXIT")==0){
            break;
        }
    }
    return 0;
}