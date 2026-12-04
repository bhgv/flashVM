/* Internal common redirect orchestration, bounded header extraction and provider bridge. */
#ifndef FVM_HTTP_REDIRECT_H
#define FVM_HTTP_REDIRECT_H
#include "http_policy.h"
#include "http_data.h"
#include "socket_url.h"


/* One response's metadata is owned by the synchronous chain, never shared with VM objects. */
typedef struct FVM_HTTPResponse
{
    int status;        /* Final or current informational HTTP status. */
    int location_seen; /* Single Location only; duplicates never silently choose a destination. */
    char location[FVM_DESKTOP_MAX_LOCATION + 1]; /* Bounded raw URI reference for one hop. */
    size_t header_bytes;                         /* Aggregate curl header accounting, reset only for the next hop. */
    unsigned int fields;                         /* Aggregate metadata work including informational response blocks. */
} FVM_HTTPResponse;


/* One transport hop must deliver only successful final body bytes; redirect bodies are discarded.
 * A redirect returns OK with status/Location and no body. Caller owns every descriptor. */
typedef FVM_Result (*FVM_HTTPHop)(const FVM_SocketURL *url,
                                  FVM_DesktopWrite write,
                                  void *sink,
                                  const FVM_DesktopHTTPPolicy *policy,
                                  const FVM_NetControl *control,
                                  FVM_HTTPResponse *response,
                                  const FVM_AVM1DataRequestInfo *post);


/* EN: Return nonzero for the five redirect status codes understood by both transports.
 * RU: Вернуть ненулевое значение для пяти кодов переадресации, общих для обоих транспортов. */
int fvm_http_redirect_status(int status);


/* EN: Return a final response status for AVM1, or zero when no final response arrived.
 * RU: Вернуть итоговый статус для AVM1 либо ноль, если итоговый ответ не пришёл. */
unsigned int fvm_http_data_status(int status);


/* Validate/copy exactly one Location reference; no implicit list splitting or embedded controls. */
int fvm_http_redirect_location(FVM_HTTPResponse *response, const char *value, size_t size);


/* Parse one counted CRLF curl header line; no input pointer is retained. */
int fvm_http_redirect_header(FVM_HTTPResponse *response, const char *bytes, size_t size);


/* EN: Fetch reference against base through hop using policy and borrowed control. Deliver
 * final body to write with sink, then store the canonical URL in resolved (capacity bytes).
 * The optional native data request receives the last attempted hop's final status. Reissue
 * POST only for same-origin 307/308. A 301/302/303 switches to GET. The entire chain uses
 * one deadline and rejects TLS downgrade. No parameters are retained after return.
 * RU: Разрешить reference от base и выполнить запросы через hop по policy с учётом control.
 * Передать тело итогового ответа в write с sink, затем записать адрес в resolved (capacity байт).
 * Необязательный data получает итоговый статус последней попытки. Повторить POST можно
 * только для 307/308 в пределах источника, а 301/302/303 переключают метод на GET.
 * У всей цепочки общий срок, переход с TLS на HTTP отклоняется. Параметры не сохраняются. */
FVM_Result fvm_http_redirect_fetch(const char *reference,
                                   const char *base,
                                   FVM_DesktopWrite write,
                                   void *sink,
                                   char *resolved,
                                   size_t capacity,
                                   const FVM_DesktopHTTPPolicy *policy,
                                   const FVM_NetControl *control,
                                   FVM_HTTPHop hop,
                                   FVM_DesktopHTTPData *data);
#endif
