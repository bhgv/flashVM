/* Copyright (c) 2026 bhgv
 * EN: Authorize cross-origin AVM1 HTTP data against the destination's master policy.
 * RU: Допуск междоменных данных AVM1 по основной политике узла назначения.
 */
#include "http_redirect.h"
#include "../../src/standard/connection/cross_domain_policy.h"
#include <string.h>

#define FVM_HTTP_POLICY_OK 200 /* Require the complete master representation. */


/* EN: Accumulate a bounded representation in this hop's borrowed stack sink.
 * RU: Накопить представление ограниченного размера в буфере текущего запроса. */
typedef struct FVM_HTTPPolicyBody
{
    char bytes[FVM_CROSS_DOMAIN_POLICY_BYTES]; /* Complete response within the XML budget. */
    size_t size;                             /* Number of bytes already captured. */
} FVM_HTTPPolicyBody;


/* EN: Capture one counted body slice. Reject oversized input without copying it.
 * RU: Добавить очередную часть тела. Отклонить слишком большой ввод без копирования. */
static FVM_Result read_policy(const void *bytes, size_t size, void *userdata)
{
    FVM_HTTPPolicyBody *body = (FVM_HTTPPolicyBody *)userdata;
    if (size > sizeof(body->bytes) - body->size)
    {
        return FVM_UNSUPPORTED;
    }
    memcpy(body->bytes + body->size, bytes, size);
    body->size += size;
    return FVM_OK;
}


/* EN: Compare a counted ASCII HTTP field value case-insensitively with a literal.
 * RU: Сравнить значение поля HTTP ASCII с литералом без учёта регистра. */
static int equal_value(const char *value, size_t size, const char *literal)
{
    size_t i;
    if (size != strlen(literal))
    {
        return 0;
    }
    for (i = 0; i < size; ++i)
    {
        char ch = value[i];
        if (ch >= 'A' && ch <= 'Z')
        {
            ch = (char)(ch + ('a' - 'A'));
        }
        if (ch != literal[i])
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See http_redirect.h. / См. http_redirect.h. */
void fvm_http_policy_control_header(FVM_HTTPResponse *response, const char *value, size_t size)
{
    if (response->policy_header_seen)
    {
        response->policy_forbidden = 1;
        return;
    }
    response->policy_header_seen = 1;
    while (size && (*value == ' ' || *value == '\t'))
    {
        ++value;
        --size;
    }
    while (size && (value[size - 1] == ' ' || value[size - 1] == '\t'))
    {
        --size;
    }
    response->policy_forbidden = !(equal_value(value, size, "all") || equal_value(value, size, "master-only") ||
        equal_value(value, size, "by-content-type") || equal_value(value, size, "by-ftp-filename"));
}


/* EN/RU: See http_redirect.h. / См. http_redirect.h. */
FVM_Result fvm_http_authorize_data(const FVM_SocketURL *source, const FVM_SocketURL *target,
    const FVM_DesktopHTTPPolicy *limits, const FVM_NetControl *control, FVM_HTTPHop hop,
    const FVM_AVM1DataRequestInfo *post, char peer[FVM_NET_PEER_HOST_BYTES])
{
    FVM_SocketURL master;
    FVM_HTTPResponse response;
    FVM_HTTPPolicyBody body;
    FVM_CrossDomainRequest request;
    FVM_Result result;
    unsigned int i;
    int allowed;
    if (fvm_socket_url_resolve("/crossdomain.xml", target->canonical, &master) != FVM_OK)
    {
        return FVM_UNSUPPORTED;
    }
    memset(&response, 0, sizeof(response));
    memset(&request, 0, sizeof(request));
    response.capture_peer = 1;
    body.size = 0;
    request.source = source->host;
    request.secure = source->tls;
    request.destination_secure = target->tls;
    if (post)
    {
        if (post->header_count > FVM_CROSS_DOMAIN_MAX_HEADERS)
        {
            return FVM_UNSUPPORTED;
        }
        for (i = 0; i < post->header_count; ++i)
        {
            const char *name = post->headers[i].name;
            const char *value = post->headers[i].value;
            if (!(equal_value(name, strlen(name), "content-type") &&
                equal_value(value, strlen(value), "application/x-www-form-urlencoded")))
            {
                request.headers[request.header_count++] = name;
            }
        }
    }
    result = hop(&master, read_policy, &body, limits, control, &response, 0);
    if (result != FVM_OK || response.status != FVM_HTTP_POLICY_OK || response.policy_forbidden || !response.peer[0] ||
        !fvm_cross_domain_policy_evaluate(body.bytes, body.size, &request, &allowed) || !allowed)
    {
        return result == FVM_OUT_OF_MEMORY ? result : FVM_UNSUPPORTED;
    }
    memcpy(peer, response.peer, strlen(response.peer) + 1U);
    return FVM_OK;
}
