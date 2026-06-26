/*
 * Practical Session 4: Shared Memory Programming
 * CSC 308 - Operating Systems | Week 6
 *
 * Objective: Implement inter-process communication using shared memory.
 *
 * Steps:
 *   1. shmget()  -> create a shared memory segment
 *   2. shmat()   -> attach it in parent AND child
 *   3. Write from one process, read from another
 *   4. Use semaphores (named POSIX semaphores) to synchronize access
 *   5. shmdt() + shmctl(IPC_RMID) to clean up
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <fcntl.h>

#define SHM_SIZE 1024
#define SEM_PARENT_TURN "/sem_parent_turn"
#define SEM_CHILD_TURN  "/sem_child_turn"

int main() {
    /* Clean up any leftover named semaphores from a previous crashed run */
    sem_unlink(SEM_PARENT_TURN);
    sem_unlink(SEM_CHILD_TURN);

    /* Step 1: create the shared memory segment */
    int shmid = shmget(IPC_PRIVATE, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget failed");
        exit(1);
    }
    printf("Parent: created shared memory segment, id = %d\n", shmid);
    fflush(stdout); /* IMPORTANT: flush before fork(), otherwise the buffered
                        text above gets copied into the child too and prints twice */

    /* Named semaphores so both parent and (forked) child can see them.
       parent_turn starts at 1 (parent goes first), child_turn starts at 0. */
    sem_t *parent_turn = sem_open(SEM_PARENT_TURN, O_CREAT, 0666, 1);
    sem_t *child_turn  = sem_open(SEM_CHILD_TURN,  O_CREAT, 0666, 0);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        exit(1);
    }

    if (pid == 0) {
        /* ---------------- CHILD: the reader ---------------- */
        char *shm_ptr = (char *)shmat(shmid, NULL, 0);  /* Step 2: attach */
        if (shm_ptr == (void *) -1) {
            perror("child shmat failed");
            exit(1);
        }

        sem_wait(child_turn);  /* wait until parent has written */
        printf("Child : read from shared memory -> \"%s\"\n", shm_ptr);

        /* Child writes a reply back into the same segment */
        strcpy(shm_ptr, "Hello Parent, message received loud and clear!");
        printf("Child : wrote reply into shared memory\n");

        sem_post(parent_turn);  /* signal parent it's safe to read */

        shmdt(shm_ptr);  /* detach (cleanup of segment itself is parent's job) */
        exit(0);

    } else {
        /* ---------------- PARENT: the writer, then reader ---------------- */
        char *shm_ptr = (char *)shmat(shmid, NULL, 0);  /* Step 2: attach */
        if (shm_ptr == (void *) -1) {
            perror("parent shmat failed");
            exit(1);
        }

        sem_wait(parent_turn);  /* take our turn (starts available) */
        strcpy(shm_ptr, "Hello Child, this came from the parent process.");
        printf("Parent: wrote message into shared memory\n");

        sem_post(child_turn);  /* signal child it's safe to read */

        wait(NULL);  /* wait for child to finish */

        sem_wait(parent_turn);  /* wait until child has written its reply */
        printf("Parent: read from shared memory -> \"%s\"\n", shm_ptr);

        /* Step 5: clean up */
        shmdt(shm_ptr);                 /* detach */
        shmctl(shmid, IPC_RMID, NULL);  /* mark segment for removal */
        printf("Parent: detached and removed shared memory segment\n");

        sem_close(parent_turn);
        sem_close(child_turn);
        sem_unlink(SEM_PARENT_TURN);
        sem_unlink(SEM_CHILD_TURN);
    }

    return 0;
}
