/* Copyright (c) 2026 bhgv
 * EN: Snapshot tag counts and wait for bounded native mux admission.
 * RU: Снимок тегов и ограниченное ожидание допуска mux.
 */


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
