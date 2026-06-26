/*
 * Practical Session 2: Producer-Consumer Simulation
 * CSC 308 - Operating Systems | Week 6
 *
 * Objective: Implement the Producer-Consumer problem using POSIX semaphores.
 *
 * Buffer: fixed-size circular buffer.
 * Semaphores:
 *   mutex (1)  -> protects access to the buffer itself
 *   empty (N)  -> counts empty slots (producer waits on this)
 *   full  (0)  -> counts full slots  (consumer waits on this)
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS 10   /* items the producer will generate */

int buffer[BUFFER_SIZE];
int in = 0;   /* next free slot to write to  */
int out = 0;  /* next filled slot to read from */

sem_t mutex_sem;   /* binary semaphore, value 1 */
sem_t empty_sem;   /* counts empty slots, starts at BUFFER_SIZE */
sem_t full_sem;    /* counts full slots, starts at 0 */

void print_buffer_status(const char *actor, int item) {
    printf("[%s] item %d | buffer slots filled: ", actor, item);
    int count;
    sem_getvalue(&full_sem, &count);
    printf("%d/%d\n", count, BUFFER_SIZE);
}

void *producer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&empty_sem);          /* wait for an empty slot */
        sem_wait(&mutex_sem);          /* lock the buffer */

        buffer[in] = i;
        printf("Producer -> produced item %d at slot %d\n", i, in);
        in = (in + 1) % BUFFER_SIZE;

        sem_post(&mutex_sem);          /* unlock the buffer */
        sem_post(&full_sem);           /* signal a new full slot */

        usleep(50000);  /* 50ms: simulate producer being slower/faster than consumer */
    }
    return NULL;
}

void *consumer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&full_sem);           /* wait for a full slot */
        sem_wait(&mutex_sem);          /* lock the buffer */

        int item = buffer[out];
        printf("                          Consumer -> consumed item %d from slot %d\n", item, out);
        out = (out + 1) % BUFFER_SIZE;

        sem_post(&mutex_sem);          /* unlock the buffer */
        sem_post(&empty_sem);          /* signal a new empty slot */

        usleep(80000);  /* 80ms: consumer slightly slower, so buffer should fill up at times */
    }
    return NULL;
}

int main() {
    pthread_t prod_thread, cons_thread;

    sem_init(&mutex_sem, 0, 1);
    sem_init(&empty_sem, 0, BUFFER_SIZE);
    sem_init(&full_sem, 0, 0);

    printf("=== Producer-Consumer Simulation ===\n");
    printf("Buffer size: %d, Items to produce/consume: %d\n\n", BUFFER_SIZE, NUM_ITEMS);

    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    sem_destroy(&mutex_sem);
    sem_destroy(&empty_sem);
    sem_destroy(&full_sem);

    printf("\nAll items produced and consumed successfully. No overflow, no race.\n");
    return 0;
}
