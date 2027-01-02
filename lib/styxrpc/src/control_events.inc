/* Copyright (c) 2027 bhgv
 * EN: Native coalesced event reads without periodic status queries.
 * RU: Нативное ожидание объединённых изменений без периодического опроса.
 */


/* EN/RU: See control.h. / См. control.h. */
int styxrpc_control_enable_events(StyxRpcControl *control, StyxRpcServer *server)
{
    if (!control || !server || control->events_wake)
    {
        return 0;
    }
    control->events_wake = styxrpc_server_pin_wake(server);
    control->event_revision = 1;
    control->movie_event_revision = 1;
    return control->events_wake != NULL;
}


/* EN/RU: See control.h. / См. control.h. */
void styxrpc_control_notice(StyxRpcControl *control)
{
    if (control && control->events_wake)
    {
        __atomic_add_fetch(&control->event_revision, 1, __ATOMIC_RELEASE);
        styxphywake(control->events_wake);
    }
}


/* EN/RU: See control.h. / См. control.h. */
int styxrpc_control_movie_watched(const StyxRpcControl *control)
{
    return control && __atomic_load_n(&control->movie_readers, __ATOMIC_ACQUIRE) != 0;
}


/* EN/RU: See control.h. / См. control.h. */
void styxrpc_control_movie_notice(StyxRpcControl *control)
{
    if (control && control->events_wake && styxrpc_control_movie_watched(control))
    {
        __atomic_add_fetch(&control->movie_event_revision, 1, __ATOMIC_RELEASE);
        styxphywake(control->events_wake);
    }
}


/* EN: Acquire the independent revision chosen by the open event fid.
 * RU: Получить независимую ревизию, выбранную открытым fid событий. */
static unsigned long event_revision(const ControlFile *file)
{
    return __atomic_load_n(file->id == CONTROL_MOVIE_EVENTS ? &file->control->movie_event_revision :
        &file->control->event_revision, __ATOMIC_ACQUIRE);
}


/* EN: Release the exact read on reply, flush, clunk or disconnect.
 * RU: Снять конкретное ожидание при ответе, flush, clunk или обрыве. */
static void release_event(void *cookie)
{
    ControlFile *file = cookie;
    styxreadfree(file->waiting);
    file->waiting = NULL;
}


/* EN/RU: See control_events_internal.h. / См. control_events_internal.h. */
char *styxrpc_control_events_read(Styxserver *wire, void *cookie, uint64_t offset, char *bytes, ulong *count)
{
    ControlFile *file = cookie;
    if (!file || (file->id != CONTROL_EVENTS && file->id != CONTROL_MOVIE_EVENTS) || file->waiting || offset != file->event_offset ||
        offset >= STYXRPC_VFS_OFFSET_MAX)
    {
        return Ebadarg;
    }
    if (!*count)
    {
        return nil;
    }
    unsigned long revision = event_revision(file);
    if (file->event_revision != revision)
    {
        bytes[0] = 1;
        *count = 1;
        file->event_revision = revision;
        ++file->event_offset;
        return nil;
    }
    file->waiting = styxdeferread(wire, file, release_event);
    if (!file->waiting)
    {
        return Enomem;
    }
    *count = 0;
    return nil;
}


/* EN/RU: See control_events_internal.h. / См. control_events_internal.h. */
void styxrpc_control_events_resume(StyxRpcControl *control)
{
    if (!control || !control->events_wake)
    {
        return;
    }
    for (ControlFile *file = control->event_files; file; file = file->next_event)
    {
        unsigned long revision = event_revision(file);
        char event = 1;
        if (file->waiting && file->event_revision != revision && styxreadreply(file->waiting, &event, 1, nil))
        {
            file->event_revision = revision;
            ++file->event_offset;
        }
    }
}


/* EN: Retire any still-held read and unlink only this exact open.
 * RU: Завершить ещё удерживаемое чтение и снять только это открытие. */
static void close_event(ControlFile *file)
{
    if (file->waiting)
    {
        styxreadreply(file->waiting, NULL, 0, Ebadarg);
    }
    ControlFile **link = &file->control->event_files;
    while (*link && *link != file)
    {
        link = &(*link)->next_event;
    }
    if (*link)
    {
        *link = file->next_event;
    }
}
