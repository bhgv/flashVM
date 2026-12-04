/* Copyright (c) 2026 bhgv
 * EN: Receive bounded RTMP on granted endpoints without proxies or redirects.
 * RU: Получать ограниченную передачу RTMP по разрешённым адресам без прокси и переадресации.
 */
#include "rtmp.h"
#include "http.h"
#include "../../src/standard/connection/rtmp_uri.h"
#include <curl/curl.h>
#include <string.h>


/* EN: Sink and cancellation retained only for one CURL transfer.
 * RU: Приёмник и отмена заимствованы только на одну передачу CURL. */
typedef struct FVM_DesktopRTMP
{
    FVM_DesktopWrite write;         /* Worker sink, owns its bounded FLV storage. */
    void *sink;                     /* Borrowed worker state. */
    const FVM_NetControl *control;  /* Optional worker-safe cancellation. */
    FVM_Result result;              /* Exact first write failure. */
    int received;                   /* At least one nonempty chunk reached the sink. */
} FVM_DesktopRTMP;


/* EN: Observe a worker stop request. Counters are not used.
 * RU: Проверить отмену рабочего потока. Счётчики не используются. */
static int rtmp_progress(void *userdata, curl_off_t total, curl_off_t current,
    curl_off_t total_upload, curl_off_t uploaded)
{
    const FVM_DesktopRTMP *state = (const FVM_DesktopRTMP *)userdata;
    (void)total;
    (void)current;
    (void)total_upload;
    (void)uploaded;
    return state->control && state->control->cancelled && state->control->cancelled(state->control->userdata);
}


/* EN: Deliver counted FLV bytes and stop CURL on a sink or cancellation error.
 * RU: Передать принятые байты FLV и остановить CURL при ошибке приёмника или отмене. */
static size_t rtmp_write(char *bytes, size_t width, size_t count, void *userdata)
{
    FVM_DesktopRTMP *state = (FVM_DesktopRTMP *)userdata;
    size_t size;
    if (width && count > (size_t)-1 / width)
    {
        state->result = FVM_INVALID_ARGUMENT;
        return 0;
    }
    if (rtmp_progress(state, 0, 0, 0, 0))
    {
        state->result = FVM_ERROR;
        return 0;
    }
    size = width * count;
    if (size)
    {
        state->result = state->write(bytes, size, state->sink);
        state->received = 1;
    }
    return state->result == FVM_OK ? size : 0;
}


/* EN/RU: See rtmp.h. / См. rtmp.h. */
int fvm_desktop_rtmp_supported(void)
{
    const curl_version_info_data *version = curl_version_info(CURLVERSION_NOW);
    const char *const *protocol;
    if (!version || !version->protocols || !fvm_desktop_http_background_supported())
    {
        return 0;
    }
    for (protocol = version->protocols; *protocol; ++protocol)
    {
        if (!strcmp(*protocol, "rtmp"))
        {
            return 1;
        }
    }
    return 0;
}


/* EN/RU: See rtmp.h. / См. rtmp.h. */
FVM_Result fvm_desktop_rtmp_transfer(const char *reference, const char *base, FVM_DesktopWrite write,
    void *sink, char *resolved, size_t capacity, const FVM_NetControl *control, void *userdata)
{
    CURL *easy = 0;
    FVM_Result result = FVM_ERROR;
    FVM_DesktopRTMP state;
    size_t length = reference ? strlen(reference) : 0;
    (void)base;
    if (!write || !resolved || length >= capacity || !fvm_rtmp_target(reference, length, 1, (const char *)userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_desktop_rtmp_supported())
    {
        return FVM_UNSUPPORTED;
    }
    state.write = write;
    state.sink = sink;
    state.control = control;
    state.result = FVM_OK;
    state.received = 0;
    if (rtmp_progress(&state, 0, 0, 0, 0) || curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK)
    {
        return FVM_ERROR;
    }
    easy = curl_easy_init();
    if (!easy)
    {
        result = FVM_OUT_OF_MEMORY;
        goto cleanup;
    }
    if (curl_easy_setopt(easy, CURLOPT_URL, reference) != CURLE_OK ||
#if LIBCURL_VERSION_NUM >= 0x075500
        curl_easy_setopt(easy, CURLOPT_PROTOCOLS_STR, "rtmp") != CURLE_OK ||
#else
        curl_easy_setopt(easy, CURLOPT_PROTOCOLS, (long)CURLPROTO_RTMP) != CURLE_OK ||
#endif
        curl_easy_setopt(easy, CURLOPT_PROXY, "") != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_FOLLOWLOCATION, 0L) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_NOSIGNAL, 1L) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_CONNECTTIMEOUT_MS, FVM_DESKTOP_HTTP_CONNECT_MS) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_TIMEOUT_MS, FVM_DESKTOP_HTTP_TOTAL_MS) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_XFERINFOFUNCTION, rtmp_progress) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_XFERINFODATA, &state) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_NOPROGRESS, 0L) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_WRITEFUNCTION, rtmp_write) != CURLE_OK ||
        curl_easy_setopt(easy, CURLOPT_WRITEDATA, &state) != CURLE_OK)
    {
        goto cleanup;
    }
    if (curl_easy_perform(easy) == CURLE_OK && state.received && state.result == FVM_OK &&
        !rtmp_progress(&state, 0, 0, 0, 0))
    {
        memcpy(resolved, reference, length + 1U);
        result = FVM_OK;
    }
    else if (state.result != FVM_OK)
    {
        result = state.result;
    }
cleanup:
    curl_easy_cleanup(easy);
    curl_global_cleanup();
    return result;
}
