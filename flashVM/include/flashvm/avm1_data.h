/* Copyright (c) 2026 bhgv
 * EN: Owner-thread transport bridge for ActionScript XML and LoadVars requests.
 * RU: Интерфейс транспорта XML и LoadVars для потока-владельца ActionScript.
 */
#ifndef FLASHVM_AVM1_DATA_H
#define FLASHVM_AVM1_DATA_H /* C89 AVM1 data request declarations. */
#include "value.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_AVM1_DATA_PROGRESS 0U /* Update received byte count while a request is pending. */
#define FVM_AVM1_DATA_COMPLETE 1U /* Deliver a successful counted response, including an empty body. */
#define FVM_AVM1_DATA_FAILED 2U   /* Deliver undefined to the destination's onData handler. */
#define FVM_AVM1_DATA_HTTP_STATUS 3U /* Deliver an HTTP status before the terminal body event. */
#define FVM_AVM1_DATA_CHUNK 4U       /* Deliver the next consecutive binary chunk before completion. */
#define FVM_AVM1_DATA_FINAL_URL 5U   /* Deliver the host's canonical response location before COMPLETE. */
#define FVM_AVM1_DATA_MEDIA_POLICY_URL 6U /* Deliver the canonical final URL with a verified pixel-access grant. */
#define FVM_AVM1_DATA_GET 0U          /* Fetch without a body or custom request headers. */
#define FVM_AVM1_DATA_POST 1U         /* Submit a counted body and its headers. */
#define FVM_AVM1_DATA_STREAM_BODY 1U /* Host may deliver raw body chunks while a GET is pending. */
#define FVM_AVM1_DATA_RTMP_MEDIA 2U   /* Opt-in worker GET of FLV from an admitted local RTMP URL. */
#define FVM_AVM1_DATA_MEDIA_POLICY 4U /* This progressive video requests cross-domain pixel access. */
#define FVM_AVM1_DATA_MAX_HEADERS 32U /* Maximum custom header count including Content-Type. */
#define FVM_AVM1_DATA_MAX_HEADER_NAME 128U  /* Limit one terminated name in an outgoing request. */
#define FVM_AVM1_DATA_MAX_HEADER_VALUE 4096U /* Limit one terminated value in an outgoing request. */
#define FVM_AVM1_DATA_MAX_HTTP_STATUS 599U   /* Largest reportable HTTP response code. */


/* EN: Borrow one validated HTTP header through the request callback.
 * RU: Заимствовать проверенный заголовок HTTP на время обработчика запроса. */
typedef struct FVM_AVM1DataHeader
{
    const char *name;  /* Nonempty, terminated HTTP token. */
    const char *value; /* Terminated value without HTTP control characters. */
} FVM_AVM1DataHeader;


/* EN: Describe a GET or POST accepted on the context owner. The entire view is borrowed.
 * RU: Описать GET или POST в потоке-владельце контекста. Все поля заимствованы. */
typedef struct FVM_AVM1DataRequestInfo
{
    size_t struct_size;                   /* Size of this version of the view. */
    const char *url;                       /* URL bytes without embedded NUL. */
    size_t url_size;                       /* Number of URL bytes to copy. */
    unsigned int method;                   /* FVM_AVM1_DATA_GET or FVM_AVM1_DATA_POST. */
    const void *body;                      /* Borrowed body, null for GET. */
    size_t body_size;                      /* Exact body byte count. */
    const FVM_AVM1DataHeader *headers;     /* Borrowed validated POST headers, including Content-Type. */
    unsigned int header_count;             /* Header entries, zero for GET. */
    unsigned int flags;                    /* Optional delivery capabilities such as STREAM_BODY. */
} FVM_AVM1DataRequestInfo;

/* [GC:] EN: Accept a queued GET on the owner thread. Copy url and pin the borrowed destination
 * before retaining either. Keep serial and pass it to fvm_avm1_data_update after the callback returns.
 * RU: Принять GET в очередь потока-владельца. Для удержания скопировать url и закрепить destination.
 * Сохранить serial и передать его fvm_avm1_data_update после выхода из callback. */
typedef FVM_Result (*FVM_AVM1DataRequest)(FVM_Context *, FVM_Object *, const char *, size_t, unsigned long, void *);


/* [GC:] EN: Queue a request view, copying retained bytes and pinning the destination.
 * Report status and data using its nonzero serial from the owner thread after return.
 * RU: Поставить запрос в очередь, скопировав удерживаемые байты и закрепив получателя.
 * Доставить статус и данные после выхода в потоке-владельце с тем же ненулевым serial. */
typedef FVM_Result (*FVM_AVM1DataRequestEx)(FVM_Context *, FVM_Object *, const FVM_AVM1DataRequestInfo *,
    unsigned long, void *);


/* EN: Set a context's GET request sink, borrowing userdata until replaced. Null disables requests.
 * Call on the owner thread. Does not cancel previously queued requests.
 * RU: Назначить получатель GET, userdata заимствуется до замены. Null отключает новые запросы.
 * Вызывать из потока-владельца. Ранее принятые запросы сохраняются. */
FVM_API FVM_Result fvm_avm1_set_data_request(FVM_Context *, FVM_AVM1DataRequest, void *);


/* EN: Replace the context's existing sink with a GET/POST sink and borrowed userdata.
 * Null callback and userdata disable acceptance. Use only from the context owner.
 * RU: Заменить обработчик контекста приёмником GET/POST с заимствованным userdata.
 * Два нулевых указателя отключают приём. Вызывать из потока-владельца. */
FVM_API FVM_Result fvm_avm1_set_data_request_ex(FVM_Context *, FVM_AVM1DataRequestEx, void *);


/* [GC:] EN: Admit direct loopback RTMP media only for the selected local root
 * movie with UseNetwork. Retain root until replaced, unbound, or context exit.
 * Null disables admission. Install the extended data sink or RTMP transport first.
 * RU: Разрешить прямой приём RTMP только для выбранного локального корня
 * с UseNetwork. Удерживать root до замены, отключения или конца контекста.
 * Ноль запрещает допуск. Сначала установите расширенный обработчик данных или транспорт RTMP. */
FVM_API FVM_Result fvm_avm1_enable_local_rtmp(FVM_Context *context, FVM_Object *root);


/* [GC:] EN: Bind one exact RTMP application endpoint instead of the default
 * numeric loopback grant. Copy endpoint on the owner thread. Root and
 * transport restrictions match fvm_avm1_enable_local_rtmp.
 * RU: Разрешить один адрес приложения RTMP вместо числового loopback.
 * Скопировать endpoint в потоке владельца. Остальные условия соответствуют
 * fvm_avm1_enable_local_rtmp. */
FVM_API FVM_Result fvm_avm1_enable_rtmp_endpoint(FVM_Context *context, FVM_Object *root, const char *endpoint);


/* [GC:] EN: Encode one MovieClip's enumerable timeline fields for legacy GetURL2.
 * POST returns a context-owned form body. GET appends fields to the counted URL.
 * Use a FVM_AVM1_URL_METHOD_GET or FVM_AVM1_URL_METHOD_POST selector on the context owner.
 * RU: Закодировать перечислимые поля MovieClip для прежнего GetURL2.
 * POST возвращает тело формы в памяти контекста. GET дописывает поля в URL заданной длины.
 * Передать FVM_AVM1_URL_METHOD_GET или FVM_AVM1_URL_METHOD_POST из потока-владельца. */
FVM_API FVM_Result fvm_avm1_encode_movie_variables(FVM_Context *, FVM_Object *, const FVM_Value *,
    unsigned int, FVM_Value *);


/* [GC:] EN: Update a pinned destination and serial at an owner-thread safe point. For COMPLETE,
 * bytes and size specify borrowed UTF-8 for XML and LoadVars or binary FLV, MP3 or AMF0.
 * For PROGRESS/FAILED, bytes is null and size
 * is the received count. For HTTP_STATUS, bytes is null and size is the status code.
 * For CHUNK, bytes and size are the next nonempty part of a STREAM_BODY response.
 * COMPLETE still carries the full body, including every previously delivered byte.
 * FINAL_URL supplies a nonempty counted location without NUL. The trusted owner
 * reports the final URL or local path after resolution and redirects. A Sound's
 * metadata is accessible only when its admitted origin allows the read.
 * MEDIA_POLICY_URL replaces FINAL_URL for a progressive video whose
 * MEDIA_POLICY request was admitted by the final origin's policy for the
 * same request source. Only send one of these phases per serial.
 * Stale or completed serials return FVM_NOT_FOUND without calling script.
 * RU: Обновить закреплённый destination и serial из потока-владельца вне callback транспорта.
 * Для COMPLETE bytes и size задают заимствованный UTF-8 для XML и LoadVars
 * или двоичное тело FLV, MP3 или AMF0. Для PROGRESS/FAILED bytes равен
 * null, size задаёт число принятых байтов. Для HTTP_STATUS size задаёт код при null bytes.
 * Для CHUNK bytes и size задают очередную непустую часть ответа STREAM_BODY.
 * COMPLETE по-прежнему передаёт всё тело, включая уже переданные байты.
 * FINAL_URL передаёт непустой адрес с длиной без NUL. Доверенный владелец сообщает
 * конечный URL или локальный путь после разрешения адреса и перенаправлений.
 * Метаданные Sound доступны только при разрешённом происхождении.
 * MEDIA_POLICY_URL заменяет FINAL_URL для порционного видео, если конечный
 * источник разрешил MEDIA_POLICY вызывающему домену. Передать одну из фаз на serial.
 * Просроченный serial возвращает FVM_NOT_FOUND. */
FVM_API FVM_Result fvm_avm1_data_update(FVM_Context *, FVM_Object *, unsigned long, unsigned int, const void *, size_t);
#ifdef __cplusplus
}
#endif
#endif
