/*
 * Practical Session 1: Mutex Lock Demonstration
 * CSC 308 - Operating Systems | Week 6
 *
 * Objective: Demonstrate mutual exclusion using pthread mutex locks.
 *
 * Run modes:
 *   ./session1_mutex          -> runs WITHOUT mutex (race condition)
 *   ./session1_mutex mutex    -> runs WITH mutex (protected)
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>

#define NUM_THREADS 4
#define INCREMENTS_PER_THREAD 100000

long shared_counter = 0;
int use_mutex = 0;                 /* set from argv */
pthread_mutex_t counter_lock;      /* the mutex */

void *increment_function(void *arg) {
    long id = (long)arg;

    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        if (use_mutex) {
            pthread_mutex_lock(&counter_lock);
            shared_counter++;               /* protected: read-modify-write is atomic */
            pthread_mutex_unlock(&counter_lock);
        } else {
            shared_counter++;               /* unprotected: race condition */
        }
    }

    printf("Thread %ld finished its %d increments\n", id, INCREMENTS_PER_THREAD);
    return NULL;
}

int main(int argc, char *argv[]) {
    pthread_t threads[NUM_THREADS];

    if (argc > 1 && strcmp(argv[1], "mutex") == 0) {
        use_mutex = 1;
    }

    printf("=== Mutex Lock Demonstration ===\n");
    printf("Mode: %s\n", use_mutex ? "WITH mutex" : "WITHOUT mutex");
    printf("Threads: %d, Increments per thread: %d\n", NUM_THREADS, INCREMENTS_PER_THREAD);
    printf("Expected final counter value: %d\n\n", NUM_THREADS * INCREMENTS_PER_THREAD);

    if (use_mutex) {
        pthread_mutex_init(&counter_lock, NULL);
    }

    /* Create threads */
    for (long i = 0; i < NUM_THREADS; i++) {
        if (pthread_create(&threads[i], NULL, increment_function, (void *)i) != 0) {
            perror("pthread_create failed");
            exit(1);
        }
    }

    /* Wait for all threads to finish */
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    if (use_mutex) {
        pthread_mutex_destroy(&counter_lock);
    }

    printf("\nFinal counter value: %ld\n", shared_counter);

    if (shared_counter == NUM_THREADS * INCREMENTS_PER_THREAD) {
        printf("Result: CORRECT (no increments were lost)\n");
    } else {
        printf("Result: INCORRECT - lost %ld increments due to race condition\n",
               (long)(NUM_THREADS * INCREMENTS_PER_THREAD) - shared_counter);
    }

    return 0;
}
