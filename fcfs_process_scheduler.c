
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 1000
#define HASH 2003

#define READY 0
#define RUNNING 1
#define WAITING 2
#define TERMINATED 3
#define KILLED 4

// -------------------- STRUCTURES --------------------

typedef struct
{
    int pid;
    char name[30];

    int burst;
    int ioStart;
    int ioDuration;

    int executed;
    int ioLeft;

    int completion;
    int state;

} PCB;

typedef struct Node
{
    int id;
    struct Node *next;
} Node;

typedef struct
{
    int pid;
    int time;
    int applied;
} KillEvent;


// -------------------- GLOBAL VARIABLES --------------------

PCB p[MAX];

int hashTable[HASH];

int count = 0;

KillEvent kills[MAX];
int killCount = 0;

Node *readyFront = NULL;
Node *readyRear = NULL;

Node *waitingFront = NULL;
Node *waitingRear = NULL;

Node *termFront = NULL;
Node *termRear = NULL;


// -------------------- QUEUE FUNCTIONS --------------------

void enqueue(Node **front, Node **rear, int id)
{
    Node *newNode = malloc(sizeof(Node));

    newNode->id = id;
    newNode->next = NULL;

    if (*rear == NULL)
    {
        *front = *rear = newNode;
    }
    else
    {
        (*rear)->next = newNode;
        *rear = newNode;
    }
}

int dequeue(Node **front, Node **rear)
{
    if (*front == NULL)
        return -1;

    Node *temp = *front;

    int id = temp->id;

    *front = (*front)->next;

    if (*front == NULL)
        *rear = NULL;

    free(temp);

    return id;
}

void removeFromQueue(Node **front, Node **rear, int id)
{
    Node *curr = *front;
    Node *prev = NULL;

    while (curr != NULL)
    {
        if (curr->id == id)
        {
            if (prev == NULL)
                *front = curr->next;
            else
                prev->next = curr->next;

            if (curr == *rear)
                *rear = prev;

            free(curr);
            return;
        }

        prev = curr;
        curr = curr->next;
    }
}


// -------------------- HASHMAP FUNCTIONS --------------------

int hashFunction(int pid)
{
    int index = pid % HASH;

    if (index < 0)
        index += HASH;

    return index;
}

int searchHash(int pid)
{
    int index = hashFunction(pid);

    while (hashTable[index] != -1)
    {
        if (p[hashTable[index]].pid == pid)
            return hashTable[index];

        index = (index + 1) % HASH;
    }

    return -1;
}

int insertHash(int id)
{
    int pid = p[id].pid;

    if (searchHash(pid) != -1)
        return 0;

    int index = hashFunction(pid);

    while (hashTable[index] != -1)
    {
        index = (index + 1) % HASH;
    }

    hashTable[index] = id;

    return 1;
}

// -------------------- PROCESS INITIALIZATION --------------------

void initializeProcess(char name[], int pid, int burst,
                       int ioStart, int ioDuration)
{
    if (count >= MAX)
    {
        printf("Maximum process limit reached.\n");
        return;
    }

    if (burst <= 0 || ioDuration < 0)
    {
        printf("Invalid process details.\n");
        return;
    }

    if (ioDuration > 0 &&
        (ioStart <= 0 || ioStart >= burst))
    {
        printf("Invalid I/O start time.\n");
        return;
    }

    int id = count;

    p[id].pid = pid;
    strcpy(p[id].name, name);

    p[id].burst = burst;
    p[id].ioStart = ioStart;
    p[id].ioDuration = ioDuration;

    p[id].executed = 0;
    p[id].ioLeft = 0;

    p[id].completion = -1;
    p[id].state = READY;

    if (!insertHash(id))
    {
        printf("Duplicate PID or HashMap full: %d\n", pid);
        return;
    }

    enqueue(&readyFront, &readyRear, id);

    count++;
}


// -------------------- INPUT FUNCTION --------------------

void readInput()
{
    char command[30];

    while (scanf("%29s", command) == 1)
    {
        if (strcmp(command, "END") == 0)
            break;

        if (strcmp(command, "KILL") == 0)
        {
            int pid, time;

            scanf("%d %d", &pid, &time);

            if (killCount < MAX && time >= 0)
            {
                kills[killCount].pid = pid;
                kills[killCount].time = time;
                kills[killCount].applied = 0;

                killCount++;
            }

            continue;
        }

        char ioStartStr[20];
        char ioDurationStr[20];

        int pid, burst;

        scanf("%d %d %19s %19s",
              &pid, &burst, ioStartStr, ioDurationStr);

        int ioStart = -1;
        int ioDuration = 0;

        if (strcmp(ioStartStr, "-") != 0)
        {
            ioStart = atoi(ioStartStr);
            ioDuration = atoi(ioDurationStr);
        }

        initializeProcess(command, pid, burst,
                          ioStart, ioDuration);
    }
}


// -------------------- TERMINATION FUNCTION --------------------

void terminateProcess(int id, int time, int killed)
{
    p[id].completion = time;

    if (killed)
    {
        p[id].state = KILLED;

        printf("[Time %d] Process %s (PID %d) killed\n",
               time, p[id].name, p[id].pid);
    }
    else
    {
        p[id].state = TERMINATED;

        printf("[Time %d] Process %s (PID %d) completed\n",
               time, p[id].name, p[id].pid);
    }

    enqueue(&termFront, &termRear, id);
}


// -------------------- KILL EVENT FUNCTION --------------------

void applyKillEvents(int time, int *running, int *finished)
{
    for (int i = 0; i < killCount; i++)
    {
        if (kills[i].time != time || kills[i].applied)
            continue;

        kills[i].applied = 1;

        int id = searchHash(kills[i].pid);

        if (id == -1)
            continue;

        if (p[id].state == TERMINATED ||
            p[id].state == KILLED)
            continue;

        if (*running == id)
            *running = -1;

        removeFromQueue(&readyFront, &readyRear, id);
        removeFromQueue(&waitingFront, &waitingRear, id);

        terminateProcess(id, time, 1);

        (*finished)++;
    }
}


// -------------------- READY QUEUE FUNCTION --------------------

int getNextProcess(int time)
{
    int id;

    while ((id = dequeue(&readyFront, &readyRear)) != -1)
    {
        if (p[id].state != READY)
            continue;

        p[id].state = RUNNING;

        printf("[Time %d] CPU started process %s (PID %d)\n",
               time, p[id].name, p[id].pid);

        return id;
    }

    return -1;
}


// -------------------- CPU EXECUTION FUNCTION --------------------

void executeCPU(int *running, int time, int *finished)
{
    int id = *running;

    if (id == -1)
        return;

    p[id].executed++;

    printf("[Time %d-%d] Running %s (PID %d)\n",
           time, time + 1, p[id].name, p[id].pid);

    // Check whether CPU burst is completed
    if (p[id].executed == p[id].burst)
    {
        terminateProcess(id, time + 1, 0);

        *running = -1;

        (*finished)++;
    }
}


// -------------------- I/O COMPLETION FUNCTION --------------------

void updateIO()
{
    int size = 0;

    Node *temp = waitingFront;

    while (temp != NULL)
    {
        size++;
        temp = temp->next;
    }

    // Process only the processes that were waiting
    // at the beginning of this I/O update.

    for (int i = 0; i < size; i++)
    {
        int id = dequeue(&waitingFront, &waitingRear);

        if (id == -1)
            break;

        p[id].ioLeft--;

        if (p[id].ioLeft == 0)
        {
            p[id].state = READY;

            printf("[Time ] I/O completed for %s (PID %d)\n", p[id].name, p[id].pid);

            enqueue(&readyFront, &readyRear, id);
        }
        else
        {
            enqueue(&waitingFront, &waitingRear, id);
        }
    }
}


// -------------------- I/O START FUNCTION --------------------

void checkIOStart(int *running, int time)
{
    int id = *running;

    if (id == -1)
        return;

    if (p[id].ioDuration > 0 &&
        p[id].executed == p[id].ioStart)
    {
        p[id].state = WAITING;

        p[id].ioLeft = p[id].ioDuration;

        enqueue(&waitingFront, &waitingRear, id);

        printf("[Time %d] Process %s (PID %d) started I/O\n",
               time + 1, p[id].name, p[id].pid);

        *running = -1;
    }
}


// -------------------- FINAL OUTPUT FUNCTION --------------------

void printResults()
{
    printf("\nPID\tName\tCPU\tIO\tStatus\t\tTurnaround\tWaiting\n");

    // Print in original input order.

    for (int i = 0; i < count; i++)
    {
        int ioTime = p[i].ioDuration;

        if (p[i].state == KILLED)
        {
            printf("%d\t%s\t%d\t%d\tKILLED at %d\t-\t\t-\n",
                   p[i].pid,
                   p[i].name,
                   p[i].burst,
                   ioTime,
                   p[i].completion);
        }
        else
        {
            int turnaround = p[i].completion;

            // This includes both ready-queue waiting
            // and time spent performing I/O.
            int waiting = turnaround - p[i].burst;

            printf("%d\t%s\t%d\t%d\tOK\t\t%d\t\t%d\n",
                   p[i].pid,
                   p[i].name,
                   p[i].burst,
                   ioTime,
                   turnaround,
                   waiting);
        }
    }
}


// -------------------- MAIN FUNCTION --------------------

int main()
{
    // Initialize HashMap
    for (int i = 0; i < HASH; i++)
        hashTable[i] = -1;

    // Read all processes and KILL events
    readInput();

    int time = 0;
    int finished = 0;
    int running = -1;

    // Continue until all processes finish or are killed
    while (finished < count)
    {
        // 1. Apply KILL events at the start of this tick
        applyKillEvents(time, &running, &finished);

        // 2. Select next process if CPU is free
        if (running == -1)
            running = getNextProcess(time);

        // 3. Execute one CPU tick
        executeCPU(&running, time, &finished);

        // 4. Update processes already in the Waiting Queue
        updateIO();

        // 5. Check whether running process should start I/O
        checkIOStart(&running, time);

        // Move to next simulated time tick
        time++;
    }

    // Display final statistics
    printResults();

    return 0;
}
