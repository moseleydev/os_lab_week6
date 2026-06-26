/*
 * Practical Session 3: Semaphore Implementation in C
 * CSC 308 - Operating Systems | Week 6
 *
 * Objective: Compare mutex locks and semaphores for protecting shared
 * resources, and experiment with counting semaphores.
 *
 * Part A: Binary semaphore vs mutex protecting a shared counter (timed).
 * Part B: Counting semaphore that allows 3 threads into a "resource pool"
 *         at the same time, instead of just 1.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define NUM_THREADS 4
#define INCREMENTS_PER_THREAD 200000
#define POOL_PERMITS 3      /* counting semaphore: 3 threads allowed at once */
#define POOL_THREADS 6

/* ---------- Part A: mutex vs binary semaphore ---------- */

long counter_mutex_version = 0;
long counter_sem_version = 0;

pthread_mutex_t lock_a;
sem_t sem_a;

void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        pthread_mutex_lock(&lock_a);
        counter_mutex_version++;
        pthread_mutex_unlock(&lock_a);
    }
    return NULL;
}

void *increment_with_semaphore(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        sem_wait(&sem_a);
        counter_sem_version++;
        sem_post(&sem_a);
    }
    return NULL;
}

double run_and_time(void *(*func)(void *)) {
    pthread_t threads[NUM_THREADS];
    struct timespec start, end;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (long i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, func, (void *)i);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);

    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

/* ---------- Part B: counting semaphore (resource pool) ---------- */

sem_t pool_sem;
int active_in_pool = 0;
pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER; /* just to keep printf tidy */

void *use_resource_pool(void *arg) {
    long id = (long)arg;

    sem_wait(&pool_sem);  /* take a permit; blocks once 3 are in use */

    pthread_mutex_lock(&print_lock);
    active_in_pool++;
    printf("Thread %ld entered the pool (currently active: %d/%d)\n",
           id, active_in_pool, POOL_PERMITS);
    pthread_mutex_unlock(&print_lock);

    usleep(200000); /* simulate using the resource, e.g. a DB connection */

    pthread_mutex_lock(&print_lock);
    active_in_pool--;
    printf("Thread %ld left the pool   (currently active: %d/%d)\n",
           id, active_in_pool, POOL_PERMITS);
    pthread_mutex_unlock(&print_lock);

    sem_post(&pool_sem);  /* release the permit */
    return NULL;
}

int main() {
    printf("=== Part A: Mutex vs Binary Semaphore (timed) ===\n");
    printf("Threads: %d, Increments per thread: %d, Expected total: %d\n\n",
           NUM_THREADS, INCREMENTS_PER_THREAD, NUM_THREADS * INCREMENTS_PER_THREAD);

    pthread_mutex_init(&lock_a, NULL);
    double mutex_time = run_and_time(increment_with_mutex);
    printf("Mutex version    -> final value: %-8ld time: %.4f sec\n",
           counter_mutex_version, mutex_time);
    pthread_mutex_destroy(&lock_a);

    sem_init(&sem_a, 0, 1); /* binary semaphore: starts at 1, like a mutex */
    double sem_time = run_and_time(increment_with_semaphore);
    printf("Semaphore version -> final value: %-8ld time: %.4f sec\n",
           counter_sem_version, sem_time);
    sem_destroy(&sem_a);

    printf("\nKey takeaway: both give the CORRECT result. Mutexes are usually\n");
    printf("slightly faster for simple binary exclusion because they're built\n");
    printf("for exactly that case; semaphores add the extra ability to count.\n");

    printf("\n=== Part B: Counting Semaphore (resource pool of %d) ===\n", POOL_PERMITS);
    sem_init(&pool_sem, 0, POOL_PERMITS); /* allow 3 threads in simultaneously */

    pthread_t pool_threads[POOL_THREADS];
    for (long i = 0; i < POOL_THREADS; i++) {
        pthread_create(&pool_threads[i], NULL, use_resource_pool, (void *)i);
    }
    for (int i = 0; i < POOL_THREADS; i++) {
        pthread_join(pool_threads[i], NULL);
    }
    sem_destroy(&pool_sem);

    printf("\nNotice: at most %d threads were ever 'active' at once, even though\n", POOL_PERMITS);
    printf("%d threads wanted in. That's what a mutex (limit=1) CAN'T do directly.\n", POOL_THREADS);

    return 0;
}
