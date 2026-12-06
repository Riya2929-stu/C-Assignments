
#include<stdio.h>
#include<stdlib.h>
#include<string.h>

#define SIZE 101

#define READY 1
#define RUNNING 2
#define WAITING 3
#define TERMINATED 4

typedef struct PCB{
    int pid;
    char name[50];
    int burstTime;
    int remainingTime;
    int executedTime;
    int ioStartTime;
    int ioDuration;
    int ioRemaining;
    int ioStarted;
    int completionTime;
    int killedAt;
    int state;
}PCB;

typedef struct HashNode{
    PCB *process;
    struct HashNode *next;
}HashNode;

typedef struct Node{
    PCB *process;
    struct Node *next;
}Node;

typedef struct Queue{
    Node *front;
    Node *rear;
}Queue;

typedef struct{
    int pid;
    int killTime;
    int done;
}KillEvent;

HashNode *hashMap[SIZE];
Queue readyQueue,waitingQueue,terminatedQueue;
int systemClock=0,terminatedCount=0;

int hashFunction(int pid){
    return pid%SIZE;
}

void insertHashMap(PCB *p){
    int index=hashFunction(p->pid);
    HashNode *newNode=malloc(sizeof(HashNode));
    newNode->process=p;
    newNode->next=hashMap[index];
    hashMap[index]=newNode;
}

PCB* searchHashMap(int pid){
    int index=hashFunction(pid);
    HashNode *temp=hashMap[index];

    while(temp!=NULL){
        if(temp->process->pid==pid)
            return temp->process;
        temp=temp->next;
    }
    return NULL;
}

void initializeQueue(Queue *q){
    q->front=NULL;
    q->rear=NULL;
}

void enqueue(Queue *q,PCB *p){
    Node *newNode=malloc(sizeof(Node));
    newNode->process=p;
    newNode->next=NULL;

    if(q->rear==NULL){
        q->front=newNode;
        q->rear=newNode;
    }
    else{
        q->rear->next=newNode;
        q->rear=newNode;
    }
}

PCB* dequeue(Queue *q){
    if(q->front==NULL)
        return NULL;

    Node *temp=q->front;
    PCB *p=temp->process;
    q->front=temp->next;

    if(q->front==NULL)
        q->rear=NULL;

    free(temp);
    return p;
}

void removeFromQueue(Queue *q,PCB *p){
    Node *temp=q->front;
    Node *prev=NULL;

    while(temp!=NULL){
        if(temp->process==p){
            if(prev==NULL)
                q->front=temp->next;
            else
                prev->next=temp->next;

            if(q->rear==temp)
                q->rear=prev;

            free(temp);
            return;
        }
        prev=temp;
        temp=temp->next;
    }
}

void createProcess(PCB *p){
    p->remainingTime=p->burstTime;
    p->executedTime=0;
    p->ioRemaining=0;
    p->ioStarted=0;
    p->completionTime=-1;
    p->killedAt=-1;
    p->state=READY;

    insertHashMap(p);
    enqueue(&readyQueue,p);
}

void handleKill(KillEvent events[],int count,PCB **running){
    for(int i=0;i<count;i++){
        if(events[i].done==0 && events[i].killTime==systemClock){
            PCB *p=searchHashMap(events[i].pid);
            events[i].done=1;

            if(p==NULL || p->state==TERMINATED)
                continue;

            if(p->state==READY)
                removeFromQueue(&readyQueue,p);
            else if(p->state==WAITING)
                removeFromQueue(&waitingQueue,p);
            else if(p->state==RUNNING)
                *running=NULL;

            p->state=TERMINATED;
            p->killedAt=systemClock;
            enqueue(&terminatedQueue,p);
            terminatedCount++;
        }
    }
}

void handleIO(){
    Node *temp=waitingQueue.front;
    Node *prev=NULL;

    while(temp!=NULL){
        PCB *p=temp->process;
        p->ioRemaining--;

        if(p->ioRemaining==0){
            Node *del=temp;

            if(prev==NULL)
                waitingQueue.front=temp->next;
            else
                prev->next=temp->next;

            if(waitingQueue.rear==temp)
                waitingQueue.rear=prev;

            temp=temp->next;
            free(del);

            p->state=READY;
            enqueue(&readyQueue,p);
        }
        else{
            prev=temp;
            temp=temp->next;
        }
    }
}

void executeProcess(PCB **running){
    if(*running==NULL){
        *running=dequeue(&readyQueue);
        if(*running!=NULL)
            (*running)->state=RUNNING;
    }

    if(*running!=NULL){
        (*running)->remainingTime--;
        (*running)->executedTime++;
    }

    handleIO();

    if(*running!=NULL){
        PCB *p=*running;

        if(p->remainingTime==0){
        p->state=TERMINATED;
        p->completionTime=systemClock+1;
        enqueue(&terminatedQueue,p);
        terminatedCount++;
        *running=NULL;
        }
        else if(p->ioStartTime!=-1 && p->executedTime==p->ioStartTime && p->ioStarted==0){
            p->ioStarted=1;
            p->ioRemaining=p->ioDuration;
            p->state=WAITING;
            enqueue(&waitingQueue,p);
            *running=NULL;
        }
    }

    systemClock++;
}

void displayResults(PCB p[],int n){
    printf("\nPID\tName\tCPU\tIO\tTurnaround\tWaiting\tStatus\n");

    for(int i=0;i<n;i++){
        printf("%d\t%s\t%d\t%d\t",p[i].pid,p[i].name,p[i].burstTime,p[i].ioDuration==-1?0:p[i].ioDuration);

        if(p[i].killedAt!=-1)
            printf("-\t\t-\tKILLED AT %d\n",p[i].killedAt);
        else
            printf("%d\t\t%d\tOK\n",p[i].completionTime,p[i].completionTime-p[i].burstTime);
    }
}

int main(){
    PCB processes[100];
    KillEvent events[100];
    int n=0,killCount=0;
    char line[200];
    PCB *running=NULL;

    initializeQueue(&readyQueue);
    initializeQueue(&waitingQueue);
    initializeQueue(&terminatedQueue);

    while(fgets(line,sizeof(line),stdin)!=NULL){
        char first[50];

        if(sscanf(line,"%49s",first)!=1)
            continue;

        if(strcmp(first,"KILL")==0){
            sscanf(line,"%*s %d %d",&events[killCount].pid,&events[killCount].killTime);
            events[killCount].done=0;
            killCount++;
        }
        else{
            char ioStart[20],ioDuration[20];

            sscanf(line,"%49s %d %d %19s %19s",processes[n].name,&processes[n].pid,&processes[n].burstTime,ioStart,ioDuration);

        if(strcmp(ioStart,"-")==0 || (atoi(ioStart)==0 && atoi(ioDuration)==0)){
            processes[n].ioStartTime=-1;
            processes[n].ioDuration=-1;
        }
        else{
            processes[n].ioStartTime=atoi(ioStart);
            processes[n].ioDuration=atoi(ioDuration);
        }

            createProcess(&processes[n]);
            n++;
        }
    }

    while(terminatedCount<n){
        handleKill(events,killCount,&running);
        executeProcess(&running);
    }

    displayResults(processes,n);
    return 0;
}
