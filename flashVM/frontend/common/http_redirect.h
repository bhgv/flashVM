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
    int policy_header_seen; /* X-Permitted-Cross-Domain-Policies is a singleton. */
    int policy_forbidden;   /* Deny permission for none, an invalid value or a duplicate. */
    int capture_peer;       /* Set before a policy hop to capture its numeric peer. */
    const char *pinned_peer; /* Optional borrowed numeric peer for a resource hop. */
    char peer[FVM_NET_PEER_HOST_BYTES]; /* Numeric address written by the policy hop. */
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


/* EN: Compare scheme, canonical host and port of two borrowed URL records.
 * RU: Сравнить схему, канонический узел и порт двух заимствованных адресов. */
int fvm_http_same_origin(const FVM_SocketURL *, const FVM_SocketURL *);


/* EN: Select legacy curl GET only for local or same-origin movie provenance.
 * RU: Сохранить прежний GET curl для локального фильма или своего источника. */
int fvm_http_legacy_data_url(const char *reference, const char *base);


/* EN: Record a policy header value (possibly padded) in the current response.
 * RU: Записать значение заголовка политики с возможным отступом в текущий ответ. */
void fvm_http_policy_control_header(FVM_HTTPResponse *, const char *, size_t);


/* EN: Verify the root URL policy of target for source and optional request headers.
 * Return OK and copy the serving numeric peer only after complete authorization.
 * RU: Проверить корневую политику target для source и заголовков запроса.
 * После полного допуска вернуть OK и скопировать числовой адрес узла политики. */
FVM_Result fvm_http_authorize_data(const FVM_SocketURL *source, const FVM_SocketURL *target,
    const FVM_DesktopHTTPPolicy *limits, const FVM_NetControl *control, FVM_HTTPHop hop,
    const FVM_AVM1DataRequestInfo *post, char peer[FVM_NET_PEER_HOST_BYTES]);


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
