/* Copyright (c) 2027 bhgv
 * EN: Scope-bound, coalesced debugger notifications outside all guest heaps.
 * RU: События конкретного запуска отладчика вне гостевых куч.
 */
#include "debugger.h"
#include "vfs/cancel.h"
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>


/* EN: Own one scope until closed; waiters and cancellation taps pin the condition.
 * RU: Владеть областью до закрытия; ожидающие и подписки удерживают cond. */
typedef struct LocalEvent
{
    struct LocalEvent *next;      /* Registry link, protected by events_lock. */
    pthread_cond_t ready;         /* Wait only for this key or its cancellation. */
    char key[33];                 /* Private launch capability, not a pointer. */
    int64_t revision;             /* Positive, coalesced change generation. */
    unsigned references;         /* Registry, waiter and cancellation callback pins. */
    int closed;                  /* Sticky close, never reopened by a late notice. */
} LocalEvent;

static pthread_mutex_t events_lock = PTHREAD_MUTEX_INITIALIZER; /* Native-only short registry lock. */
static int events_stopping; /* Shutdown permanently closes admission. */
static LocalEvent *events;                                      /* Live launch scopes. */


/* EN: Accept only a terminated private 32-digit hexadecimal capability.
 * RU: Принимать только завершённый нулём закрытый ключ из 32 hex-цифр. */
static int valid_key(const char *key)
{
    return key && strspn(key, "0123456789abcdef") == 32 && key[32] == '\0';
}


/* EN: Find key while events_lock is held; returned record is borrowed.
 * RU: Найти key под events_lock; запись заимствуется. */
static LocalEvent *find(const char *key)
{
    LocalEvent *event;
    for (event = events; event && strcmp(event->key, key); event = event->next)
    {
    }
    return event;
}


/* EN: Drop one native pin under events_lock, destroying only the final closed record.
 * RU: Снять pin под events_lock; удалить последнюю закрытую запись. */
static void release_locked(LocalEvent *event)
{
    if (!--event->references)
    {
        pthread_cond_destroy(&event->ready);
        free(event);
    }
}


/* EN: Release a cancellation callback's pin after all admitted callbacks leave.
 * RU: Снять pin подписки отмены после выхода всех допущенных callback. */
static void release_callback(void *state)
{
    pthread_mutex_lock(&events_lock);
    release_locked(state);
    pthread_mutex_unlock(&events_lock);
}


/* EN: Wake only this pinned scope on cancellation; never access guest storage.
 * RU: Разбудить только закреплённую область при отмене; не читать память гостя. */
static void wake_callback(void *state)
{
    LocalEvent *event = state;
    pthread_mutex_lock(&events_lock);
    pthread_cond_broadcast(&event->ready);
    pthread_mutex_unlock(&events_lock);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
int dvm_debug_local_events_open(const char *key)
{
    if (!valid_key(key))
    {
        return 0;
    }
    LocalEvent *event = calloc(1, sizeof(*event));
    pthread_condattr_t attributes;
    if (!event)
    {
        return 0;
    }
    if (pthread_condattr_init(&attributes))
    {
        free(event);
        return 0;
    }
    int failed = pthread_condattr_setclock(&attributes, CLOCK_MONOTONIC) ||
        pthread_cond_init(&event->ready, &attributes);
    pthread_condattr_destroy(&attributes);
    if (failed)
    {
        free(event);
        return 0;
    }
    memcpy(event->key, key, sizeof(event->key));
    event->references = 1;
    event->revision = 1;
    pthread_mutex_lock(&events_lock);
    int admitted = !events_stopping && !find(key);
    if (admitted)
    {
        event->next = events;
        events = event;
    }
    else
    {
        release_locked(event);
    }
    pthread_mutex_unlock(&events_lock);
    return admitted;
}


/* EN/RU: See debugger.h. / См. debugger.h. */
int dvm_debug_local_events_available(const char *key)
{
    if (!valid_key(key))
    {
        return 0;
    }
    pthread_mutex_lock(&events_lock);
    LocalEvent *event = find(key);
    int available = event && !event->closed;
    pthread_mutex_unlock(&events_lock);
    return available;
}


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_local_events_notice(const char *key)
{
    if (!valid_key(key))
    {
        return;
    }
    pthread_mutex_lock(&events_lock);
    LocalEvent *event = find(key);
    if (event)
    {
        if (event->revision < INT64_MAX)
        {
            ++event->revision;
        }
        else
        {
            event->closed = 1;
        }
        pthread_cond_broadcast(&event->ready);
    }
    pthread_mutex_unlock(&events_lock);
}


/* EN: Consume the registry pin and wake existing readers; caller holds events_lock.
 * RU: Снять pin реестра и разбудить читателей; вызывается под events_lock. */
static void close_locked(LocalEvent **link)
{
    LocalEvent *event = *link;
    *link = event->next;
    event->closed = 1;
    pthread_cond_broadcast(&event->ready);
    release_locked(event);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_local_events_close(const char *key)
{
    if (!valid_key(key))
    {
        return;
    }
    pthread_mutex_lock(&events_lock);
    for (LocalEvent **link = &events; *link; link = &(*link)->next)
    {
        if (!strcmp((*link)->key, key))
        {
            close_locked(link);
            break;
        }
    }
    pthread_mutex_unlock(&events_lock);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_local_events_shutdown(void)
{
    pthread_mutex_lock(&events_lock);
    events_stopping = 1;
    while (events)
    {
        close_locked(&events);
    }
    pthread_mutex_unlock(&events_lock);
}


/* EN: Derive one monotonic deadline from a nonnegative millisecond limit.
 * RU: Получить один монотонный срок из неотрицательного числа миллисекунд. */
static int deadline_ms(struct timespec *deadline, int timeout)
{
    if (clock_gettime(CLOCK_MONOTONIC, deadline))
    {
        return 0;
    }
    deadline->tv_sec += timeout / 1000;
    deadline->tv_nsec += (timeout % 1000) * 1000000L;
    if (deadline->tv_nsec >= 1000000000L)
    {
        ++deadline->tv_sec;
        deadline->tv_nsec -= 1000000000L;
    }
    return 1;
}


/* EN/RU: See debugger.h. / См. debugger.h. */
int64_t dvm_debug_local_events_recv(const char *key, int64_t after, int timeout, DVM_Cancel *cancel)
{
    struct timespec deadline;
    if (!valid_key(key) || !cancel || after < 0 || timeout < -1 ||
        (timeout > 0 && !deadline_ms(&deadline, timeout)))
    {
        return 0;
    }
    pthread_mutex_lock(&events_lock);
    LocalEvent *event = find(key);
    if (!event || event->closed || after > event->revision || dvm_cancel_requested(cancel))
    {
        pthread_mutex_unlock(&events_lock);
        return 0;
    }
    /* Already ready or a one-shot check needs neither a pin nor a cancel tap. */
    if (event->revision != after || !timeout)
    {
        const int64_t result = event->revision != after ? event->revision : -1;
        pthread_mutex_unlock(&events_lock);
        return result;
    }
    event->references += 2; /* Caller and cancellation state, independent of registry. */
    pthread_mutex_unlock(&events_lock);

    DVM_CancelTap *tap = dvm_cancel_subscribe(cancel, wake_callback, event, release_callback);
    if (!tap)
    {
        pthread_mutex_lock(&events_lock);
        release_locked(event);
        release_locked(event);
        pthread_mutex_unlock(&events_lock);
        return 0;
    }
    int64_t result = 0;
    pthread_mutex_lock(&events_lock);
    while (!event->closed && !dvm_cancel_requested(cancel))
    {
        if (event->revision != after)
        {
            result = event->revision;
            break;
        }
        int status = timeout < 0 ? pthread_cond_wait(&event->ready, &events_lock) :
            pthread_cond_timedwait(&event->ready, &events_lock, &deadline);
        if (status)
        {
            /* Recheck the predicate under lock before reporting a timed-out wait. */
            if (status == ETIMEDOUT && !event->closed && !dvm_cancel_requested(cancel))
            {
                result = event->revision != after ? event->revision : -1;
            }
            break;
        }
    }
    pthread_mutex_unlock(&events_lock);
    dvm_cancel_unsubscribe(tap); /* A racing callback still owns its separate pin. */
    pthread_mutex_lock(&events_lock);
    release_locked(event);
    pthread_mutex_unlock(&events_lock);
    return result;
}
