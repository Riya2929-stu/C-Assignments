#include<stdio.h>
#include<stdlib.h>
#include<pthread.h>

typedef struct{
    int *buffer;
    int front,rear,count,capacity;
    int producers_done,consumed;
    long long sum;
    pthread_mutex_t mutex;
    pthread_cond_t not_full,not_empty;
}Buffer;

typedef struct{
    int start,end;
}Args;

Buffer b;
int *input;
int P;

void initializeBuffer(int capacity){
    b.buffer=malloc(capacity*sizeof(int));
    b.front=0;
    b.rear=0;
    b.count=0;
    b.capacity=capacity;
    b.producers_done=0;
    b.consumed=0;
    b.sum=0;
    pthread_mutex_init(&b.mutex,NULL);
    pthread_cond_init(&b.not_full,NULL);
    pthread_cond_init(&b.not_empty,NULL);
}

void insert(int value){
    pthread_mutex_lock(&b.mutex);

    while(b.count==b.capacity){
        pthread_cond_wait(&b.not_full,&b.mutex);
    }

    b.buffer[b.rear]=value;
    b.rear=(b.rear+1)%b.capacity;
    b.count++;

    pthread_cond_signal(&b.not_empty);
    pthread_mutex_unlock(&b.mutex);
}

int removeItem(){
    pthread_mutex_lock(&b.mutex);

    while(b.count==0 && b.producers_done<P){
        pthread_cond_wait(&b.not_empty,&b.mutex);
    }

    if(b.count==0 && b.producers_done==P){
        pthread_mutex_unlock(&b.mutex);
        return -1;
    }

    int value=b.buffer[b.front];
    b.front=(b.front+1)%b.capacity;
    b.count--;

    b.consumed++;
    b.sum+=value;

    pthread_cond_signal(&b.not_full);
    pthread_mutex_unlock(&b.mutex);

    return value;
}

void* produce(void *arg){
    Args *a=(Args*)arg;

    for(int i=a->start;i<a->end;i++){
        insert(input[i]);
    }

    pthread_mutex_lock(&b.mutex);
    b.producers_done++;
    pthread_cond_broadcast(&b.not_empty);
    pthread_mutex_unlock(&b.mutex);

    return NULL;
}

void* consume(void *arg){
    while(1){
        int value=removeItem();
        if(value==-1){
            break;
        }
    }
    return NULL;
}

void destroyBuffer(){
    free(b.buffer);
    pthread_mutex_destroy(&b.mutex);
    pthread_cond_destroy(&b.not_full);
    pthread_cond_destroy(&b.not_empty);
}

int main(){
    int N,C,S;
    scanf("%d%d%d%d",&N,&P,&C,&S);

    input=malloc(N*sizeof(int));

    for(int i=0;i<N;i++){
        scanf("%d",&input[i]);
    }

    initializeBuffer(S);

    pthread_t producer[P],consumer[C];
    Args args[P];

    for(int i=0;i<C;i++){
        pthread_create(&consumer[i],NULL,consume,NULL);
    }

    for(int i=0;i<P;i++){
        args[i].start=i*N/P;
        args[i].end=(i+1)*N/P;
        pthread_create(&producer[i],NULL,produce,&args[i]);
    }

    for(int i=0;i<P;i++){
        pthread_join(producer[i],NULL);
    }

    for(int i=0;i<C;i++){
        pthread_join(consumer[i],NULL);
    }

    printf("Total elements consumed: %d\n",b.consumed);
    printf("Sum of elements: %lld\n",b.sum);

    destroyBuffer();
    free(input);

    return 0;
}
