/* Copyright (c) 2026 bhgv
 * EN: Keep forty threads locked while the independent native diagnostic sampler runs.
 * RU: Удерживать сорок потоков на блокировке во время работы независимого сборщика.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* POSIX barrier and Linux real-time signal used by the sampler. */
#endif
#include "../../common/debug/ide_native_report.h"
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

#define OWNERS 40U /* Exceeds the capacity of an ordinary pipe of copied stack packets. */
static pthread_barrier_t ready; /* Main and all workers reach this before external sampling. */
static pthread_mutex_t gate = PTHREAD_MUTEX_INITIALIZER; /* Held until test termination. */


/* EN: Block on the gate. The first owner also deliberately masks the sampling signal.
 * RU: Заблокироваться на gate. Первый владелец дополнительно блокирует сигнал сборщика. */
static void *blocked(void *skip)
{
    if (skip)
    {
        sigset_t mask;
        sigemptyset(&mask);
        sigaddset(&mask, SIGRTMAX);
        pthread_sigmask(SIG_BLOCK, &mask, NULL);
    }
    pthread_barrier_wait(&ready);
    pthread_mutex_lock(&gate);
    pthread_mutex_unlock(&gate);
    return NULL;
}


/* EN: Keep real waiters alive and announce that their masks and stacks are ready.
 * RU: Удерживать реальные ожидающие потоки и сообщить о готовых масках и стеках. */
int main(void)
{
    unsigned i;
    ide_native_report_start("Snapshot probe", "native-test.txt", "threads-test.txt");
    pthread_mutex_lock(&gate);
    if (pthread_barrier_init(&ready, NULL, OWNERS + 1U))
    {
        return 2;
    }
    for (i = 0; i < OWNERS; ++i)
    {
        pthread_t owner;
        if (pthread_create(&owner, NULL, blocked, i == 0 ? &gate : NULL))
        {
            return 2;
        }
    }
    pthread_barrier_wait(&ready);
    puts("ready");
    fflush(stdout);
    for (;;)
    {
        pause();
    }
}
