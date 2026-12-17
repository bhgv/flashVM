/* Copyright (c) 2026 bhgv
 * EN: Copy data request payloads and select the active built-in HTTP provider.
 * RU: Копирование тела и заголовков запроса и выбор используемого встроенного HTTP-поставщика.
 */


/* EN: Classify a location without treating a scheme in query values as the resource transport.
 * RU: Определить транспорт ресурса, не принимая схему из значения параметра за адрес запроса. */
static int remote_span(const char *location, size_t size, int query_aware)
{
    static const char separator[] = "://";
    size_t i;
    for (i = 0; i + sizeof(separator) - 1 <= size; ++i)
    {
        if (query_aware && (location[i] == '?' || location[i] == '#'))
        {
            break;
        }
        if (!memcmp(location + i, separator, sizeof(separator) - 1))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Classify a NUL-terminated native location. RU: Определить транспорт нативной строки с NUL. */
static int remote_request(const char *location, int query_aware)
{
    return remote_span(location, strlen(location), query_aware);
}

#if defined(FVM_DESKTOP_RTMP_LOOPBACK) || defined(FVM_DESKTOP_RTMP_SESSIONS)
/* EN: Admit only an asynchronous, directly opened disk root with an available RTMP worker.
 * RU: Допустить прямо открытый корневой SWF с асинхронным транспортом RTMP. */
static int rtmp_navigation_allowed(const FVM_DesktopNavigation *navigation)
{
    const FVM_DesktopBackgroundSession *background = navigation->background;
    if (!navigation->rtmp_local_source || navigation->managed || !background || !background->asynchronous)
    {
        return 0;
    }
    if (background->rtmp.persistent)
    {
        return 1;
    }
#ifdef FVM_DESKTOP_RTMP_LOOPBACK
    return (background->options.fetch == fvm_desktop_http_transfer_fetch ||
        background->options.fetch == fvm_desktop_http_transfer_policy) && fvm_desktop_rtmp_supported();
#else
    return 0;
#endif
}
#endif


/* EN: Test whether a native request selected the isolated RTMP worker.
 * RU: Проверить, выбрал ли нативный запрос отдельный поток RTMP. */
static int request_is_rtmp(const FVM_DesktopRequest *request)
{
#ifdef FVM_DESKTOP_RTMP_LOOPBACK
    return request->http_fetch == fvm_desktop_rtmp_transfer;
#else
    (void)request;
    return 0;
#endif
}


/* EN: Select the data variant of the user-selected provider and retain its scalar network policy.
 * RU: Выбрать вариант используемого поставщика для запросов данных и сохранить его сетевые параметры. */
static FVM_DesktopTransferFetch data_http_backend(const FVM_DesktopNavigation *navigation, FVM_DesktopHTTPData *data)
{
#if defined(FVM_DESKTOP_SOCKET_HTTP) || defined(FVM_DESKTOP_HTTP)
    const FVM_DesktopBackgroundSession *background = navigation->background;
    FVM_DesktopTransferFetch worker = background ? background->options.fetch : 0;
    FVM_DesktopFetch direct = navigation->policy->fetch;
    const void *userdata = background ? background->options.userdata : navigation->policy->userdata;
    fvm_desktop_network_policy_init(&data->policy);
#ifdef FVM_DESKTOP_SOCKET_HTTP
    if (worker == fvm_desktop_socket_transfer_policy || (!background && direct == fvm_desktop_socket_fetch_policy))
    {
        if (userdata)
        {
            data->policy = *(const FVM_DesktopHTTPPolicy *)userdata;
            return fvm_desktop_socket_transfer_data;
        }
    }
    else if (worker == fvm_desktop_socket_transfer_fetch || (!background && direct == fvm_desktop_socket_fetch))
    {
        const FVM_SocketHTTPOptions *options = (const FVM_SocketHTTPOptions *)userdata;
        if (options)
        {
            data->policy.connect_ms = options->connect_ms;
            data->policy.total_ms = options->total_ms;
            data->policy.ca_file = options->ca_file;
        }
        return fvm_desktop_socket_transfer_data;
    }
#else
    if (worker == fvm_desktop_http_transfer_policy || (!background && direct == fvm_desktop_http_fetch_policy))
    {
        if (userdata)
        {
            data->policy = *(const FVM_DesktopHTTPPolicy *)userdata;
            return fvm_desktop_http_transfer_data;
        }
    }
    else if (worker == fvm_desktop_http_transfer_fetch || (!background && direct == fvm_desktop_http_fetch))
    {
        data->curl_default_get = data->request.method == FVM_AVM1_DATA_GET;
        return fvm_desktop_http_transfer_data;
    }
#endif
#else
    (void)navigation;
    (void)data;
#endif
    return 0;
}


/* EN: Copy all borrowed POST payload bytes into the request's one native allocation.
 * RU: Скопировать тело и заголовки POST в один нативный буфер запроса. */
static FVM_Result copy_post(FVM_DesktopRequest *request, const FVM_AVM1DataRequestInfo *info)
{
    FVM_AVM1DataHeader *headers;
    unsigned int i;
    size_t size = info->body_size + info->header_count * sizeof(*headers);
    char *bytes;
    for (i = 0; i < info->header_count; ++i)
    {
        size += strlen(info->headers[i].name) + strlen(info->headers[i].value) + 2;
    }
    headers = (FVM_AVM1DataHeader *)malloc(size ? size : 1);
    if (!headers)
    {
        return FVM_OUT_OF_MEMORY;
    }
    request->payload = headers;
    request->http.request = *info;
    request->http.request.url = request->url;
    request->http.request.headers = headers;
    bytes = (char *)(headers + info->header_count);
    request->http.request.body = bytes;
    if (info->body_size)
    {
        memcpy(bytes, info->body, info->body_size);
        bytes += info->body_size;
    }
    for (i = 0; i < info->header_count; ++i)
    {
        headers[i].name = bytes;
        strcpy(bytes, info->headers[i].name);
        bytes += strlen(bytes) + 1;
        headers[i].value = bytes;
        strcpy(bytes, info->headers[i].value);
        bytes += strlen(bytes) + 1;
    }
    return FVM_OK;
}


/* EN: Prepare an HTTP worker for an observed request, or retain legacy GET routing for custom hosts.
 * RU: Подготовить HTTP-поток для наблюдаемого запроса, сохранив прежний GET у внешних поставщиков. */
static FVM_Result prepare_http(FVM_DesktopRequest *request, const FVM_DesktopNavigation *navigation,
    const FVM_AVM1DataRequestInfo *info)
{
    int post = info && info->method == FVM_AVM1_DATA_POST;
    request->stream_body = info && info->struct_size >= sizeof(*info) &&
        (info->flags & FVM_AVM1_DATA_STREAM_BODY);
    if (info && info->struct_size >= sizeof(*info) && (info->flags & FVM_AVM1_DATA_RTMP_MEDIA))
    {
#ifdef FVM_DESKTOP_RTMP_LOOPBACK
        if (info->method == FVM_AVM1_DATA_GET && request->serial && request->stream_body &&
            rtmp_navigation_allowed(navigation) && !strcmp(request->base, navigation->initial_base) &&
            fvm_rtmp_target(request->url, strlen(request->url), 1, navigation->rtmp_endpoint))
        {
            request->http_fetch = fvm_desktop_rtmp_transfer;
            request->rtmp_endpoint = navigation->rtmp_endpoint;
            return FVM_OK;
        }
#endif
        return FVM_UNSUPPORTED;
    }
    if ((post || request->serial || request->observer) && !navigation->managed &&
        (remote_request(request->url, 1) || remote_request(request->base, 1)))
    {
        request->http.request.method = post ? FVM_AVM1_DATA_POST : FVM_AVM1_DATA_GET;
        request->http.request.flags = info ? info->flags : 0U;
        request->http_fetch = data_http_backend(navigation, &request->http);
        if (request->http_fetch && post)
        {
            return copy_post(request, info);
        }
    }
    return post ? FVM_UNSUPPORTED : FVM_OK;
}


/* EN: Override the worker's provider and userdata while keeping its native byte budget.
 * RU: Заменить поставщика и userdata рабочего потока, сохранив его лимит байтов. */
static const FVM_DesktopTransferOptions *data_worker_options(FVM_DesktopBackgroundSession *background,
    FVM_DesktopRequest *request, FVM_DesktopTransferOptions *out)
{
    if (!request->http_fetch)
    {
        return 0;
    }
    *out = background->options;
    out->fetch = request->http_fetch;
    out->userdata = &request->http;
#ifdef FVM_DESKTOP_RTMP_LOOPBACK
    if (request_is_rtmp(request))
    {
        out->userdata = (void *)request->rtmp_endpoint;
        if (out->max_bytes > FVM_DESKTOP_RTMP_MAX_FLV_BYTES)
        {
            out->max_bytes = FVM_DESKTOP_RTMP_MAX_FLV_BYTES;
        }
    }
#endif
    return out;
}


/* EN: Read one retained HTTP request through the selected provider and optional worker policy.
 * RU: Прочитать сохранённый запрос HTTP через выбранного поставщика с возможным worker. */
static FVM_Result read_request_http(FVM_DesktopNavigation *navigation, FVM_DesktopRequest *request,
                                   FVM_DesktopWrite write, void *userdata, char *resolved, size_t capacity)
{
    if (navigation->background)
    {
        FVM_DesktopTransferOptions options;
        return background_read(request->url, request->base, write, userdata, resolved, capacity, navigation->background,
            data_worker_options(navigation->background, request, &options));
    }
    return request->http_fetch(request->url, request->base, write, userdata, resolved, capacity, 0, &request->http);
}
