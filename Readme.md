# CSC 308 — Operating Systems, Week 6 Lab

Practical Sessions 1–4: Mutex Locks, Producer-Consumer, Semaphores, Shared Memory

All four programs are tested and compile cleanly on Linux with gcc.

## How to compile and run

### Session 1: Mutex Lock Demonstration

```bash
gcc -o session1_mutex session1_mutex.c -lpthread

./session1_mutex          # WITHOUT mutex -> watch the counter come out wrong
./session1_mutex mutex    # WITH mutex    -> always correct
```

Run the "without mutex" version several times — you'll get a different
(usually too-low) final number each time. That's the race condition the
slide is asking you to observe.

### Session 2: Producer-Consumer Simulation

```bash
gcc -o session2_producer_consumer session2_producer_consumer.c -lpthread
./session2_producer_consumer
```

Watch the printed slot numbers — the producer is slightly faster than the
consumer, so you'll see the buffer fill up before draining again.

### Session 3: Semaphore Implementation in C

```bash
gcc -o session3_semaphore_compare session3_semaphore_compare.c -lpthread
./session3_semaphore_compare
```

Part A times mutex vs. binary semaphore on the same task.
Part B shows a counting semaphore letting exactly 3 threads in at once
out of 6 that want in — something a plain mutex (limit of 1) can't do.

### Session 4: Shared Memory Programming

```bash
gcc -o session4_shared_memory session4_shared_memory.c -lpthread -lrt
./session4_shared_memory
```

Parent and child take turns reading/writing the same memory segment.
After it finishes, check `ipcs -m` — the segment should be gone (cleaned
up), confirming shmctl(IPC_RMID) worked.

## Files

- `session1_mutex.c`
- `session2_producer_consumer.c`
- `session3_semaphore_compare.c`
- `session4_shared_memory.c`
