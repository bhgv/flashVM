/* Copyright (c) 2026 bhgv
 * EN: Shared player navigation_requests implementation; included in owner-thread dependency order.
 * RU: Shared player navigation_requests; подключается в порядке owner-thread зависимостей.
 */


/* Copy counted source text without accepting embedded NUL or overlong locations. */
static char *copy_location(const FVM_Value *value, FVM_Result *status)
{
    size_t size = fvm_value_string_size(value);
    char *copy;
    if (!size || size > FVM_DESKTOP_MAX_LOCATION || memchr(value->string, 0, size))
    {
        *status = FVM_INVALID_ARGUMENT;
        return 0;
    }
    if (*status != FVM_OK)
    {
        return 0;
    }
    copy = (char *)malloc(size + 1);
    if (!copy)
    {
        *status = FVM_OUT_OF_MEMORY;
    }
    if (copy)
    {
        memcpy(copy, value->string, size);
        copy[size] = 0;
    }
    return copy;
}


/* [GC:] One queue implementation copies URL/origin and pins the exact destination identity.
 * No script callback or transport occurs after membership validation. */
static FVM_Result enqueue_with_data(FVM_Context *context,
                                  FVM_DesktopNavigation *navigation,
                                  const FVM_Value *url,
                                  const FVM_Value *base,
                                  FVM_Object *target,
                                  unsigned int flags,
                                  unsigned long level,
                                  unsigned long serial,
                                  FVM_Object *observer,
                                  const FVM_AVM1DataRequestInfo *data)
{
    FVM_DesktopRequest *request, *prior;
    FVM_Result status = FVM_OK;
    int attached = 0;
    if (navigation->count >= navigation->remaining)
    {
        return FVM_UNSUPPORTED;
    }
    if (!serial)
    {
        status = fvm_movieclip_stage_attached(context, target, navigation->root, &attached);
        if (status != FVM_OK || !attached)
        {
            return status != FVM_OK ? status : FVM_NOT_FOUND;
        }
    }
    request = (FVM_DesktopRequest *)calloc(1, sizeof(*request));
    if (!request)
    {
        return FVM_OUT_OF_MEMORY;
    }
    request->url = copy_location(url, &status);
    request->base = copy_location(base, &status);
    request->target = target;
    request->observer = observer;
    request->flags = flags;
    request->level = level;
    request->serial = serial;
    if (status == FVM_OK)
    {
        status = prepare_http(request, navigation, data);
    }
    if (status == FVM_OK)
    {
        status = fvm_gc_pin(context, request->target);
        if (status == FVM_OK && observer)
        {
            status = fvm_gc_pin(context, observer);
            if (status != FVM_OK)
            {
                fvm_gc_unpin(context, request->target);
            }
        }
    }
    if (status != FVM_OK)
    {
        free(request->url);
        free(request->base);
        free(request->payload);
        free(request);
        return status;
    }
    if (observer)
    {
        for (prior = navigation->head; prior; prior = prior->next)
        {
            if (prior->observer && prior->target == target)
            {
                prior->cancelled = 1;
            }
        }
        prior = navigation->active_request;
        if (prior && prior->observer && prior->target == target)
        {
            cancel_observed(navigation);
        }
    }
    if (navigation->tail)
    {
        navigation->tail->next = request;
    }
    else
    {
        navigation->head = request;
    }
    navigation->tail = request;
    ++navigation->count;
    return FVM_OK;
}


/* [GC:] EN: Queue legacy and observed movies through the same ownership path.
 * RU: Поставить прежние и наблюдаемые загрузки фильмов через общий путь владения. */
static FVM_Result enqueue_request(FVM_Context *context, FVM_DesktopNavigation *navigation, const FVM_Value *url,
    const FVM_Value *base, FVM_Object *target, unsigned int flags, unsigned long level, FVM_Object *observer)
{
    return enqueue_with_data(context, navigation, url, base, target, flags, level, 0, observer, 0);
}


/* [GC:] EN: Snapshot legacy GET query or POST body while the sender is in the caller's activation.
 * RU: Скопировать GET-параметры или тело POST, пока отправитель доступен в активации. */
static FVM_Result enqueue_legacy(FVM_Context *context, FVM_DesktopNavigation *navigation, const FVM_Value *url,
    const FVM_Value *base, FVM_Object *sender, FVM_Object *target, unsigned int flags, unsigned long level)
{
    static const FVM_AVM1DataHeader header = {"Content-Type", "application/x-www-form-urlencoded"};
    FVM_AVM1DataRequestInfo post;
    FVM_Value encoded;
    FVM_Result status;
    unsigned int method = flags & FVM_DESKTOP_URL_METHOD_MASK;
    if (method == FVM_AVM1_URL_METHOD_NONE)
    {
        return enqueue_request(context, navigation, url, base, target, flags, level, 0);
    }
    if (fvm_value_string_size(url) > FVM_DESKTOP_MAX_LOCATION ||
        memchr(url->string, 0, fvm_value_string_size(url)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!remote_span(url->string, fvm_value_string_size(url), 1) &&
        (base->type != FVM_VALUE_STRING || !remote_span(base->string, fvm_value_string_size(base), 1)))
    {
        return method == FVM_AVM1_URL_METHOD_POST ? FVM_UNSUPPORTED :
            enqueue_request(context, navigation, url, base, target, flags, level, 0);
    }
    status = fvm_avm1_encode_movie_variables(context, sender, url, method, &encoded);
    if (status != FVM_OK)
    {
        return status;
    }
    if (method == FVM_AVM1_URL_METHOD_GET || !fvm_value_string_size(&encoded))
    {
        return enqueue_request(context, navigation, method == FVM_AVM1_URL_METHOD_GET ? &encoded : url,
            base, target, flags, level, 0);
    }
    memset(&post, 0, sizeof(post));
    post.struct_size = sizeof(post);
    post.url = url->string;
    post.url_size = fvm_value_string_size(url);
    post.method = FVM_AVM1_DATA_POST;
    post.body = encoded.string;
    post.body_size = fvm_value_string_size(&encoded);
    post.headers = &header;
    post.header_count = 1;
    return enqueue_with_data(context, navigation, url, base, target, flags, level, 0, 0, &post);
}


/* [GC:] EN: Read the calling movie's URL or the initial source outside an AVM1 frame.
 * RU: Прочитать URL вызывающего фильма или исходный адрес вне кадра AVM1. */
static FVM_Result caller_location(FVM_Context *context, FVM_DesktopNavigation *navigation, FVM_Value *base)
{
    FVM_AVM1TargetInfo info;
    FVM_Result status;
    info.struct_size = sizeof(info);
    status = fvm_avm1_get_target_info(context, &info);
    if (status == FVM_OK)
    {
        status = fvm_movieclip_get_source(context, info.base_clip ? info.base_clip : navigation->root, base);
    }
    if (status == FVM_OK && base->type != FVM_VALUE_STRING && navigation->initial_base)
    {
        status = fvm_value_string_bytes(base, navigation->initial_base, strlen(navigation->initial_base));
    }
    return status;
}


/* [GC:] EN: Queue GET or POST for a data object using the caller's movie origin.
 * RU: Поставить в очередь GET или POST для объекта данных относительно вызывающего фильма. */
static FVM_Result request_data(FVM_Context *context, FVM_Object *target, const FVM_AVM1DataRequestInfo *info,
                               unsigned long serial, void *userdata)
{
    FVM_DesktopNavigation *navigation = (FVM_DesktopNavigation *)userdata;
    FVM_Value text, base;
    FVM_Result status = caller_location(context, navigation, &base);
    if (status == FVM_OK)
    {
        status = fvm_value_string_bytes(&text, info->url, info->url_size);
    }
    return status == FVM_OK ?
        enqueue_with_data(context, navigation, &text, &base, target, FVM_AVM1_URL_LOAD_VARIABLES, 0, serial, 0, info) :
        status;
}


/* [GC:] EN: Queue a MovieClipLoader request, retaining both observer and exact display target.
 * RU: Поставить запрос MovieClipLoader в очередь и закрепить слушателя и точный клип. */
static FVM_Result request_observed(FVM_Context *context, FVM_Object *observer, FVM_Object *target,
                                   const char *url, size_t size, void *userdata)
{
    FVM_DesktopNavigation *navigation = (FVM_DesktopNavigation *)userdata;
    FVM_Value text, base;
    FVM_Result status;
    if (!url)
    {
        return unload_builtin(context, target, 0, 0, &text, navigation);
    }
    status = caller_location(context, navigation, &base);
    if (status == FVM_OK)
    {
        status = fvm_value_string_bytes(&text, url, size);
    }
    return status == FVM_OK ?
        enqueue_request(context, navigation, &text, &base, target,
            FVM_AVM1_URL_LOAD_TARGET | (observer ? 0U : FVM_DESKTOP_REQUEST_LEVEL), 0, observer) : status;
}


/* [GC:] Direct receiver/object targets never round-trip through replaceable names or toString.
 * The enclosing native call barrier retains arguments through URL coercion callbacks. */
static FVM_Result request_direct(FVM_Context *context,
                                 FVM_DesktopNavigation *navigation,
                                 const FVM_Value *url,
                                 FVM_Object *target,
                                 int receiver_form,
                                 unsigned int flags)
{
    FVM_AVM1TargetInfo info;
    FVM_Value text, base;
    FVM_Result status = fvm_exec_to_string(context, url, &text);
    if (status != FVM_OK)
    {
        return status;
    }
    info.struct_size = sizeof(info);
    status = fvm_avm1_get_target_info(context, &info);
    if (status != FVM_OK || !info.active || !info.base_clip)
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = fvm_movieclip_get_source(context, info.base_clip, &base);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!fvm_value_string_size(&text))
    {
        return flags & FVM_AVM1_URL_LOAD_VARIABLES ? FVM_OK : unload_builtin(context, target, 0, 0, 0, navigation);
    }
    return enqueue_legacy(context, navigation, &text, &base, receiver_form ? target : info.target_clip, target, flags, 0);
}


/* Request data borrowed through the synchronous numbered-target operation. */
typedef struct FVM_DesktopLevelTransfer
{
    FVM_DesktopNavigation *navigation; /* Borrowed owner-thread navigation queue. */
    const FVM_Value *url;              /* Borrowed counted URL from the URL callback. */
    FVM_Object *sender;                /* Borrowed display target of the active frame. */
    unsigned int flags;                /* Movie or variable destination and HTTP method. */
} FVM_DesktopLevelTransfer;


/* [GC:] EN: Queue a load or an empty-URL unload for a numbered stage target.
 * RU: Поставить загрузку или выгрузку по пустому URL для нумерованной цели. */
static FVM_Result request_level(FVM_Context *context, FVM_Object *target, unsigned long level, void *userdata)
{
    FVM_DesktopLevelTransfer *transfer = (FVM_DesktopLevelTransfer *)userdata;
    FVM_Value base;
    FVM_Result status;
    unsigned int flags = transfer->flags;
    if (!fvm_value_string_size(transfer->url))
    {
        if (flags & FVM_AVM1_URL_LOAD_VARIABLES)
        {
            return FVM_OK;
        }
        status = unload_builtin(context, target, 0, 0, &base, transfer->navigation);
        if (status == FVM_OK)
        {
            transfer->navigation->tail->level = level;
        }
        return status;
    }
    if (level)
    {
        flags |= FVM_DESKTOP_REQUEST_LEVEL;
    }
    status = caller_location(context, transfer->navigation, &base);
    return status == FVM_OK ?
        enqueue_legacy(context, transfer->navigation, transfer->url, &base, transfer->sender, target, flags, level) : status;
}


/* Resolve and retain target/origin inside the active frame; transport waits for a safe point. */
static FVM_Result request_movie(FVM_Context *context,
                                FVM_Object *receiver,
                                unsigned int argc,
                                const FVM_Value *args,
                                FVM_Value *result,
                                void *userdata)
{
    FVM_DesktopNavigation *navigation = (FVM_DesktopNavigation *)userdata;
    FVM_AVM1TargetInfo info;
    FVM_Value target, base;
    unsigned int flags;
    FVM_Result status;
    size_t target_size;
    FVM_DesktopLevelTransfer transfer;
    int matched = 0;
    int create;
    (void)receiver;
    (void)result;
    if (argc != FVM_DESKTOP_URL_ARGUMENTS || !args || !navigation ||
        args[FVM_DESKTOP_URL_URL].type != FVM_VALUE_STRING || args[FVM_DESKTOP_URL_TARGET].type != FVM_VALUE_STRING ||
        args[FVM_DESKTOP_URL_FLAGS].type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    flags = (unsigned int)args[FVM_DESKTOP_URL_FLAGS].number;
    info.struct_size = sizeof(info);
    status = fvm_avm1_get_target_info(context, &info);
    if (status != FVM_OK || !info.active || !info.base_clip)
    {
        return FVM_INVALID_ARGUMENT;
    }
    transfer.navigation = navigation;
    transfer.url = args + FVM_DESKTOP_URL_URL;
    transfer.sender = info.target_clip;
    transfer.flags = (flags & FVM_AVM1_URL_LOAD_VARIABLES ? FVM_AVM1_URL_LOAD_VARIABLES : FVM_AVM1_URL_LOAD_TARGET) |
        (flags & FVM_DESKTOP_URL_METHOD_MASK);
    create = fvm_value_string_size(transfer.url) != 0;
    status = fvm_avm1_movie_level_action(context, args + FVM_DESKTOP_URL_TARGET, create,
        request_level, &transfer, &matched);
    if (matched || status != FVM_OK)
    {
        return matched && !create && status == FVM_NOT_FOUND ? FVM_OK : status;
    }
    if (!(flags & (FVM_AVM1_URL_LOAD_TARGET | FVM_AVM1_URL_LOAD_VARIABLES)))
    {
        return FVM_UNSUPPORTED;
    }
    target_size = fvm_value_string_size(args + FVM_DESKTOP_URL_TARGET);
    fvm_value_undefined(&target);
    if (!target_size)
    {
        target.type = FVM_VALUE_OBJECT;
        target.object = info.target_clip;
    }
    else
    {
        status =
            fvm_exec_scope_target(context, 0, info.target_clip, info.base_clip, args + FVM_DESKTOP_URL_TARGET, &target);
    }
    if (status != FVM_OK || target.type != FVM_VALUE_OBJECT || !target.object)
    {
        return FVM_NOT_FOUND;
    }
    status = fvm_movieclip_get_source(context, info.base_clip, &base);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!create)
    {
        return flags & FVM_AVM1_URL_LOAD_VARIABLES ? FVM_OK : unload_builtin(context, target.object, 0, 0, 0, navigation);
    }
    return enqueue_legacy(context, navigation, transfer.url, &base, transfer.sender, target.object, flags, 0);
}


/* EN: Match an optional counted legacy function method, returning the reserved selector for invalid input.
 * RU: Сопоставить необязательный метод старой функции; для ошибки вернуть зарезервированный выбор. */
static unsigned int legacy_method(const FVM_Value *value)
{
    size_t size;
    if (!value || value->type == FVM_VALUE_UNDEFINED)
    {
        return FVM_AVM1_URL_METHOD_NONE;
    }
    size = fvm_value_string_size(value);
    if (size == strlen("GET") && !memcmp(value->string, "GET", size))
    {
        return FVM_AVM1_URL_METHOD_GET;
    }
    if (size == strlen("POST") && !memcmp(value->string, "POST", size))
    {
        return FVM_AVM1_URL_METHOD_POST;
    }
    return FVM_DESKTOP_URL_METHOD_MASK;
}


/* Standard host-facing loader spellings reuse the VM's counted/coerced URL service. */
static FVM_Result load_builtin(FVM_Context *context,
                               FVM_Object *receiver,
                               unsigned int argc,
                               const FVM_Value *args,
                               FVM_Value *result,
                               void *userdata)
{
    const FVM_DesktopLoadBuiltin *builtin = (const FVM_DesktopLoadBuiltin *)userdata;
    FVM_Value target;
    int method_form = builtin->method;
    unsigned int method_index, method;
    if (!argc || !args)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* AVM1 unqualified names may resolve through a clip prototype before globals.
     * Preserve both public argument shapes when that shared spelling is inherited. */
    if (method_form && argc >= FVM_DESKTOP_LOAD_GLOBAL_MIN_ARGS &&
        (argc >= FVM_DESKTOP_LOAD_GLOBAL_FULL_ARGS || args[FVM_DESKTOP_LOAD_TARGET_INDEX].type == FVM_VALUE_OBJECT ||
         (args[FVM_DESKTOP_LOAD_TARGET_INDEX].type == FVM_VALUE_STRING &&
          legacy_method(args + FVM_DESKTOP_LOAD_TARGET_INDEX) == FVM_DESKTOP_URL_METHOD_MASK)))
    {
        method_form = 0;
    }
    method_index = method_form ? FVM_DESKTOP_LOAD_METHOD_INDEX : FVM_DESKTOP_LOAD_GLOBAL_METHOD_INDEX;
    if (result)
    {
        fvm_value_undefined(result);
    }
    if (!method_form && argc < FVM_DESKTOP_LOAD_GLOBAL_MIN_ARGS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    method = legacy_method(argc > method_index ? args + method_index : 0);
    if (method == FVM_DESKTOP_URL_METHOD_MASK)
    {
        return FVM_UNSUPPORTED;
    }
    if (method_form)
    {
        return request_direct(context, builtin->navigation, args, receiver, 1, builtin->flags | method);
    }
    target = args[FVM_DESKTOP_LOAD_TARGET_INDEX];
    if (target.type == FVM_VALUE_OBJECT)
    {
        return request_direct(context, builtin->navigation, args, target.object, 0, builtin->flags | method);
    }
    return fvm_exec_url(context, args, &target, builtin->flags | method);
}
