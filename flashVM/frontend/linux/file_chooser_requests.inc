/* Copyright (c) 2026 bhgv
 * EN: Accept native chooser operations and retain a bounded transfer FIFO.
 * RU: Принимать запросы нативного диалога и удерживать ограниченную очередь передач.
 */


/* [GC:] EN: Release one already-detached queued entry and its explicit pin.
 * RU: Освободить отделённую запись очереди и закрепление получателя. */
static void release_queued(FVM_DesktopFiles *files, FVM_QueuedFile *entry)
{
    fvm_file_transfer_close(&entry->job);
    if (entry->object)
    {
        fvm_gc_unpin(files->context, entry->object);
    }
    free(entry);
}


/* [GC:] EN: Empty the retained FIFO before disposing of the owning VM.
 * RU: Очистить удерживаемую очередь перед освобождением VM-владельца. */
static void clear_queue(FVM_DesktopFiles *files)
{
    while (files->first)
    {
        FVM_QueuedFile *entry = files->first;
        files->first = entry->next;
        release_queued(files, entry);
    }
    files->last = 0;
    files->queued = 0;
}


/* [GC:] EN: Remove exactly one pinned serial. An in-flight worker is cancelled without joining here.
 * RU: Удалить одно закреплённое задание по serial. Здесь только отметить отмену рабочего потока. */
static FVM_Result cancel_request(FVM_DesktopFiles *files, FVM_Object *object, unsigned long serial)
{
    FVM_QueuedFile *entry, *prior = 0;
    if (object == files->receiver && serial == files->serial)
    {
        if (files->active && files->active->job.worker)
        {
            files->cancelled = 1;
            fvm_desktop_transfer_cancel(files->active->job.worker);
        }
        else
        {
            discard(files);
        }
        return FVM_OK;
    }
    for (entry = files->first; entry; entry = entry->next)
    {
        if (entry->object == object && entry->serial == serial)
        {
            if (prior)
            {
                prior->next = entry->next;
            }
            else
            {
                files->first = entry->next;
            }
            if (files->last == entry)
            {
                files->last = prior;
            }
            --files->queued;
            release_queued(files, entry);
            return FVM_OK;
        }
        prior = entry;
    }
    return FVM_NOT_FOUND;
}


/* EN: Resolve an opaque capability within this one desktop host binding.
 * RU: Разрешить непрозрачную метку в пределах одной привязки настольного хоста. */
static FVM_FileGrant *selected_grant(FVM_DesktopFiles *files, unsigned long token)
{
    unsigned int i;
    for (i = 0; token && i < FVM_DESKTOP_FILE_CHOICES; ++i)
    {
        if (files->grants[i].token == token)
        {
            return files->grants + i;
        }
    }
    return 0;
}


/* [GC:] EN: Copy the next queued operation into the active owner slot without dropping its pin.
 * RU: Перенести следующее задание в активный слот владельца без снятия закрепления. */
static void begin_queued(FVM_DesktopFiles *files)
{
    FVM_QueuedFile *entry = files->first;
    files->first = entry->next;
    if (!files->first)
    {
        files->last = 0;
    }
    --files->queued;
    files->active = entry;
    files->receiver = entry->object;
    files->serial = entry->serial;
    files->operation = entry->job.operation;
}


/* [GC:] EN: Validate origin, retain the approved descriptor and queue later native confirmation.
 * RU: Проверить источник, удержать разрешённый дескриптор и поставить запрос согласия в очередь. */
static FVM_Result queue_transfer(FVM_DesktopFiles *files, FVM_Object *object, const FVM_AVM1FileRequest *view)
{
    const int upload = view->operation == FVM_AVM1_FILE_UPLOAD;
    const int load = view->operation == FVM_AVM1_FILE_LOAD;
    const int save = view->operation == FVM_AVM1_FILE_SAVE;
    FVM_FileGrant *grant = upload || load ? selected_grant(files, view->selection) : 0;
    FVM_QueuedFile *entry;
    FVM_Result result;
    if (files->queued >= FVM_DESKTOP_FILE_CHOICES || ((upload || load) && !grant))
    {
        return FVM_UNSUPPORTED;
    }
    /* EN: A local read reuses browse consent. Only HTTP transfers require network
     * transport, and uploads retain their independent confirmation rules.
     * RU: Локальное чтение использует согласие при выборе. Сеть и отдельные
     * правила согласия для отправок относятся только к HTTP-передачам. */
    if (!load && ((!save && !files->fetch) || (!upload && (files->receiver || files->queued)) ||
        ((!upload || grant->prompted) && !fvm_desktop_window_file_gesture(files->window))))
    {
        return FVM_UNSUPPORTED;
    }
    entry = (FVM_QueuedFile *)calloc(1, sizeof(*entry));
    if (!entry)
    {
        return FVM_OUT_OF_MEMORY;
    }
    entry->job.fd = -1;
    entry->job.directory = -1;
    entry->job.fetch = files->fetch;
    entry->job.http.policy = files->policy;
    entry->job.operation = view->operation;
    if (save)
    {
        const unsigned char *bytes = 0;
        size_t count = 0;
        result = fvm_avm2_file_save_view(files->context, object, view->serial, &bytes, &count);
        if (result == FVM_OK)
        {
            result = fvm_file_transfer_save(&entry->job, view->source, bytes, count);
        }
        if (result != FVM_OK)
        {
            release_queued(files, entry);
            return result;
        }
    }
    else if (load ? !fvm_file_transfer_local(&entry->job, grant, view->source) :
        (!fvm_file_transfer_route(&entry->job, view->source, view->url, grant ? grant->origin : 0) ||
        (upload && !fvm_file_transfer_upload(&entry->job, grant))))
    {
        release_queued(files, entry);
        return FVM_UNSUPPORTED;
    }
    if (!upload && !load)
    {
        const char *name = view->name;
        size_t length = name ? strlen(name) : 0;
        strcpy(entry->job.name, length && length <= FVM_FILE_NAME_BYTES &&
            fvm_utf8_validate(name, length, 0) == FVM_UTF8_OK ? name : (save ? "save" : "download"));
    }
    else if (upload && view->name)
    {
        size_t length = strlen(view->name);
        size_t i;
        if (length > FVM_FILE_NAME_BYTES || strpbrk(view->name, "\"\\"))
        {
            release_queued(files, entry);
            return FVM_INVALID_ARGUMENT;
        }
        for (i = 0; i < length; ++i)
        {
            const unsigned char ch = (unsigned char)view->name[i];
            if (ch < 32U || ch == 127U)
            {
                release_queued(files, entry);
                return FVM_INVALID_ARGUMENT;
            }
        }
        memcpy(entry->job.field, view->name, length + 1U);
    }
    result = fvm_gc_pin(files->context, object);
    if (result != FVM_OK)
    {
        release_queued(files, entry);
        return result;
    }
    entry->object = object;
    entry->serial = view->serial;
    if (upload)
    {
        grant->prompted = 1;
    }
    if (files->last)
    {
        files->last->next = entry;
    }
    else
    {
        files->first = entry;
    }
    files->last = entry;
    ++files->queued;
    return FVM_OK;
}


/* [GC:] EN: Stage a gesture-authorized operation, or cancel the exact pending serial.
 * RU: Поставить в очередь разрешённый действием пользователя запрос или отменить его по serial. */
static FVM_Result request(FVM_Context *context, FVM_Object *object, const FVM_AVM1FileRequest *view, void *userdata)
{
    FVM_DesktopFiles *files = (FVM_DesktopFiles *)userdata;
    FVM_Result result;
    if (view->operation == FVM_AVM1_FILE_CANCEL)
    {
        return cancel_request(files, object, view->serial);
    }
    if (view->operation == FVM_AVM1_FILE_UPLOAD || view->operation == FVM_AVM1_FILE_DOWNLOAD ||
        view->operation == FVM_AVM1_FILE_LOAD || view->operation == FVM_AVM1_FILE_SAVE)
    {
        return queue_transfer(files, object, view);
    }
    if ((view->operation != FVM_AVM1_FILE_BROWSE && view->operation != FVM_AVM1_FILE_BROWSE_LIST) ||
        files->receiver || files->queued || !fvm_desktop_window_file_gesture(files->window))
    {
        return FVM_UNSUPPORTED;
    }
    result = copy_filters(files, view->filters);
    if (result == FVM_OK)
    {
        result = fvm_gc_pin(context, object);
    }
    if (result == FVM_OK)
    {
        files->receiver = object;
        files->serial = view->serial;
        files->operation = view->operation;
        files->browse_source[0] = 0;
        if (view->source && strlen(view->source) < sizeof(files->browse_source))
        {
            strcpy(files->browse_source, view->source);
        }
    }
    return result;
}
