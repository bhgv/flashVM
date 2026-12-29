/* Copyright (c) 2026 bhgv
 * EN: Join transport readiness and native SDL input at one blocking window wait.
 * RU: Объединить готовность транспорта и ввод SDL в одном ожидании окна.
 */
#ifdef FVM_STYXRPC_WINDOW


/* EN: Wake the SDL owner when the mux receives data or native workers signal it.
 * RU: Будить поток SDL при данных mux или сигнале рабочего потока. */
static void *forward_wake(void *state)
{
    ViewWake *wake = state;
    unsigned generation = 0;
    while (!__atomic_load_n(&wake->stop, __ATOMIC_ACQUIRE))
    {
        int ready = phybidirwaitchange(wake->mux, wake->lane_id, &generation);
        if (__atomic_load_n(&wake->stop, __ATOMIC_ACQUIRE))
        {
            break;
        }
        if (!__atomic_exchange_n(&wake->queued, 1, __ATOMIC_ACQ_REL))
        {
            SDL_Event event = {0};
            event.type = wake->event;
            if (SDL_PushEvent(&event) != 1)
            {
                __atomic_store_n(&wake->queued, 0, __ATOMIC_RELEASE);
            }
        }
        if (!ready)
        {
            __atomic_store_n(&wake->stop, 1, __ATOMIC_RELEASE);
            break;
        }
    }
    return NULL;
}

/* EN: Stop the observer before SDL teardown or releasing its transport.
 * RU: Остановить наблюдателя перед закрытием SDL или освобождением транспорта. */
static void stop_wake(ViewWake *wake)
{
    if (wake->running)
    {
        __atomic_store_n(&wake->stop, 1, __ATOMIC_RELEASE);
        phywake(wake->lane);
        pthread_join(wake->thread, NULL);
        SDL_FlushEvent(wake->event);
        wake->running = 0;
        wake->queued = 0;
        wake->stop = 0;
    }
}

#endif


/* EN/RU: See player_view.h. / См. player_view.h. */
void fvm_paired_view_watch(FVM_PairedView *view, PhyBidir *mux, unsigned lane_id, RemotePhy *lane)
{
#ifdef FVM_STYXRPC_WINDOW
    if (view)
    {
        stop_wake(&view->wake);
        view->wake.mux = mux;
        view->wake.lane = lane;
        view->wake.lane_id = lane_id;
    }
#else
    (void)view;
    (void)mux;
    (void)lane_id;
    (void)lane;
#endif
}

/* EN/RU: See player_view.h. / См. player_view.h. */
int fvm_paired_view_wait(FVM_PairedView *view, int wait_ms)
{
#ifdef FVM_STYXRPC_WINDOW
    if (view && view->window)
    {
        int woke, open;
#ifdef FVM_STYXRPC_ASYNC_RASTER
        fvm_desktop_window_preview_hover(view->window, view->stage_movie_preview);
#endif
        open = fvm_desktop_window_wait(view->window, wait_ms, view->wake.event, &woke);
        if (woke)
        {
            __atomic_store_n(&view->wake.queued, 0, __ATOMIC_RELEASE);
        }
        if (__atomic_load_n(&view->wake.stop, __ATOMIC_ACQUIRE) ||
            fvm_desktop_window_status(view->window) != FVM_OK)
        {
            return -1;
        }
        return open;
    }
#else
    (void)view;
    (void)wait_ms;
#endif
    return 2;
}


/* [GC:] EN/RU: See player_view.h. / См. player_view.h. */
int fvm_paired_view_busy(const FVM_PairedView *view)
{
#ifdef FVM_STYXRPC_WINDOW
    if (view && view->window)
    {
#ifdef FVM_STYXRPC_ASYNC_RASTER
        if (view->raster_pending || view->drag_pending || view->drag_event_pending)
        {
            return 1;
        }
#endif
        return fvm_desktop_window_has_input(view->window) ||
            SDL_HasEvents(SDL_KEYDOWN, SDL_MOUSEWHEEL) || SDL_HasEvents(SDL_FINGERDOWN, SDL_FINGERMOTION);
    }
#else
    (void)view;
#endif
    return 0;
}
