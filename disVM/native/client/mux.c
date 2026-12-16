/* Copyright (c) 2026 bhgv
 * EN: Bounded multiplex admission, native wakeup and nonwaiting owner retirement.
 * RU: Bounded multiplex admission, native wakeup и nonwaiting owner retirement.
 */
#include "mux_internal.h"
#include <errno.h>
#include <time.h>


/* EN/RU: See mux_internal.h; cleanup owns descriptors, buffers and native locks.
 * См. mux_internal.h; cleanup владеет descriptors, buffers и locks. */
void styxmuxdestroy(StyxMux *mux)
{
    phyfree(mux->phy);
    free(mux->beat.wire);
    free(mux->recv);
    free(mux->decode);
    free(mux->slots);
    styxlifedrop(mux->life);
    pthread_cond_destroy(&mux->ended);
    pthread_mutex_destroy(&mux->lock);
    free(mux);
}


/* EN/RU: See mux.h; a full pipe already represents pending native work.
 * См. mux.h; full pipe уже означает pending native work. */
void styxmuxwake(StyxMux *mux)
{
    phywake(mux->phy);
}


/* EN/RU: See mux_internal.h; remove before waking so caller cannot free live table storage.
 * См. mux_internal.h; убрать до wake, чтобы caller не освободил live table storage. */
void styxmuxfinish(StyxMux *mux, StyxFlight *flight)
{
    mux->slots[flight->slot] = NULL;
    if (mux->admission_waiters)
    {
        pthread_cond_broadcast(&mux->ended);
    }
    if (mux->sending == flight)
    {
        mux->sending = NULL;
    }
    if (!flight->original)
    {
        flight->answer.status = -1;
        flight->answer.cancelled = flight->flushing;
    }
    flight->done = 1;
    pthread_cond_signal(&flight->condition);
}


/* EN/RU: See mux_internal.h; acknowledged effects remain acknowledged even if flush fails.
 * См. mux_internal.h; known acknowledgement сохраняется даже при отказе flush. */
void styxmuxbroken(StyxMux *mux)
{
    if (!mux->terminal)
    {
        mux->terminal = mux->stopping ? (mux->localstop ? STYX_LINK_CLOSED : 0) : STYX_LINK_FAILED;
    }
    mux->failed = 1;
    for (unsigned i = 0; i < mux->limit; i++)
    {
        if (mux->slots[i])
        {
            styxmuxfinish(mux, mux->slots[i]);
        }
    }
}


/* EN/RU: See mux.h; native engine methods never acquire a caller's Client lock.
 * См. mux.h; engine methods не захватывают caller Client lock. */
void styxmuxfail(StyxMux *mux)
{
    pthread_mutex_lock(&mux->lock);
    styxmuxbroken(mux);
    styxmuxwake(mux);
    pthread_mutex_unlock(&mux->lock);
}


/* EN/RU: Local terminal-state snapshot, no protocol or transport probing.
 * Local terminal-state snapshot без protocol/transport probing. */
int styxmuxalive(StyxMux *mux)
{
    pthread_mutex_lock(&mux->lock);
    int alive = !mux->failed && !mux->stopping;
    pthread_mutex_unlock(&mux->lock);
    return alive;
}


/* EN/RU: See mux.h. / См. mux.h. */
void styxmuxtagcounts(StyxMux *mux, unsigned *occupied, unsigned *capacity)
{
    pthread_mutex_lock(&mux->lock);
    *occupied = 0;
    *capacity = mux->limit;
    for (unsigned i = 0; i < mux->limit; i++)
    {
        *occupied += mux->slots[i] != NULL;
    }
    pthread_mutex_unlock(&mux->lock);
}


/* EN: Find a free tag under the mux lock, reserving normal RPC capacity for watched
 * requests. If wait is set, deadline bounds admission. Poll the borrowed cancel
 * hook outside the lock and return mux->limit on refusal.
 * RU: Найти свободный тег под замком mux, оставив место для обычных RPC при watch.
 * При wait допуск ограничен deadline. Заимствованный колбэк cancel опрашивается
 * вне замка. При отказе вернуть mux->limit. */
static unsigned admission_slot(StyxMux *mux, StyxCancel *cancel, int wait, double deadline, int watching)
{
    for (;;)
    {
        unsigned index = mux->limit;
        unsigned watches = 0;
        for (unsigned i = 0; i < mux->limit; i++)
        {
            if (mux->slots[i])
            {
                watches += mux->slots[i]->watching != 0;
            }
            else if (index == mux->limit)
            {
                index = i;
            }
        }
        if (watching && watches >= mux->limit - 1)
        {
            index = mux->limit;
        }
        if (mux->failed || mux->stopping || (wait && (styxcancelled(cancel) || styxmuxtime() >= deadline)))
        {
            return mux->limit;
        }
        if (!wait || index < mux->limit)
        {
            return index;
        }
        struct timespec poll;
        if (clock_gettime(CLOCK_REALTIME, &poll))
        {
            return mux->limit;
        }
        /* A token waiting for its first tag is not yet bound to the mux. */
        poll.tv_nsec += 5 * 1000 * 1000;
        if (poll.tv_nsec >= 1000 * 1000 * 1000)
        {
            poll.tv_sec++;
            poll.tv_nsec -= 1000 * 1000 * 1000;
        }
        mux->admission_waiters++;
        pthread_cond_timedwait(&mux->ended, &mux->lock, &poll);
        mux->admission_waiters--;
        if (styxcancelpolling(cancel))
        {
            pthread_mutex_unlock(&mux->lock);
            styxcancelpoll(cancel);
            pthread_mutex_lock(&mux->lock);
        }
    }
}


/* EN/RU: See mux.h; reject quota/OOM/token reuse before effects. Watched requests reserve
 * no more than limit-1 slots, retaining ordinary RPC capacity. Request bytes are copied.
 * См. mux.h; refusal до effects; watching занимает максимум limit-1 slots, bytes copied. */
StyxFlight *styxmuxsubmit(StyxMux *mux, const void *bytes, unsigned length, unsigned bound, StyxCancel *cancel, int watching)
{
    pthread_mutex_lock(&mux->lock);
    if (length < 7 || length > bound || bound > mux->capacity)
    {
        pthread_mutex_unlock(&mux->lock);
        return NULL;
    }
    unsigned type = ((const uchar *)bytes)[4];
    if (watching && (mux->limit < 2 || (type != Tread && (type != Tclunk || !cancel))))
    {
        pthread_mutex_unlock(&mux->lock);
        return NULL;
    }
    int wait = type == Tclunk || (!watching && styxcancelwaits(cancel));
    const double deadline = styxmuxtime() + mux->timeout;
    unsigned index = admission_slot(mux, cancel, wait, deadline, watching);
    if (index == mux->limit)
    {
        pthread_mutex_unlock(&mux->lock);
        return NULL;
    }
    StyxFlight *flight = calloc(1, sizeof(*flight));
    if (!flight)
    {
        pthread_mutex_unlock(&mux->lock);
        return NULL;
    }
    flight->request = malloc(length);
    flight->answer.bytes = malloc(bound);
    if (!flight->request || !flight->answer.bytes || pthread_cond_init(&flight->condition, NULL))
    {
        free(flight->request);
        free(flight->answer.bytes);
        free(flight);
        pthread_mutex_unlock(&mux->lock);
        return NULL;
    }
    memcpy(flight->request, bytes, length);
    PBIT16(flight->request + 5, ((const uchar *)bytes)[4] == Tversion ? NOTAG : index + 1);
    size_t encoded = 0;
    if (mux->walk_tag)
    {
        flight->wire = walk_packet_write(WALK_PACKET_REQUEST, mux->walk_tag, NULL,
            flight->request, length, &encoded);
        if (!flight->wire)
        {
            pthread_cond_destroy(&flight->condition);
            free(flight->request);
            free(flight->answer.bytes);
            free(flight);
            pthread_mutex_unlock(&mux->lock);
            return NULL;
        }
    }
    if (!styxcancelbind(cancel, mux))
    {
        pthread_cond_destroy(&flight->condition);
        free(flight->wire);
        free(flight->request);
        free(flight->answer.bytes);
        free(flight);
        pthread_mutex_unlock(&mux->lock);
        return NULL;
    }
    flight->watching = watching;
    flight->cancel = cancel;
    flight->mux = mux;
    flight->slot = index;
    flight->tag = ((const uchar *)bytes)[4] == Tversion ? NOTAG : index+1;
    flight->flush = mux->limit+index+1;
    flight->bound = bound;
    flight->length = mux->walk_tag ? (unsigned)encoded : length;
    memcpy(flight->request, bytes, length);
    PBIT16(flight->request+5, flight->tag);
    flight->deadline = styxmuxtime()+mux->timeout;
    mux->slots[index] = flight;
    styxmuxwake(mux);
    pthread_mutex_unlock(&mux->lock);
    return flight;
}


#define STYX_STOP_POLL_NS 10000000L /* Maximum nominal interval between caller stop checks. */


/* EN: Wait once on flight with its mux locked. Release that lock during the
 * optional stop hook and regain it before returning to collection.
 * RU: Один раз ждать flight под замком мультиплексора. Освободить замок
 * на время проверки отмены и восстановить его перед возвратом к ожиданию. */
static void wait_for_reply(StyxFlight *flight)
{
    StyxMux *mux = flight->mux;
    struct timespec check;
    if (!styxcancelpolling(flight->cancel) || clock_gettime(CLOCK_REALTIME, &check))
    {
        pthread_cond_wait(&flight->condition, &mux->lock);
        return;
    }
    check.tv_nsec += STYX_STOP_POLL_NS;
    if (check.tv_nsec >= 1000000000L)
    {
        check.tv_nsec -= 1000000000L;
        ++check.tv_sec;
    }
    if (pthread_cond_timedwait(&flight->condition, &mux->lock, &check) == ETIMEDOUT && !flight->done)
    {
        pthread_mutex_unlock(&mux->lock);
        styxcancelpoll(flight->cancel);
        pthread_mutex_lock(&mux->lock);
    }
}


/* EN/RU: Wait/collect only on native caller; detach token before engine owner can retire.
 * Wait/collect только native caller; detach token до engine owner retirement. */
StyxAnswer styxmuxcollect(StyxFlight *flight)
{
    StyxMux *mux = flight->mux;
    pthread_mutex_lock(&mux->lock);
    while (!flight->done)
    {
        wait_for_reply(flight);
    }
    StyxAnswer answer = flight->answer;
    pthread_mutex_unlock(&mux->lock);
    styxcancelunbind(flight->cancel);
    pthread_cond_destroy(&flight->condition);
    free(flight->wire);
    free(flight->flushwire);
    free(flight->request);
    free(flight);
    return answer;
}


/* EN/RU: See mux.h; explicit native shutdown can wait, final provider destruction cannot.
 * См. mux.h; explicit native shutdown может ждать, final provider destruction — нет. */
void styxmuxshutdown(StyxMux *mux)
{
    pthread_mutex_lock(&mux->lock);
    mux->localstop = 1;
    mux->stopping = 1;
    styxmuxwake(mux);
    while (!mux->finished)
    {
        pthread_cond_wait(&mux->ended, &mux->lock);
    }
    pthread_mutex_unlock(&mux->lock);
}


/* EN/RU: See mux.h; worker owns its remaining reference and eventually destroys the engine.
 * См. mux.h; worker владеет оставшейся ссылкой и завершает engine. */
void styxmuxfree(StyxMux *mux)
{
    pthread_mutex_lock(&mux->lock);
    mux->stopping = 1;
    styxmuxwake(mux);
    int last = --mux->references == 0;
    pthread_mutex_unlock(&mux->lock);
    if (last)
    {
        styxmuxdestroy(mux);
    }
}


/* EN/RU: See mux.h; admit only connected reliable ordered byte streams, with one native owner.
 * См. mux.h; только connected reliable ordered streams, один native owner. */
StyxMux *styxmuxcreatewalkphy(RemotePhy *phy, unsigned capacity, unsigned timeout, unsigned limit, unsigned long tag)
{
    PhyInfo info;
    if (!phyinfo(phy, &info) || !info.connected ||
        (info.capabilities & (PHY_STREAM|PHY_ORDERED|PHY_RELIABLE)) != (PHY_STREAM|PHY_ORDERED|PHY_RELIABLE) ||
        capacity < STYX_MIN_MSIZE || capacity > STYX_MAX_MSIZE || (tag && capacity > STYX_WALK_MSIZE_MAX) ||
        !timeout || timeout > 120000 || !limit || limit > 128)
    {
        phyfree(phy);
        return NULL;
    }
    StyxMux *mux = calloc(1, sizeof(*mux));
    if (!mux)
    {
        phyfree(phy);
        return NULL;
    }
    if (pthread_mutex_init(&mux->lock, NULL))
    {
        free(mux);
        phyfree(phy);
        return NULL;
    }
    if (pthread_cond_init(&mux->ended, NULL))
    {
        pthread_mutex_destroy(&mux->lock);
        free(mux);
        phyfree(phy);
        return NULL;
    }
    mux->phy = phy;
    mux->walk_tag = tag;
    mux->wire_capacity = capacity + (tag ? 128U : 0U);
    mux->capacity = capacity;
    mux->timeout = timeout;
    mux->limit = limit;
    mux->references = 2;
    mux->want = 4;
    mux->recv = malloc(mux->wire_capacity);
    mux->decode = malloc(capacity);
    mux->slots = calloc(limit, sizeof(*mux->slots));
    mux->life = styxlifecreate();
    pthread_t thread;
    pthread_attr_t attributes;
    int initialized = pthread_attr_init(&attributes) == 0;
    int good = initialized && !pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
    if (!mux->recv || !mux->decode || !mux->slots || !mux->life || !good || pthread_create(&thread, &attributes, styxmuxrun, mux))
    {
        if (initialized)
        {
            pthread_attr_destroy(&attributes);
        }
        styxmuxdestroy(mux);
        return NULL;
    }
    pthread_attr_destroy(&attributes);
    return mux;
}


/* EN: Set the mux buffer bound to the agreed size during session construction.
 * The owner has retired the version request and has yet to attach.
 * RU: Установить согласованный предел буферов при открытии сессии.
 * Владелец уже завершил обмен версией и ещё не выполнил attach. */
int styxmuxresize(StyxMux *mux, unsigned capacity)
{
    unsigned wire = capacity + (mux->walk_tag ? 128U : 0U);
    uchar *recv = malloc(wire);
    uchar *decode = malloc(capacity);
    pthread_mutex_lock(&mux->lock);
    int ok = recv && decode && !mux->failed && !mux->stopping && !mux->used;
    if (ok)
    {
        free(mux->recv);
        free(mux->decode);
        mux->recv = recv;
        mux->decode = decode;
        mux->wire_capacity = wire;
        mux->capacity = capacity;
    }
    pthread_mutex_unlock(&mux->lock);
    if (!ok)
    {
        free(recv);
        free(decode);
    }
    return ok;
}


/* EN/RU: See mux.h; caller retains engine owner through any source retain.
 * См. mux.h; caller удерживает engine owner во время source retain. */
StyxLife *styxmuxlife(StyxMux *mux)
{
    return mux->life;
}


/* EN/RU: See mux.h; native state snapshot only, no wire request/admission reservation.
 * См. mux.h; только native snapshot без wire request/reservation. */
int styxmuxwatchable(StyxMux *mux)
{
    pthread_mutex_lock(&mux->lock);
    int valid = !mux->failed && !mux->stopping && mux->limit >= 2;
    pthread_mutex_unlock(&mux->lock);
    return valid;
}


/* EN/RU: See mux.h; ordinary construction retains the exact raw 9P framing and allocation bounds.
 * См. mux.h; ordinary constructor сохраняет raw 9P framing и allocation bounds.
 */
StyxMux *styxmuxcreatephy(RemotePhy *phy, unsigned capacity, unsigned timeout, unsigned limit)
{
    return styxmuxcreatewalkphy(phy, capacity, timeout, limit, 0);
}
