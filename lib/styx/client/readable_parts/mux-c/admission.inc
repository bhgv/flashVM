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


/* EN: Find a free tag under the mux lock. If wait is set, deadline bounds
 * the admission. Sample the caller's cancel hook outside the lock and return
 * mux->limit on refusal. The caller owns the pending frame while waiting.
 * RU: Найти свободный тег под замком mux. При wait допуск ограничен deadline.
 * Колбэк отмены cancel опрашивается вне замка. При отказе вернуть mux->limit.
 * В ожидании кадром владеет вызывающий. */
static unsigned admission_slot(StyxMux *mux, StyxCancel *cancel, int wait, double deadline)
{
    for (;;)
    {
        unsigned index = 0;
        while (index < mux->limit && mux->slots[index])
        {
            index++;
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
