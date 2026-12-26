/* Copyright (c) 2026 bhgv
 * EN: Present native consent, run background transfers, and deliver AVM1 file events in order.
 * RU: Запросить нативное согласие, запустить фоновые передачи и доставить события AVM1 по порядку.
 */


/* [GC:] EN: Notify one live receiver without changing native transfer ownership.
 * RU: Сообщить о событии одному получателю без изменения владения передачей. */
static FVM_Result update_transfer(FVM_DesktopFiles *files, unsigned int event, size_t received, size_t total)
{
    FVM_AVM1FileUpdate update;
    FVM_Result result;
    memset(&update, 0, sizeof(update));
    update.event = event;
    update.received = received;
    update.total = total;
    result = fvm_avm1_file_update(files->context, files->receiver, files->serial, &update);
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* [GC:] EN: Detach native state before a final event so a listener can start another operation.
 * RU: Отделить нативное состояние перед итоговым событием, разрешив новый запрос из слушателя. */
static FVM_Result finish_transfer(FVM_DesktopFiles *files, unsigned int event, size_t total, unsigned int status)
{
    FVM_Object *receiver = files->receiver;
    unsigned long serial = files->serial;
    FVM_AVM1FileUpdate update;
    FVM_Result result;
    files->receiver = 0;
    discard(files);
    memset(&update, 0, sizeof(update));
    update.event = event;
    update.total = total;
    update.received = event == FVM_AVM1_FILE_COMPLETED ? total : 0;
    update.http_status = status;
    result = fvm_avm1_file_update(files->context, receiver, serial, &update);
    fvm_gc_unpin(files->context, receiver);
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* [GC:] EN: Detach the completed entry, retaining its worker buffer and pin
 * through the owner-thread VM copy. A listener may enqueue a fresh operation.
 * files owns the entry until detached; view is borrowed through release.
 * Return listener errors; convert a failed byte allocation/validation to ioError
 * only while the original serial is still pending.
 * RU: Отделить завершённое задание, сохранив буфер и pin до копирования в VM.
 * Слушатель может поставить новую операцию в очередь. files владеет заданием
 * до отделения; view заимствуется до освобождения. Вернуть ошибки слушателя;
 * ошибку выделения/проверки преобразовать в ioError только для текущего serial. */
static FVM_Result finish_load(FVM_DesktopFiles *files, const FVM_DesktopTransferView *view)
{
    FVM_QueuedFile *entry = files->active;
    FVM_Result result;
    files->active = 0;
    files->receiver = 0;
    discard(files);
    result = fvm_avm2_file_load_complete(files->context, entry->object, entry->serial,
        (const unsigned char *)view->bytes, view->size);
    if (result == FVM_OUT_OF_MEMORY || result == FVM_INVALID_ARGUMENT || result == FVM_ERROR)
    {
        FVM_AVM1FileUpdate update;
        FVM_Result notified;
        memset(&update, 0, sizeof(update));
        update.event = FVM_AVM1_FILE_IO_ERROR;
        notified = fvm_avm1_file_update(files->context, entry->object, entry->serial, &update);
        if (notified != FVM_NOT_FOUND)
        {
            result = notified;
        }
    }
    release_queued(files, entry);
    return result == FVM_NOT_FOUND ? FVM_OK : result;
}


/* [GC:] EN: Poll one running worker, publish a complete download and report real byte progress.
 * RU: Опросить рабочий поток, опубликовать полный файл и сообщить фактический прогресс. */
static FVM_Result poll_worker(FVM_DesktopFiles *files, FVM_FileTransfer *job)
{
    FVM_DesktopTransferView view;
    const int download = job->operation == FVM_AVM1_FILE_DOWNLOAD;
    const int load = job->operation == FVM_AVM1_FILE_LOAD;
    const int save = job->operation == FVM_AVM1_FILE_SAVE;
    FVM_Result result = fvm_desktop_transfer_poll(job->worker, &view);
    if (result != FVM_OK)
    {
        return result;
    }
    if (files->cancelled)
    {
        if (view.state != FVM_DESKTOP_TRANSFER_PENDING)
        {
            discard(files);
        }
        return FVM_OK;
    }
    if (view.state == FVM_DESKTOP_TRANSFER_PENDING)
    {
        if ((download || load || save) && view.received != files->notified)
        {
            files->notified = view.received;
            return update_transfer(files, FVM_AVM1_FILE_PROGRESS, view.received,
                save ? job->save_size : (load ? (size_t)job->identity.st_size : 0));
        }
        return FVM_OK;
    }
    if (view.state == FVM_DESKTOP_TRANSFER_DONE)
    {
        const size_t total = save ? job->save_size : (download ? view.size : (size_t)job->identity.st_size);
        if ((load || save) && view.size != total)
        {
            return finish_transfer(files, FVM_AVM1_FILE_IO_ERROR, 0, 0);
        }
        if (files->notified != total)
        {
            files->notified = total;
            return update_transfer(files, FVM_AVM1_FILE_PROGRESS, total, total);
        }
        if (load)
        {
            return finish_load(files, &view);
        }
        if ((!download && !save) || fvm_file_transfer_publish(job))
        {
            return finish_transfer(files, FVM_AVM1_FILE_COMPLETED, total, 0);
        }
    }
    return !download && !load && !save && job->http.status >= 300U ? finish_transfer(files, FVM_AVM1_FILE_HTTP_ERROR, 0, job->http.status) :
        finish_transfer(files, FVM_AVM1_FILE_IO_ERROR, 0, 0);
}


/* [GC:] EN: Resolve the selected save path to a directory capability, then deliver onSelect.
 * RU: Получить разрешение на каталог выбранного пути и доставить onSelect. */
static FVM_Result save_selected(FVM_DesktopFiles *files, FVM_FileTransfer *job)
{
    FVM_GtkFilePaths *paths = take_paths(files);
    FVM_AVM1FileSelection entry;
    char *name = paths && !paths->next ? display_name(files, paths->file) : 0;
    int valid = name && *name && strlen(name) <= FVM_FILE_NAME_BYTES && !strpbrk(name, "/\\:") &&
        files->token < ULONG_MAX && fvm_file_transfer_download(job, paths->file);
    FVM_Result result;
    free_paths(files, paths);
    close_dialog(files);
    if (!valid)
    {
        free_name(files, name);
        return finish_transfer(files, FVM_AVM1_FILE_IO_ERROR, 0, 0);
    }
    memset(&entry, 0, sizeof(entry));
    entry.selection = ++files->token;
    entry.name = name;
    entry.type = strrchr(name, '.');
    entry.size = job->operation == FVM_AVM1_FILE_SAVE ? job->save_size : 0;
    files->ready = 1;
    result = fvm_avm1_file_select(files->context, files->receiver, files->serial, &entry);
    free_name(files, name);
    if (result == FVM_NOT_FOUND)
    {
        discard(files);
        return FVM_OK;
    }
    return result;
}


/* [GC:] EN: Request native consent, then launch a worker and relay its lifecycle by safe point.
 * RU: Запросить нативное согласие, запустить поток и доставлять события в безопасной точке. */
static FVM_Result poll_transfer(FVM_DesktopFiles *files)
{
    FVM_FileTransfer *job = &files->active->job;
    if (job->worker)
    {
        return poll_worker(files, job);
    }
    if (files->ready || job->operation == FVM_AVM1_FILE_LOAD)
    {
        return fvm_file_transfer_start(job) == FVM_OK ? update_transfer(files, FVM_AVM1_FILE_OPENED, 0, 0) :
            finish_transfer(files, FVM_AVM1_FILE_IO_ERROR, 0, 0);
    }
    if (!files->dialog && !files->prompt && !files->movie)
    {
        if (files->use_movie)
        {
            const char *authority = files->operation == FVM_AVM1_FILE_UPLOAD ? job->authority : 0;
            files->movie = fvm_file_window_open(files->window, files->context, 0, job->name,
                job->operation == FVM_AVM1_FILE_SAVE, authority, 0, 0);
        }
        else if (files->operation == FVM_AVM1_FILE_UPLOAD)
        {
            files->prompt = fvm_gtk_files_upload(job->name, job->authority, response, files);
        }
        else
        {
            files->dialog = fvm_gtk_files_open(0, job->name, job->operation == FVM_AVM1_FILE_SAVE, 0, 0, response, files);
        }
        if (!files->dialog && !files->prompt && !files->movie)
        {
            return finish_transfer(files, FVM_AVM1_FILE_IO_ERROR, 0, 0);
        }
    }
    poll_dialog(files);
    if (!files->completed)
    {
        return FVM_OK;
    }
    if (!files->accepted)
    {
        return finish_transfer(files, FVM_AVM1_FILE_CANCELLED, 0, 0);
    }
    if (files->operation == FVM_AVM1_FILE_DOWNLOAD || files->operation == FVM_AVM1_FILE_SAVE)
    {
        return save_selected(files, job);
    }
    close_dialog(files);
    fvm_gtk_files_close_upload(files->prompt);
    files->prompt = 0;
    files->ready = 1;
    return FVM_OK;
}
