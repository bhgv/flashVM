/* Copyright (c) 2026 bhgv
 * EN: Keep an owned native data request alive until its HTTP worker has finished.
 * RU: Удержание нативного запроса данных до завершения рабочего потока HTTP.
 */
#ifndef FVM_DESKTOP_HTTP_DATA_H
#define FVM_DESKTOP_HTTP_DATA_H /* Private desktop-provider contract. */
#include "http_policy.h"
#include "transfer.h"
#include "flashvm/avm1_data.h"


/* EN: The owner copies all inputs before dispatch. The worker publishes status before it exits.
 * RU: Владелец копирует входные данные до запуска. Поток публикует статус перед выходом. */
typedef struct FVM_DesktopHTTPData
{
    FVM_DesktopHTTPPolicy policy;         /* Copied time/redirect bounds and borrowed CA file. */
    FVM_AVM1DataRequestInfo request;       /* Prevalidated outgoing request with copied body and headers. */
    unsigned int status;                   /* Owner reads only after worker completion or join. */
    int video_policy_granted;              /* Final HTTP response was admitted by a verified master policy. */
    int standalone_file;                  /* Native FileReference adapter, not browser origin policy. / Автономная файловая служба. */
    int curl_default_get;                  /* Use the original libcurl GET rules when no policy was supplied. */
} FVM_DesktopHTTPData;


/* EN: Fetch the request held in userdata via native TCP or TLS, with the supplied cancellation bridge.
 * RU: Выполнить запрос из userdata через нативный TCP или TLS с заданным обработчиком отмены. */
FVM_Result fvm_desktop_socket_transfer_data(const char *, const char *, FVM_DesktopWrite, void *, char *, size_t,
    const FVM_NetControl *, void *);


/* EN: Fetch the request held in userdata via libcurl and publish its status before returning.
 * RU: Выполнить запрос из userdata через libcurl, записать статус до возврата. */
FVM_Result fvm_desktop_http_transfer_data(const char *, const char *, FVM_DesktopWrite, void *, char *, size_t,
    const FVM_NetControl *, void *);
#endif
