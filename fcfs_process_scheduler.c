
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 1000
#define HASH 2003

typedef struct {
    int pid, burst, ioStart, ioDuration;
    int executed, ioLeft, completion;
    int state;
    char name[30];
} PCB;

typedef struct Node {
    int id;
    struct Node *next;
} Node;

PCB p[MAX];
int count = 0, table[HASH];

Node *readyFront = NULL, *readyRear = NULL;
Node *waitFront = NULL, *waitRear = NULL;
Node *termFront = NULL, *termRear = NULL;

void enqueue(Node **front, Node **rear, int id) {
    Node *n = malloc(sizeof(Node));
    n->id = id;
    n->next = NULL;

    if (!*rear) *front = n;
    else (*rear)->next = n;

    *rear = n;
}

int dequeue(Node **front, Node **rear) {
    if (!*front) return -1;

    Node *temp = *front;
    int id = temp->id;

    *front = temp->next;
    if (!*front) *rear = NULL;

    free(temp);
    return id;
}

/* HashMap: PID -> PCB index */
void insertHash(int pid, int index) {
    int h = pid % HASH;

    while (table[h] != -1)
        h = (h + 1) % HASH;

    table[h] = index;
}

int searchHash(int pid) {
    int h = pid % HASH, start = h;

    while (table[h] != -1) {
        if (p[table[h]].pid == pid)
            return table[h];

        h = (h + 1) % HASH;
        if (h == start) break;
    }
    return -1;
}

void terminate(int i, int time, int killed) {
    p[i].state = killed ? 4 : 3;
    p[i].completion = time;
    enqueue(&termFront, &termRear, i);
}

int main() {
    for (int i = 0; i < HASH; i++)
        table[i] = -1;

    int killPID[MAX], killTime[MAX], killCount = 0;
    int killed[MAX] = {0};

    char input[30];

    printf("Enter processes (END to finish):\n");

    while (scanf("%s", input) == 1 && strcmp(input, "END")) {
        if (!strcmp(input, "KILL")) {
            scanf("%d%d", &killPID[killCount],
                  &killTime[killCount]);
            killCount++;
        } else {
            PCB *x = &p[count];

            strcpy(x->name, input);
            scanf("%d%d%d%d", &x->pid, &x->burst,
                  &x->ioStart, &x->ioDuration);

            x->executed = 0;
            x->ioLeft = 0;
            x->completion = 0;
            x->state = 0;

            insertHash(x->pid, count);
            enqueue(&readyFront, &readyRear, count);
            count++;
        }
    }

    int time = 0, running = -1, finished = 0;

    while (finished < count) {

        /* Apply KILL events at start of tick */
        for (int k = 0; k < killCount; k++) {
            if (!killed[k] && killTime[k] == time) {
                int i = searchHash(killPID[k]);

                if (i != -1 && p[i].state != 3 &&
                    p[i].state != 4) {
                    if (running == i) running = -1;

                    terminate(i, time, 1);
                    killed[k] = 1;
                    finished++;
                }
            }
        }

        /* Select next FCFS process */
        if (running == -1) {
            while (readyFront) {
                int i = dequeue(&readyFront, &readyRear);

                if (p[i].state == 0) {
                    running = i;
                    p[i].state = 1;
                    break;
                }
            }
        }

        /* Execute one CPU tick */
        if (running != -1) {
            int i = running;
            p[i].executed++;

            if (p[i].executed == p[i].burst) {
                terminate(i, time + 1, 0);
                running = -1;
                finished++;
            }
        }

        /* Update parallel I/O operations */
        int n = waitFront ? 1 : 0;
        int size = 0;

        for (Node *t = waitFront; t; t = t->next)
            size++;

        for (int j = 0; j < size; j++) {
            int i = dequeue(&waitFront, &waitRear);

            if (p[i].state != 2) continue;

            p[i].ioLeft--;

            if (p[i].ioLeft == 0) {
                p[i].state = 0;
                enqueue(&readyFront, &readyRear, i);
            } else {
                enqueue(&waitFront, &waitRear, i);
            }
        }

        /* Start I/O at end of current tick */
        if (running != -1) {
            int i = running;

            if (p[i].ioDuration > 0 &&
                p[i].executed == p[i].ioStart) {

                p[i].state = 2;
                p[i].ioLeft = p[i].ioDuration;

                enqueue(&waitFront, &waitRear, i);
                running = -1;
            }
        }

        time++;
    }

    printf("\nPID\tName\tCPU\tIO\tStatus\tTurnaround\tWaiting\n");

    while (termFront) {
        int i = dequeue(&termFront, &termRear);

        printf("%d\t%s\t%d\t%d\t", p[i].pid,
               p[i].name, p[i].burst, p[i].ioDuration);

        if (p[i].state == 4)
            printf("KILLED at %d\t-\t\t-\n",
                   p[i].completion);
        else
            printf("OK\t%d\t\t%d\n",
                   p[i].completion,
                   p[i].completion - p[i].burst);
    }

    return 0;
}
