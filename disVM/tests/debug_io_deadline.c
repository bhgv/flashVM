/* Copyright (c) 2027 bhgv
 * EN: Real descriptor readiness, fragmented frames and sticky stop events.
 * RU: Реальная готовность дескрипторов, фрагменты кадра и остановка.
 */
#define _POSIX_C_SOURCE 200809L
#include "debugger/io_deadline.h"
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "debug transport deadline line %d: %s\n", __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

enum { fragments = 16 };

typedef struct Feed
{
    int data;
    int acknowledge;
} Feed;


/* EN: One fragment at a time; acknowledgment ensures no coalesced reads.
 * RU: По одному фрагменту; подтверждение исключает объединённое чтение. */
static void *feed(void *opaque)
{
    Feed *sender = opaque;
    char byte;
    for (int i = 0; i < fragments; ++i)
    {
        byte = (char)i;
        CHECK(write(sender->data, &byte, 1) == 1);
        CHECK(read(sender->acknowledge, &byte, 1) == 1);
    }
    return NULL;
}


static double elapsed_ms(const struct timespec *start, const struct timespec *end)
{
    return (end->tv_sec - start->tv_sec) * 1000.0 +
           (end->tv_nsec - start->tv_nsec) / 1000000.0;
}


int main(void)
{
    int data[2], acknowledge[2], stop[2], output[2];
    CHECK(!pipe(data) && !pipe(acknowledge) && !pipe(stop) && !pipe(output));
    CHECK(!fcntl(output[1], F_SETFL, O_NONBLOCK));
    Feed sender = {data[1], acknowledge[0]};
    pthread_t writer;
    CHECK(!pthread_create(&writer, NULL, feed, &sender));
    struct timespec start, deadline, end;
    CHECK(!clock_gettime(CLOCK_MONOTONIC, &start));
    CHECK(dvm_debug_io_begin(&deadline));
    for (int i = 0; i < fragments; ++i)
    {
        char byte;
        CHECK(dvm_debug_io_wait(data[0], POLLIN, stop[0], &deadline));
        CHECK(read(data[0], &byte, 1) == 1 && byte == i);
        CHECK(write(acknowledge[1], &byte, 1) == 1);
    }
    CHECK(!pthread_join(writer, NULL));
    /* The same deadline remains in effect, even after 16 separate reads. */
    CHECK(!dvm_debug_io_wait(data[0], POLLIN, stop[0], &deadline));
    CHECK(!clock_gettime(CLOCK_MONOTONIC, &end));
    CHECK(elapsed_ms(&start, &end) >= DVM_DEBUG_IO_LIMIT_MS - 2);

    /* A blocked nonblocking reply waits on readiness or shutdown, not ticks. */
    char fill[4096] = {0};
    while (write(output[1], fill, sizeof(fill)) > 0)
    {
    }
    CHECK(errno == EAGAIN || errno == EWOULDBLOCK);
    CHECK(dvm_debug_io_begin(&deadline));
    CHECK(!dvm_debug_io_wait(output[1], POLLOUT, stop[0], &deadline));
    CHECK(read(output[0], fill, sizeof(fill)) == sizeof(fill));
    CHECK(dvm_debug_io_begin(&deadline));
    CHECK(dvm_debug_io_wait(output[1], POLLOUT, stop[0], &deadline));
    CHECK(write(output[1], fill, sizeof(fill)) == sizeof(fill));

    /* Stop is sticky and takes precedence over available data. */
    CHECK(write(stop[1], "s", 1) == 1 && write(data[1], "d", 1) == 1);
    CHECK(dvm_debug_io_begin(&deadline));
    CHECK(!dvm_debug_io_wait(data[0], POLLIN, stop[0], &deadline));
    CHECK(!dvm_debug_io_wait(output[1], POLLOUT, stop[0], &deadline));
    for (int i = 0; i < 2; ++i)
    {
        close(data[i]); close(acknowledge[i]); close(stop[i]); close(output[i]);
    }
    puts("PASS debugger frame readiness: 16 fragments, one deadline, blocked reply and stop");
    return EXIT_SUCCESS;
}
