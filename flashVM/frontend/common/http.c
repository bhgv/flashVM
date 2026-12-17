/* Optional synchronous HTTP(S) transport with explicit transfer/status/ownership checks. */
#include "http.h"
#include "http_redirect.h"
#include <curl/curl.h>
#include <stdio.h>
#include <string.h>


/* Stack-owned forwarding state; no callback pointer outlives curl_easy_perform. */
typedef struct FVM_HTTPWrite
{
    FVM_DesktopWrite write;        /* Borrowed bounded consumer. */
    void *userdata;                /* Borrowed consumer state. */
    const FVM_NetControl *control; /* Borrowed, thread-safe cancellation callback. */
    FVM_HTTPResponse *response;    /* Optional owner-supplied policy-hop metadata. */
    int redirect_ready;            /* Header callback deliberately aborts before a redirect body. */
    FVM_Result status;             /* First consumer error survives curl's generic write failure. */
} FVM_HTTPWrite;


/* Translate libcurl's item counts without overflow or truncation. */
static size_t http_write(char *bytes, size_t width, size_t count, void *userdata)
{
    FVM_HTTPWrite *state = (FVM_HTTPWrite *)userdata;
    size_t size;
    if (width && count > (size_t)-1 / width)
    {
        state->status = FVM_INVALID_ARGUMENT;
        return 0;
    }
    if (state->control && state->control->cancelled && state->control->cancelled(state->control->userdata))
    {
        state->status = FVM_ERROR;
        return 0;
    }
    size = width * count;
    if (state->response && (state->response->status < FVM_DESKTOP_HTTP_SUCCESS_MIN ||
                            state->response->status >= FVM_DESKTOP_HTTP_SUCCESS_END))
    {
        return size; /* Failed/redirect representations are never resource payloads. */
    }
    if (state->response && state->response->pinned_peer && state->response->policy_forbidden)
    {
        state->status = FVM_UNSUPPORTED;
    }
    if (state->status != FVM_OK)
    {
        return 0;
    }
    state->status = state->write(bytes, size, state->userdata);
    return state->status == FVM_OK ? size : 0;
}


/* libcurl invokes progress periodically even while waiting for response bytes. */
static int http_progress(
    void *userdata, curl_off_t download_total, curl_off_t downloaded, curl_off_t upload_total, curl_off_t uploaded)
{
    FVM_HTTPWrite *state = (FVM_HTTPWrite *)userdata;
    (void)download_total;
    (void)downloaded;
    (void)upload_total;
    (void)uploaded;
    return state->control && state->control->cancelled && state->control->cancelled(state->control->userdata);
}


/* Abort at complete redirect headers: the shared loop opens the next hop, not libcurl. */
static size_t http_policy_header(char *bytes, size_t width, size_t count, void *userdata)
{
    FVM_HTTPWrite *state = (FVM_HTTPWrite *)userdata;
    size_t size;
    if (width && count > (size_t)-1 / width)
    {
        return 0;
    }
    size = width * count;
    if (!fvm_http_redirect_header(state->response, bytes, size))
    {
        state->status = FVM_ERROR;
        return 0;
    }
    if (size == 2 && fvm_http_redirect_status(state->response->status))
    {
        if (!state->response->location_seen)
        {
            state->status = FVM_ERROR;
        }
        else
        {
            state->redirect_ready = 1;
        }
        return 0; /* Expected CURLE_WRITE_ERROR only when redirect_ready is true. */
    }
    return size;
}


/* EN: Attach validated POST headers and a counted body for one libcurl transfer.
 * RU: Установить проверенные заголовки POST и тело заданной длины на одну передачу libcurl. */
static FVM_Result http_post(CURL *easy, const FVM_AVM1DataRequestInfo *post, struct curl_slist **headers)
{
    unsigned int i;
    for (i = 0; i < post->header_count; ++i)
    {
        char line[FVM_AVM1_DATA_MAX_HEADER_NAME + FVM_AVM1_DATA_MAX_HEADER_VALUE + 3U];
        const FVM_AVM1DataHeader *header = &post->headers[i];
        struct curl_slist *next;
        strcpy(line, header->name);
        strcat(line, *header->value ? ": " : ";");
        strcat(line, header->value);
        next = curl_slist_append(*headers, line);
        if (!next)
        {
            return FVM_OUT_OF_MEMORY;
        }
        *headers = next;
    }
    if (curl_easy_setopt(easy, CURLOPT_POST, 1L) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_POSTFIELDS, post->body ? (const char *)post->body : "") != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_POSTFIELDSIZE, (long)post->body_size) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_HTTPHEADER, *headers) != CURLE_OK)
    {
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN: Pin this curl handle to a vetted numeric address without changing its
 * URL, Host header or TLS name. The caller frees the returned connection list.
 * RU: Закрепить curl за проверенным числовым адресом без изменения URL, Host
 * или имени TLS. Список маршрутов освобождает вызывающая сторона. */
static struct curl_slist *http_pin(CURL *easy, const char *address)
{
    char route[FVM_NET_PEER_HOST_BYTES + sizeof("::[]:")];
    struct curl_slist *entries;
    if (strchr(address, ':'))
    {
        sprintf(route, "::[%s]:", address);
    }
    else
    {
        sprintf(route, "::%s:", address);
    }
    entries = curl_slist_append(0, route);
    if (entries && curl_easy_setopt(easy, CURLOPT_CONNECT_TO, entries) != CURLE_OK)
    {
        curl_slist_free_all(entries);
        return 0;
    }
    return entries;
}


/* Independent handles and balanced global references preserve embedding-host curl ownership. */
static FVM_Result http_fetch(const char *reference,
                             const char *base,
                             FVM_DesktopWrite write,
                             void *write_userdata,
                             char *resolved,
                             size_t capacity,
                             const FVM_NetControl *control,
                             const FVM_DesktopHTTPPolicy *policy,
                             FVM_HTTPResponse *response_metadata,
                             const FVM_AVM1DataRequestInfo *post)
{
    CURLU *url = 0;
    CURL *easy = 0;
    struct curl_slist *headers = 0, *route = 0;
    char *canonical = 0, *scheme = 0;
    long response = 0;
    FVM_Result result = FVM_ERROR;
    FVM_HTTPWrite state;
    if (!reference || !*reference || !write || !resolved || !capacity)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (control && control->cancelled && control->cancelled(control->userdata))
    {
        return FVM_ERROR;
    }
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK)
    {
        return FVM_ERROR;
    }
    url = curl_url();
    if (!url)
    {
        result = FVM_OUT_OF_MEMORY;
        goto cleanup;
    }
    /* An absolute reference overrides a non-HTTP embedded/local provenance label. */
    if (!strstr(reference, "://") && base && curl_url_set(url, CURLUPART_URL, base, 0) != CURLUE_OK)
    {
        goto cleanup;
    }
    if (curl_url_set(url, CURLUPART_URL, reference, 0) != CURLUE_OK ||
        curl_url_get(url, CURLUPART_SCHEME, &scheme, 0) != CURLUE_OK ||
        (strcmp(scheme, "http") && strcmp(scheme, "https")) ||
        curl_url_get(url, CURLUPART_URL, &canonical, 0) != CURLUE_OK || strlen(canonical) >= capacity)
    {
        goto cleanup;
    }
    easy = curl_easy_init();
    if (!easy)
    {
        result = FVM_OUT_OF_MEMORY;
        goto cleanup;
    }
    state.control = control;
    state.write = write;
    state.userdata = write_userdata;
    state.status = FVM_OK;
    state.response = response_metadata;
    state.redirect_ready = 0;
    /* Check every setting: a rejected option must not silently weaken the request. */
    if (curl_easy_setopt(easy, CURLOPT_URL, canonical) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_WRITEFUNCTION, http_write) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_WRITEDATA, &state) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_XFERINFOFUNCTION, http_progress) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_XFERINFODATA, &state) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_NOPROGRESS, control && control->cancelled ? 0L : 1L) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_NOSIGNAL, 1L) != CURLE_OK ||
        curl_easy_setopt(easy,
                         CURLOPT_CONNECTTIMEOUT_MS,
                         policy ? (long)policy->connect_ms : FVM_DESKTOP_HTTP_CONNECT_MS) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_TIMEOUT_MS, policy ? (long)policy->total_ms : FVM_DESKTOP_HTTP_TOTAL_MS) !=
            CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_FOLLOWLOCATION, 0L) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_SSL_VERIFYPEER, 1L) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_SSL_VERIFYHOST, 2L) != CURLE_OK)
    {
        goto cleanup;
    }
    if (response_metadata && (curl_easy_setopt(easy, CURLOPT_HEADERFUNCTION, http_policy_header) != CURLE_OK ||
                              curl_easy_setopt(easy, CURLOPT_HEADERDATA, &state) != CURLE_OK))
    {
        goto cleanup;
    }
    if (policy && (curl_easy_setopt(easy, CURLOPT_PROXY, "") != CURLE_OK ||
                   (policy->ca_file && curl_easy_setopt(easy, CURLOPT_CAINFO, policy->ca_file) != CURLE_OK)))
    {
        goto cleanup;
    }
    if (response_metadata && response_metadata->pinned_peer)
    {
        route = http_pin(easy, response_metadata->pinned_peer);
        if (!route)
        {
            goto cleanup;
        }
    }
    if (post)
    {
        result = http_post(easy, post, &headers);
        if (result != FVM_OK)
        {
            goto cleanup;
        }
        result = FVM_ERROR;
    }
    if (curl_easy_perform(easy) != CURLE_OK || state.status != FVM_OK)
    {
        result = state.redirect_ready && state.status == FVM_OK ? FVM_OK
                                                                : (state.status != FVM_OK ? state.status : FVM_ERROR);
        if (control && control->cancelled && control->cancelled(control->userdata))
        {
            result = FVM_ERROR;
        }
        goto cleanup;
    }
    if (curl_easy_getinfo(easy, CURLINFO_RESPONSE_CODE, &response) != CURLE_OK ||
        response < FVM_DESKTOP_HTTP_SUCCESS_MIN || response >= FVM_DESKTOP_HTTP_SUCCESS_END)
    {
        goto cleanup;
    }
    if (control && control->cancelled && control->cancelled(control->userdata))
    {
        goto cleanup;
    }
    if (response_metadata && response_metadata->pinned_peer && response_metadata->policy_forbidden)
    {
        result = FVM_UNSUPPORTED;
        goto cleanup;
    }
    if (response_metadata && response_metadata->capture_peer)
    {
        char *peer = 0;
        if (curl_easy_getinfo(easy, CURLINFO_PRIMARY_IP, &peer) != CURLE_OK || !peer || !*peer ||
            strlen(peer) >= sizeof(response_metadata->peer))
        {
            goto cleanup;
        }
        memcpy(response_metadata->peer, peer, strlen(peer) + 1U);
    }
    memcpy(resolved, canonical, strlen(canonical) + 1);
    result = FVM_OK;
cleanup:
    curl_easy_cleanup(easy);
    curl_slist_free_all(headers);
    curl_slist_free_all(route);
    curl_free(canonical);
    curl_free(scheme);
    curl_url_cleanup(url);
    curl_global_cleanup();
    return result;
}


/* Query the linked SDK rather than claiming HTTPS for a libcurl built without TLS/HTTP. */
unsigned int fvm_desktop_http_capabilities(void)
{
    const curl_version_info_data *info = curl_version_info(CURLVERSION_NOW);
    const char *const *protocol;
    unsigned int flags = FVM_DESKTOP_NETWORK_CURL;
    if (!info || !info->protocols)
    {
        return flags;
    }
    for (protocol = info->protocols; *protocol; ++protocol)
    {
        if (!strcmp(*protocol, "http"))
        {
            flags |= FVM_DESKTOP_NETWORK_HTTP;
        }
        if (!strcmp(*protocol, "https") && (info->features & CURL_VERSION_SSL))
        {
            flags |= FVM_DESKTOP_NETWORK_HTTPS;
        }
    }
    return flags;
}


/* Preserve the original null-userdata contract and synchronous provider ABI. */
FVM_Result fvm_desktop_http_fetch(const char *reference,
                                  const char *base,
                                  FVM_DesktopWrite write,
                                  void *write_userdata,
                                  char *resolved,
                                  size_t capacity,
                                  void *userdata)
{
    if (userdata)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return http_fetch(reference, base, write, write_userdata, resolved, capacity, 0, 0, 0, 0);
}


/* Additive controlled entrypoint; the callback state remains borrowed until return. */
FVM_Result fvm_desktop_http_fetch_controlled(const char *reference,
                                             const char *base,
                                             FVM_DesktopWrite write,
                                             void *write_userdata,
                                             char *resolved,
                                             size_t capacity,
                                             void *userdata)
{
    return http_fetch(
        reference, base, write, write_userdata, resolved, capacity, (const FVM_NetControl *)userdata, 0, 0, 0);
}


/* Older libcurl global-init/cleanup APIs cannot safely execute on an arbitrary worker. */
FVM_Result fvm_desktop_http_transfer_fetch(const char *reference,
                                           const char *base,
                                           FVM_DesktopWrite write,
                                           void *write_userdata,
                                           char *resolved,
                                           size_t capacity,
                                           const FVM_NetControl *control,
                                           void *userdata)
{
    if (!fvm_desktop_http_background_supported())
    {
        return FVM_UNSUPPORTED;
    }
    if (userdata)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return http_fetch(reference, base, write, write_userdata, resolved, capacity, control, 0, 0, 0);
}


/* Owner-thread metadata check also lets an IDE avoid unsupported older libcurl worker APIs. */
int fvm_desktop_http_background_supported(void)
{
#ifdef CURL_VERSION_THREADSAFE
    const curl_version_info_data *info = curl_version_info(CURLVERSION_NOW);
    return info && (info->features & CURL_VERSION_THREADSAFE) &&
           (fvm_desktop_http_capabilities() & FVM_DESKTOP_NETWORK_HTTP);
#else
    return 0;
#endif
}


/* One libcurl hop shares the strict resolver, cancellation and policy budgets with native TCP. */
static FVM_Result http_policy_hop(const FVM_SocketURL *url,
                                  FVM_DesktopWrite write,
                                  void *sink,
                                  const FVM_DesktopHTTPPolicy *policy,
                                  const FVM_NetControl *control,
                                  FVM_HTTPResponse *response,
                                  const FVM_AVM1DataRequestInfo *post)
{
    char resolved[FVM_DESKTOP_MAX_LOCATION + 1];
    return http_fetch(url->canonical, 0, write, sink, resolved, sizeof(resolved), control, policy, response, post);
}


/* Synchronous explicit policy leaves the original no-redirect callback contract intact. */
FVM_Result fvm_desktop_http_fetch_policy(const char *reference,
                                         const char *base,
                                         FVM_DesktopWrite write,
                                         void *sink,
                                         char *resolved,
                                         size_t capacity,
                                         void *userdata)
{
    return fvm_http_redirect_fetch(
        reference, base, write, sink, resolved, capacity, (const FVM_DesktopHTTPPolicy *)userdata, 0, http_policy_hop, 0);
}


/* Keep old libcurl global-init restrictions on every new worker entrypoint as well. */
FVM_Result fvm_desktop_http_transfer_policy(const char *reference,
                                            const char *base,
                                            FVM_DesktopWrite write,
                                            void *sink,
                                            char *resolved,
                                            size_t capacity,
                                            const FVM_NetControl *control,
                                            void *userdata)
{
    if (!fvm_desktop_http_background_supported())
    {
        return FVM_UNSUPPORTED;
    }
    return fvm_http_redirect_fetch(reference,
                                   base,
                                   write,
                                   sink,
                                   resolved,
                                   capacity,
                                   (const FVM_DesktopHTTPPolicy *)userdata,
                                   control,
                                   http_policy_hop, 0);
}


/* EN/RU: See http_data.h. / См. http_data.h. */
FVM_Result fvm_desktop_http_transfer_data(const char *reference, const char *base, FVM_DesktopWrite write,
    void *sink, char *resolved, size_t capacity, const FVM_NetControl *control, void *userdata)
{
    FVM_DesktopHTTPData *data = (FVM_DesktopHTTPData *)userdata;
    data->video_policy_granted = 0;
    if (control && !fvm_desktop_http_background_supported())
    {
        return FVM_UNSUPPORTED;
    }
    if (data->curl_default_get && fvm_http_legacy_data_url(reference, base))
    {
        FVM_HTTPResponse response;
        FVM_Result result;
        memset(&response, 0, sizeof(response));
        result = http_fetch(reference, base, write, sink, resolved, capacity, control, 0, &response, 0);
        data->status = fvm_http_data_status(response.status);
        return result == FVM_OK && fvm_http_redirect_status(response.status) ? FVM_ERROR : result;
    }
    return fvm_http_redirect_fetch(reference, base, write, sink, resolved, capacity, &data->policy, control,
        http_policy_hop, data);
}
