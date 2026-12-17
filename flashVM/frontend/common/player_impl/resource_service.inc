/* Copyright (c) 2026 bhgv
 * EN: Shared player resource_service implementation; included in owner-thread dependency order.
 * RU: Shared player resource_service; подключается в порядке owner-thread зависимостей.
 */


#define FVM_DESKTOP_DATA_CHUNK_BYTES 65536U /* Bytes copied from a pending transfer per owner turn. */


/* [GC:] EN: Copy newly received bytes from the worker before calling the retained VM receiver.
 * RU: Скопировать новые байты из рабочего потока перед вызовом закреплённого получателя VM. */
static FVM_Result deliver_chunk(FVM_Context *context, FVM_DesktopRequest *request, FVM_DesktopTransfer *transfer)
{
    unsigned char chunk[FVM_DESKTOP_DATA_CHUNK_BYTES];
    const size_t size = fvm_desktop_transfer_copy(transfer, request->received, chunk, sizeof(chunk));
    FVM_Result result = FVM_OK;
    if (size)
    {
        request->received += size;
        result = fvm_avm1_data_update(context, request->target, request->serial, FVM_AVM1_DATA_CHUNK, chunk, size);
    }
    else if (request_is_rtmp(request))
    {
        result = fvm_avm1_data_update(context, request->target, request->serial,
            FVM_AVM1_DATA_PROGRESS, 0, request->received);
    }
    return result;
}


/* [GC:] EN: Report success or failure to a retained data receiver outside the provider thread.
 * RU: Сообщить о результате закреплённому объекту в потоке владельца. */
static FVM_Result deliver_data(FVM_Context *context, FVM_DesktopRequest *request, FVM_Result status,
                               const void *bytes, size_t size, const char *location)
{
    int success = status == FVM_OK;
    FVM_Result delivered = FVM_OK;
    if (request->http_fetch && !request_is_rtmp(request))
    {
        delivered = fvm_avm1_data_update(context, request->target, request->serial,
            FVM_AVM1_DATA_HTTP_STATUS, 0, request->response_status);
    }
    if (delivered == FVM_OK && success && location && *location)
    {
        const unsigned int phase = request->http.video_policy_granted ?
            FVM_AVM1_DATA_MEDIA_POLICY_URL : FVM_AVM1_DATA_FINAL_URL;
        delivered = fvm_avm1_data_update(context, request->target, request->serial,
            phase, location, strlen(location));
    }
    if (delivered == FVM_OK)
    {
        delivered = fvm_avm1_data_update(context, request->target, request->serial,
            success ? FVM_AVM1_DATA_COMPLETE : FVM_AVM1_DATA_FAILED, success ? bytes : 0, size);
    }
    return delivered == FVM_NOT_FOUND ? FVM_OK : delivered;
}


/* [GC:] EN: Install an observed download before its complete event. Failures notify the listener.
 * RU: Установить загруженный ресурс до события завершения. Об ошибках сообщить слушателю. */
static FVM_Result deliver_observed(FVM_Context *context, FVM_DesktopNavigation *navigation,
    FVM_DesktopRequest *request, FVM_Result fetched, const void *bytes, size_t size, const char *location)
{
    FVM_Result status = fetched;
    const char *error = "URLNotFound";
    int attached = 0;
    if (request->cancelled || (navigation->background && navigation->background->closed))
    {
        return FVM_OK;
    }
    if (status == FVM_OK)
    {
        status = fvm_movieclip_replace_resource(context, request->target, bytes, size, location, strlen(location));
        error = "LoadNeverCompleted";
    }
    if (status == FVM_OUT_OF_MEMORY)
    {
        return status;
    }
    if (status != FVM_OK)
    {
        return fvm_avm1_movie_load_event(context, request->observer, request->target,
            FVM_AVM1_MOVIE_LOAD_ERROR, request->received, 0, error, request->response_status);
    }
    status = fvm_avm1_movie_load_event(context, request->observer, request->target,
        FVM_AVM1_MOVIE_LOAD_PROGRESS, size, size, 0, 0);
    if (status == FVM_OK && navigation->unload_count)
    {
        FVM_MovieClipContentInfo info;
        status = service_unloads(context, navigation);
        if (status == FVM_OK)
        {
            fvm_movieclip_content_info_init(&info);
            status = fvm_movieclip_get_content_info(context, request->target, &info);
            if (status == FVM_OK && info.format == FVM_MOVIECLIP_CONTENT_EMPTY)
            {
                return FVM_OK;
            }
        }
    }
    if (status == FVM_OK && !request->cancelled)
    {
        status = fvm_movieclip_stage_attached(context, request->target, navigation->root, &attached);
    }
    if (status == FVM_OK && attached)
    {
        status = fvm_avm1_movie_load_event(context, request->observer, request->target,
            FVM_AVM1_MOVIE_LOAD_COMPLETE, size, size, 0, request->response_status);
    }
    return status;
}


/* EN: Resolve an observed file relative to the base path before its URL suffix.
 * RU: Разрешить путь ресурса относительно файла без учёта суффикса URL. */
static int local_request_location(FVM_DesktopRequest *request, char *resolved)
{
    char *suffix = request->observer || (request->flags & FVM_DESKTOP_REQUEST_LEVEL) ?
        strpbrk(request->base, "?#") : NULL;
    char delimiter = 0;
    int ok;
    if (suffix)
    {
        delimiter = *suffix;
        *suffix = 0;
    }
    ok = local_location(request->url, request->base, resolved);
    if (suffix)
    {
        *suffix = delimiter;
    }
    return ok;
}


/* EN: Open only the local file path and retain the complete URL for content setup.
 * RU: Открыть локальный файл и сохранить полный URL для настройки содержимого. */
static unsigned char *read_local_request(char *resolved, size_t *size, int variables, int observed)
{
    char *suffix = observed ? strpbrk(resolved, "?#") : NULL;
    char delimiter = 0;
    unsigned char *contents;
    if (suffix)
    {
        delimiter = *suffix;
        *suffix = 0;
    }
    contents = read_resource(resolved, size, variables);
    if (suffix)
    {
        *suffix = delimiter;
    }
    return contents;
}


/* [GC:] EN: Install counted bytes at the pinned legacy target and apply level URL fields.
 * RU: Установить bytes длины size в закреплённую цель и применить поля URL уровня. */
static FVM_Result install_legacy(FVM_Context *context, FVM_DesktopRequest *request,
                                 const void *bytes, size_t size, const char *location)
{
    FVM_Result status;
    if (request->flags & FVM_AVM1_URL_LOAD_VARIABLES)
    {
        return fvm_object_load_variables(context, request->target, bytes, size);
    }
    status = fvm_movieclip_replace_resource(context, request->target, bytes, size, location, strlen(location));
    if (status == FVM_OK && (request->flags & FVM_DESKTOP_REQUEST_LEVEL))
    {
        status = fvm_avm1_movie_load_event(context, 0, request->target,
            FVM_AVM1_MOVIE_LOAD_COMPLETE, size, size, 0, request->response_status);
    }
    return status;
}


/* [GC:] EN: Move the queue pin to the new root for a legacy request after unload.
 * RU: Перенести закрепление запроса на новый корень после выгрузки уровня. */
static FVM_Result pin_reloaded_level(FVM_Context *context, FVM_Object *target, unsigned long level, void *userdata)
{
    FVM_DesktopRequest *request = (FVM_DesktopRequest *)userdata;
    FVM_Result status = fvm_gc_pin(context, target);
    (void)level;
    if (status == FVM_OK)
    {
        fvm_gc_unpin(context, request->target);
        request->target = target;
    }
    return status;
}


/* EN: Drain bounded requests after callbacks; context/navigation are owner-thread borrowed.
 * Native staged bytes are released before return; status reports actual service/import failure.
 * RU: Обработать очередь после callbacks; context/navigation borrowed в owner thread.
 * Временные bytes освобождаются до return; вернуть фактический service/import status. */
static FVM_Result service_requests(FVM_Context *context, FVM_DesktopNavigation *navigation)
{
    FVM_Result unloaded = service_unloads(context, navigation);
    if (unloaded != FVM_OK)
    {
        return unloaded;
    }
    /* A pin retains storage, not membership: removed ancestors invalidate an active target. */
    if (navigation->active_request && !navigation->active_request->serial)
    {
        int attached = 0;
        FVM_Result status =
            fvm_movieclip_stage_attached(context, navigation->active_request->target, navigation->root, &attached);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!attached && navigation->active_request->observer)
        {
            cancel_observed(navigation);
        }
        else if (!attached)
        {
            abandon_active(context, navigation);
        }
    }
    /* [GC:] The active request retains its explicit target root while the VM keeps running. */
    if (navigation->active_request)
    {
        FVM_DesktopTransferView view;
        FVM_DesktopRequest *request = navigation->active_request;
        unsigned int kind =
            request->flags & FVM_AVM1_URL_LOAD_VARIABLES ? FVM_DESKTOP_LOAD_VARIABLES : FVM_DESKTOP_LOAD_CHILD;
        FVM_Result status;
        memset(&view, 0, sizeof(view));
        status = background_poll(navigation->transfer, &view);
        if (status == FVM_OK && view.state == FVM_DESKTOP_TRANSFER_PENDING)
        {
            if (request->serial)
            {
                status = request->stream_body ? deliver_chunk(context, request, navigation->transfer) :
                    fvm_avm1_data_update(context, request->target, request->serial,
                        FVM_AVM1_DATA_PROGRESS, 0, view.received);
                if (status == FVM_NOT_FOUND && request_is_rtmp(request) && !request->cancelled)
                {
                    request->cancelled = 1;
                    fvm_desktop_transfer_cancel(navigation->transfer);
                }
                if (status != FVM_OK && status != FVM_NOT_FOUND)
                {
                    return status;
                }
            }
            else if (request->observer && !request->cancelled && request->received != view.received)
            {
                request->received = view.received;
                status = fvm_avm1_movie_load_event(context, request->observer, request->target,
                    FVM_AVM1_MOVIE_LOAD_PROGRESS, view.received, 0, 0, 0);
                if (status != FVM_OK)
                {
                    return status;
                }
            }
            background_notice(navigation->background,
                              navigation->transfer_id,
                              kind,
                              FVM_DESKTOP_LOAD_WAIT,
                              request->url,
                              request->base,
                              &view,
                              FVM_NOT_FOUND);
            return FVM_OK; /* Host stop is handled by owner loop then joined cleanup. */
        }
        if (status == FVM_OK)
        {
            status = view.result;
        }
        if (view.state == FVM_DESKTOP_TRANSFER_DONE || view.state == FVM_DESKTOP_TRANSFER_FAILED)
        {
            request->response_status = request->http.status;
        }
        background_terminal(
            navigation->background, navigation->transfer_id, kind, request->url, request->base, &view, status,
            request->cancelled);
        if (request->serial)
        {
            status = deliver_data(context, request, status, view.bytes, status == FVM_OK ? view.size : view.received,
                                  view.location);
        }
        else if (request->observer)
        {
            status = deliver_observed(context, navigation, request, status, view.bytes, view.size, view.location);
        }
        else if (status == FVM_OK)
        {
            status = install_legacy(context, request, view.bytes, view.size, view.location);
        }
        fvm_desktop_transfer_release(navigation->transfer);
        navigation->transfer = 0;
        navigation->active_request = 0;
        release_request(context, request);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    while (navigation->head && !navigation->pending)
    {
        FVM_DesktopRequest *request = navigation->head;
        FVM_DesktopDownload download;
        unsigned char *file_bytes = 0;
        const void *bytes = 0;
        size_t size = 0;
        char resolved[FVM_DESKTOP_MAX_LOCATION + 1];
        int variables, remote, attached = 0;
        FVM_Result status = service_unloads(context, navigation);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!navigation->head)
        {
            break;
        }
        request = navigation->head;
        variables = (request->flags & FVM_AVM1_URL_LOAD_VARIABLES) != 0;
        remote = remote_request(request->url,
                     request->observer || request->serial || (request->flags & FVM_DESKTOP_REQUEST_LEVEL)) ||
            remote_request(request->base,
                     request->observer || request->serial || (request->flags & FVM_DESKTOP_REQUEST_LEVEL));
        status = FVM_OK;
        if (request->serial)
        {
            attached = 1;
        }
        else
        {
            status = fvm_movieclip_stage_attached(context, request->target, navigation->root, &attached);
            if (status == FVM_OK && !attached && request->level && !request->cancelled)
            {
                char name[FVM_DESKTOP_LEVEL_NAME_BYTES];
                FVM_Value selector;
                int matched = 0;
                sprintf(name, "_level%lu", request->level);
                fvm_value_string(&selector, name);
                status = fvm_avm1_movie_level_action(context, &selector, 1, pin_reloaded_level, request, &matched);
                attached = status == FVM_OK && matched;
            }
        }
        if (status == FVM_OK && attached && request->observer && !request->started && !request->cancelled)
        {
            request->started = 1;
            status = fvm_avm1_movie_load_event(context, request->observer, request->target,
                FVM_AVM1_MOVIE_LOAD_START, 0, 0, 0, 0);
            if (status != FVM_OK)
            {
                return status;
            }
            continue; /* Keep queued until an onLoadStart unload or replacement is applied. */
        }
        navigation->head = request->next;
        if (!navigation->head)
        {
            navigation->tail = 0;
        }
        --navigation->count;
        if (status != FVM_OK || !attached || request->cancelled)
        {
            release_request(context, request);
            if (status != FVM_OK)
            {
                return status;
            }
            continue; /* Detached storage is not a resource destination and consumes no budget. */
        }
        if (!navigation->remaining)
        {
            status = FVM_UNSUPPORTED;
        }
        else
        {
            --navigation->remaining;
        }
        /* Whole-root replacement retains only native request storage after releasing the old pin. */
        if (status == FVM_OK && !variables && !request->observer && request->target == navigation->root)
        {
            fvm_gc_unpin(context, request->target);
            request->target = 0;
            request->next = 0;
            navigation->pending = request;
            return FVM_OK;
        }
        else if (status == FVM_OK && navigation->background && navigation->background->asynchronous && remote)
        {
            FVM_DesktopTransferOptions options;
            status = background_begin(navigation->background,
                                      request->url,
                                      request->base,
                                      variables ? FVM_DESKTOP_LOAD_VARIABLES : FVM_DESKTOP_LOAD_CHILD,
                                      data_worker_options(navigation->background, request, &options),
                                      &navigation->transfer,
                                      &navigation->transfer_id);
            if (status == FVM_OK)
            {
                navigation->active_request = request;
                return FVM_OK; /* One FIFO resource; owner loop continues input/timers/timeline/GC.
                                */
            }
            if (request->serial)
            {
                status = deliver_data(context, request, status, 0, 0, 0);
            }
            else if (request->observer)
            {
                status = deliver_observed(context, navigation, request, status, 0, 0, 0);
            }
        }
        else if (status == FVM_OK)
        {
            memset(&download, 0, sizeof(download));
            download.status = FVM_OK;
            memset(resolved, 0, sizeof(resolved));
            if (navigation->managed || remote)
            {
                if (navigation->background)
                {
                    navigation->background->kind = variables ? FVM_DESKTOP_LOAD_VARIABLES : FVM_DESKTOP_LOAD_CHILD;
                }
                if (navigation->managed)
                {
                    status = navigation->managed->fetch(
                        variables ? FVM_DESKTOP_FETCH_DATA : FVM_DESKTOP_FETCH_CODE,
                        request->url, request->base, collect_movie, &download, resolved,
                        sizeof(resolved), navigation->managed->userdata);
                }
                else if (request->http_fetch)
                {
                    status = read_request_http(navigation, request, collect_movie, &download, resolved, sizeof(resolved));
                    request->response_status = request->http.status;
                }
                else
                {
                    status = navigation->policy->fetch ? navigation->policy->fetch(
                        request->url, request->base, collect_movie, &download, resolved,
                        sizeof(resolved), navigation->policy->userdata) : FVM_UNSUPPORTED;
                }
                if (download.status != FVM_OK)
                {
                    status = download.status;
                }
                if (status == FVM_OK && (!memchr(resolved, 0, sizeof(resolved)) || !location_size(resolved)))
                {
                    status = FVM_INVALID_ARGUMENT;
                }
                bytes = download.bytes;
                size = download.size;
            }
            else if (!local_request_location(request, resolved))
            {
                status = FVM_INVALID_ARGUMENT;
            }
            else
            {
                file_bytes = read_local_request(resolved, &size, variables,
                    request->observer != NULL || (request->flags & FVM_DESKTOP_REQUEST_LEVEL));
                if (!file_bytes)
                {
                    status = FVM_ERROR;
                }
                bytes = file_bytes;
            }
            if (navigation->background && navigation->background->closed)
            {
                status = FVM_OK;
            }
            else if (request->serial)
            {
                status = deliver_data(context, request, status, bytes, size, resolved);
            }
            else if (request->observer)
            {
                status = deliver_observed(context, navigation, request, status, bytes, size, resolved);
            }
            else if (status == FVM_OK)
            {
                status = install_legacy(context, request, bytes, size, resolved);
            }
            free(file_bytes);
            free(download.bytes);
        }
        else if (request->serial)
        {
            status = deliver_data(context, request, status, 0, 0, 0);
        }
        else if (request->observer)
        {
            status = deliver_observed(context, navigation, request, status, 0, 0, 0);
        }
        /* [GC:] User setters have returned; drop only this queue entry's explicit root. */
        release_request(context, request);
        if (navigation->background && navigation->background->closed)
        {
            return FVM_OK;
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}
