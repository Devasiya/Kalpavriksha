#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct
{
    int *items;
    int capacity;
    int front;
    int rear;
    int count;
    int producersFinished;
    int consumedCount;
    long long consumedSum;
    pthread_mutex_t mutex;
    pthread_cond_t notFull;
    pthread_cond_t notEmpty;
} Buffer;

typedef struct
{
    const int *values;
    int start;
    int end;
} ProducerArgs;

static Buffer buffer;

static int initializeBuffer(int capacity)
{
    buffer.items = malloc((size_t)capacity * sizeof(*buffer.items));
    if (buffer.items == NULL)
    {
        return 0;
    }
    buffer.capacity = capacity;
    buffer.front = 0;
    buffer.rear = 0;
    buffer.count = 0;
    buffer.producersFinished = 0;
    buffer.consumedCount = 0;
    buffer.consumedSum = 0;

    if (pthread_mutex_init(&buffer.mutex, NULL) != 0)
    {
        free(buffer.items);
        return 0;
    }
    if (pthread_cond_init(&buffer.notFull, NULL) != 0)
    {
        pthread_mutex_destroy(&buffer.mutex);
        free(buffer.items);
        return 0;
    }
    if (pthread_cond_init(&buffer.notEmpty, NULL) != 0)
    {
        pthread_cond_destroy(&buffer.notFull);
        pthread_mutex_destroy(&buffer.mutex);
        free(buffer.items);
        return 0;
    }
    return 1;
}

static void insert(int value)
{
    pthread_mutex_lock(&buffer.mutex);
    while (buffer.count == buffer.capacity)
    {
        pthread_cond_wait(&buffer.notFull, &buffer.mutex);
    }

    buffer.items[buffer.rear] = value;
    buffer.rear = (buffer.rear + 1) % buffer.capacity;
    buffer.count++;
    pthread_cond_signal(&buffer.notEmpty);
    pthread_mutex_unlock(&buffer.mutex);
}

static int removeItem(int *value)
{
    pthread_mutex_lock(&buffer.mutex);
    while (buffer.count == 0 && !buffer.producersFinished)
    {
        pthread_cond_wait(&buffer.notEmpty, &buffer.mutex);
    }
    if (buffer.count == 0)
    {
        pthread_mutex_unlock(&buffer.mutex);
        return 0;
    }

    *value = buffer.items[buffer.front];
    buffer.front = (buffer.front + 1) % buffer.capacity;
    buffer.count--;
    buffer.consumedCount++;
    buffer.consumedSum += *value;
    pthread_cond_signal(&buffer.notFull);
    pthread_mutex_unlock(&buffer.mutex);
    return 1;
}

static void *produce(void *arg)
{
    ProducerArgs *producer = arg;
    for (int i = producer->start; i < producer->end; i++)
    {
        insert(producer->values[i]);
    }
    return NULL;
}

static void *consume(void *arg)
{
    int value;
    (void)arg;
    while (removeItem(&value))
    {
       
    }
    return NULL;
}

static void destroyBuffer(void)
{
    pthread_cond_destroy(&buffer.notEmpty);
    pthread_cond_destroy(&buffer.notFull);
    pthread_mutex_destroy(&buffer.mutex);
    free(buffer.items);
}

int main(void)
{
    int n, p, c, capacity;
    int *values;
    pthread_t producers[10], consumers[10];
    ProducerArgs args[10];
    int producerCount = 0, consumerCount = 0;
    int failed = 0;

    if (scanf("%d %d %d %d", &n, &p, &c, &capacity) != 4 ||
        n < 1 || n > 100000 || p < 1 || p > 10 ||
        c < 1 || c > 10 || capacity < 1 || capacity > 1000)
    {
        printf("Invalid input parameters.\n");
        return 1;
    }

    values = malloc((size_t)n * sizeof(*values));
    if (values == NULL)
    {
        printf("Could not allocate input values.\n");
        return 1;
    }
    for (int i = 0; i < n; i++)
    {
        long long value;
        if (scanf("%lld", &value) != 1 || value < 1 || value > INT_MAX)
        {
            printf("Input values must be positive integers.\n");
            free(values);
            return 1;
        }
        values[i] = (int)value;
    }
    if (!initializeBuffer(capacity))
    {
        printf("Could not initialize the buffer.\n");
        free(values);
        return 1;
    }

    for (int i = 0; i < c; i++)
    {
        if (pthread_create(&consumers[i], NULL, consume, NULL) != 0)
        {
            failed = 1;
            break;
        }
        consumerCount++;
    }
    if (!failed)
    {
        for (int i = 0; i < p; i++)
        {
            args[i].values = values;
            args[i].start = i * (n / p) + (i < n % p ? i : n % p);
            args[i].end = args[i].start + n / p + (i < n % p ? 1 : 0);
            if (pthread_create(&producers[i], NULL, produce, &args[i]) != 0)
            {
                failed = 1;
                break;
            }
            producerCount++;
        }
    }

    for (int i = 0; i < producerCount; i++)
    {
        pthread_join(producers[i], NULL);
    }
    pthread_mutex_lock(&buffer.mutex);
    buffer.producersFinished = 1;
    pthread_cond_broadcast(&buffer.notEmpty);
    pthread_mutex_unlock(&buffer.mutex);
    for (int i = 0; i < consumerCount; i++)
    {
        pthread_join(consumers[i], NULL);
    }

    if (failed)
    {
        printf("Could not create all threads.\n");
    }
    else
    {
        printf("Total elements consumed: %d\n", buffer.consumedCount);
        printf("Sum of elements: %lld\n", buffer.consumedSum);
    }
    destroyBuffer();
    free(values);
    return failed ? 1 : 0;
}