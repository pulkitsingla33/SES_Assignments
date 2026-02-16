#define _GNU_SOURCE
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <pthread.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS 20

static int buffers[2][BUFFER_SIZE];

static _Atomic int buffers_ready[2];

static int write_buf = 0;
static int read_buf = 0;

static int futex_wait(_Atomic int *addr, int expected) {
    return syscall(SYS_futex, addr, FUTEX_WAIT, expected, NULL, NULL, 0);
}

static int futex_wake(_Atomic int *addr) {
    return syscall(SYS_futex, addr, FUTEX_WAKE, 1, NULL, NULL, 0);
}

static void *producer(void *arg)
{
    int item_id = 0;

    while (item_id < NUM_ITEMS)
    {
        while(atomic_load(&buffers_ready[write_buf]) == 1)
            futex_wait(&buffers_ready[write_buf], 1); // Wait until the write buffer is not full

            printf("\nProducer writing to buffer %d\n", write_buf);

            for(int i = 0; i < BUFFER_SIZE; i++) {
                if (item_id >= NUM_ITEMS)
                    break;

                buffers[write_buf][i] = item_id++;
                printf("Produced: Item %d at position %d\n", item_id - 1, i);

                usleep(100000);
            }

            atomic_store(&buffers_ready[write_buf], 1); // Set the write buffer as ready
            futex_wake(&buffers_ready[write_buf]);  // Wake up the consumer

            write_buf = 1 - write_buf; // Switch the write buffer

            usleep(10000);
    }
}

static void *consumer(void *arg)
{
    int item_id = 0;

    while (item_id < NUM_ITEMS)
    {
        while(atomic_load(&buffers_ready[read_buf]) == 0)
            futex_wait(&buffers_ready[read_buf], 0); // Wait until the read buffer is not empty

        printf("\nConsumer reading from buffer %d\n", read_buf);

        for(int i = 0; i < BUFFER_SIZE; i++) {
            if (item_id >= NUM_ITEMS)
                break;

            printf("Consumed: Item %d at position %d\n", buffers[read_buf][i], i);
            item_id++;

            usleep(75000);
        }

        atomic_store(&buffers_ready[read_buf], 0); // Set the read buffer as not ready
        futex_wake(&buffers_ready[read_buf]);

        read_buf = 1 - read_buf; // Switch the read buffer

        usleep(10000);
    }
}

int main() {
    atomic_init(&buffers_ready[0], 0);
    atomic_init(&buffers_ready[1], 0);

    pthread_t producer_thread, consumer_thread;
    pthread_create(&producer_thread, NULL, producer, NULL);
    pthread_create(&consumer_thread, NULL, consumer, NULL);

    pthread_join(producer_thread, NULL);
    pthread_join(consumer_thread, NULL);

    printf("\nDone\n");

    return 0;
}