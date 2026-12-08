/* Copyright (c) 2026 bhgv
 * EN: Forward the two clock commands to the exact player owned by the mounted target.
 * RU: Передать две команды тактирования точному плееру подключённой цели.
 */
#define _POSIX_C_SOURCE 200809L /* Monotonic deadline on the native transport. */
#include "debug_display.h"
#include "../../native/client/client.h"
#include "styxrpc/vfs_client.h"
#include <pthread.h>
#include <time.h>

static struct StyxClient *display; /* Borrowed between mounted startup and debugger shutdown. */
static pthread_mutex_t display_lock = PTHREAD_MUTEX_INITIALIZER; /* Protects the selector and acquiring a client pin. */


/* EN/RU: See debug_display.h. / См. debug_display.h. */
void dvm_debug_display_set(struct StyxClient *client)
{
    pthread_mutex_lock(&display_lock);
    display = client;
    pthread_mutex_unlock(&display_lock);
}


/* EN/RU: See debug_display.h. / См. debug_display.h. */
int dvm_debug_display_ready(void)
{
    pthread_mutex_lock(&display_lock);
    int configured = display != NULL;
    pthread_mutex_unlock(&display_lock);
    return configured;
}


/* EN: Cancel a pending Styx operation when the caller's monotonic deadline expires.
 * RU: Отменить ожидание Styx по истечении монотонного срока вызывающего потока. */
static int expired(void *state)
{
    const struct timespec *deadline = state;
    struct timespec now;
    return clock_gettime(CLOCK_MONOTONIC, &now) || now.tv_sec > deadline->tv_sec ||
        (now.tv_sec == deadline->tv_sec && now.tv_nsec >= deadline->tv_nsec);
}


/* EN: Forward the fixed verb on the borrowed client with one deadline for all exchanges.
 * RU: Передать фиксированную команду клиенту с общим сроком ожидания для всех операций. */
static int send_clock(struct StyxClient *client, const char *verb)
{
    struct timespec deadline;
    if (clock_gettime(CLOCK_MONOTONIC, &deadline))
    {
        return 0;
    }
    ++deadline.tv_sec;
    StyxCancel *cancel = styxcancelcreatepoll(expired, &deadline);
    if (!cancel)
    {
        return 0;
    }
    /* EN: Ordinary asset readers hide control fids. Walk this explicit service by name.
     * RU: Чтение обычных файлов скрывает служебные fid. Открыть явно заданный узел. */
    StyxTransfer reply;
    StyxFid *file = styxclientwalkcancel(client, ".state", cancel, &reply);
    styxcancelfree(cancel);
    if (!file)
    {
        return 0;
    }
    int accepted = 0;
    cancel = styxcancelcreatepoll(expired, &deadline);
    if (cancel && styxclientopencancel(file, STYXRPC_FILE_WRITE, cancel, &reply))
    {
        styxcancelfree(cancel);
        cancel = styxcancelcreatepoll(expired, &deadline);
        if (cancel)
        {
            styxclientwritecancel(file, 0, verb, 5, cancel, &reply);
            accepted = reply.success && reply.confirmed && !reply.uncertain && reply.count == 5;
        }
    }
    styxclientclunklater(file);
    styxcancelfree(cancel);
    return accepted;
}


/* EN/RU: See debug_display.h. / См. debug_display.h. */
int dvm_debug_display_clock(int running)
{
    pthread_mutex_lock(&display_lock);
    struct StyxClient *client = display && styxclientretain(display) ? display : NULL;
    pthread_mutex_unlock(&display_lock);
    if (!client)
    {
        return 0;
    }
    int accepted = send_clock(client, running ? "start" : "pause");
    styxclientfree(client);
    return accepted;
}
