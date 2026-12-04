/* Copyright (c) 2026 bhgv
 * EN: Evaluate a counted Flash URL or socket policy without external XML resources.
 * RU: Проверка URL-политик и политик сокетов Flash без внешних ресурсов XML.
 */
#ifndef FVM_CROSS_DOMAIN_POLICY_H
#define FVM_CROSS_DOMAIN_POLICY_H /* Internal C-compatible XML policy evaluator. */
#include <stddef.h>

#define FVM_CROSS_DOMAIN_POLICY_BYTES 16384U /* Maximum XML policy document size. */
#define FVM_CROSS_DOMAIN_HOST_BYTES 254U     /* Maximum DNS hostname with terminator. */
#define FVM_CROSS_DOMAIN_HEADER_BYTES 128U   /* Maximum name of one outgoing header. */
#define FVM_CROSS_DOMAIN_MAX_HEADERS 32U     /* Maximum distinct outgoing header names. */
#define FVM_CROSS_DOMAIN_INVALID 0U          /* Document is malformed or unsupported. */
#define FVM_CROSS_DOMAIN_NONE 1U             /* Explicit master prohibition. */
#define FVM_CROSS_DOMAIN_MASTER 2U           /* Master file only. */
#define FVM_CROSS_DOMAIN_ALL 3U              /* Supplemental files may be consulted. */

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Borrow request identity and return a policy decision for this destination.
 * RU: Заимствовать данные запроса и получить решение для места назначения. */
typedef struct FVM_CrossDomainRequest
{
    const char *source;                        /* Canonical initiating hostname, including NUL. */
    unsigned int port;                         /* Socket port or zero for URL policy. */
    int secure;                                /* Originating movie uses HTTPS. */
    int destination_secure;                    /* Effective HTTP policy uses HTTPS. */
    const char *headers[FVM_CROSS_DOMAIN_MAX_HEADERS]; /* Optional outgoing HTTP header names. */
    unsigned int header_count;                 /* Number of names in headers. */
} FVM_CrossDomainRequest;


/* EN: Validate bytes/size and evaluate request. On success write the access decision
 * into allowed and return the document's meta-policy. Data are borrowed during the call.
 * RU: Проверить bytes/size и применить правила к request. При успехе записать решение
 * в allowed и вернуть метаполитику документа. Данные заимствуются на время вызова. */
unsigned int fvm_cross_domain_policy_evaluate(const char *bytes, size_t size,
    const FVM_CrossDomainRequest *request, int *allowed);

#ifdef __cplusplus
}
#endif
#endif
