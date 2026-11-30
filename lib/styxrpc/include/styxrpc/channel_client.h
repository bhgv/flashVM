/* Copyright (c) 2026 bhgv
 * EN: Hosted scoped calls with live results pinned to their issuing Styx fid.
 * RU: Контекстные вызовы с живыми результатами, привязанными к выдавшему fid Styx.
 */
#ifndef STYXRPC_CHANNEL_CLIENT_H
#define STYXRPC_CHANNEL_CLIENT_H
#include "styxrpc/channel_call.h"
#include "styxrpc/managed_client.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct StyxRpcChannelLease StyxRpcChannelLease; /* Serialized owner of one issuing fid and module. */
#define STYXRPC_FIELD_KEY_SIZE 16U /* Opaque key from a live reference record. */

typedef struct StyxRpcFieldTarget
{
    const StyxRpcChannelLease *lease; /* Borrowed module lease for a forward route. */
    size_t route_index; /* Channel route for a relative reference in lease. */
    struct StyxClient *reverse; /* Borrowed authenticated session for a reverse route. */
    uint32_t pid; /* Current reverse PID for a relative reference. */
    FVM_SRecord reference; /* Complete reference node borrowed from a typed receive. */
    unsigned ordinal; /* Flattened field number in the declared ADT. */
    const FVM_SRecord *array; /* NULL for an ADT slot, otherwise a view from this service. */
    uint32_t index; /* Element index when array is supplied. */
    int view; /* 1 requests a stable array view from the selected field or element. */
    const void *expected; /* Optional full comparison record for a compare/write. */
    size_t expected_size; /* Bytes of expected, zero for an unconditional operation. */
    uint32_t count; /* Contiguous elements from index. Zero selects the scalar field operation. */
} StyxRpcFieldTarget;


/* EN: Read a field when replacement is NULL and size is zero, or replace it
 * with one complete typed value. The result borrows the reply buffer only on
 * success. A confirmed compare mismatch returns OK with result->selected == 0.
 * A timeout or uncertain cancellation may follow a committed write.
 * RU: Прочитать поле при replacement == NULL и size == 0 либо заменить
 * его одним полным типизированным значением. Результат заимствует reply
 * только при успехе. Подтверждённое несовпадение возвращает OK и selected == 0.
 * Запись могла вступить в силу до тайм-аута или отмены. */
StyxRpcStatus styxrpc_channel_field_until(const StyxRpcFieldTarget *target,
    const void *replacement, size_t size, void *reply, size_t capacity, StyxRpcChannelResult *result,
    unsigned timeout_ms, StyxRpcCallStop stop, void *state);

typedef struct StyxRpcLeasedReply
{
    FVM_SRecord result;           /* Validated result record borrowing the reply buffer. */
    StyxRpcChannelRoutes routes;  /* Distinct result routes in first-occurrence order. */
    StyxRpcChannelLease *lease;   /* One owned reference, or NULL when no channel was returned. */
    FVM_SRecord updates;         /* Validated positional graph changes borrowing the reply buffer. */
    int retained_refs;           /* The captured module admits v4 retained live references. */
} StyxRpcLeasedReply;


/* EN: Invoke a scoped channel profile once and retain all non-nil result channels.
 * RU: Однократно выполнить контекстный вызов и удерживать все непустые каналы результата. */
StyxRpcOutcome styxrpc_channel_invoke(const StyxRpcManagedTarget *target, const void *arguments,
    size_t size, void *reply, size_t capacity, StyxRpcLeasedReply *result);


/* EN: Use the exact borrowed, unopened module fid instead of target's path when supplied.
 * RU: Использовать переданный точный неоткрытый fid модуля вместо пути target. */
StyxRpcOutcome styxrpc_channel_invoke_at(struct StyxFid *directory, const StyxRpcManagedTarget *target,
    const void *arguments, size_t size, void *reply, size_t capacity, StyxRpcLeasedReply *result);


/* EN: Retain one additional serialized reference. Return 1 on success, 0 on overflow or NULL.
 * RU: Удержать дополнительную ссылку на одном владельце. Вернуть 1 или 0 при переполнении/NULL. */
int styxrpc_channel_lease_retain(StyxRpcChannelLease *lease);


/* EN: Release a reference. Last release clunks the function, or defers cleanup if requested.
 * RU: Снять ссылку. Последняя закрывает fid функции, при deferred закрытие откладывается. */
void styxrpc_channel_lease_release(StyxRpcChannelLease *lease, int deferred);


/* EN: Execute guards within the token of route_index on the exact leased module.
 * RU: Выполнить ветки с токеном route_index на точном арендованном модуле. */
StyxRpcStatus styxrpc_channel_lease_exchange(StyxRpcChannelLease *lease, size_t route_index,
    const StyxRpcSelection *selection, unsigned timeout_ms, void *scratch, size_t scratch_size,
    void *request, size_t request_capacity, void *reply, size_t reply_capacity, StyxRpcChannelResult *result);


/* EN: Like lease_exchange, with optional stop(state) during bus setup and exchange. The lease remains valid.
 * RU: Как lease_exchange с необязательным stop(state) при подготовке шины и обмене. Отмена сохраняет аренду. */
StyxRpcStatus styxrpc_channel_lease_exchange_until(StyxRpcChannelLease *lease, size_t route_index,
    const StyxRpcSelection *selection, unsigned timeout_ms, void *scratch, size_t scratch_size,
    void *request, size_t request_capacity, void *reply, size_t reply_capacity, StyxRpcChannelResult *result,
    StyxRpcCallStop stop, void *state);

/* EN: Admit current-bus channels from a confirmed typed receive on route_index.
 * Borrow bytes for validation only. On failure the lease stays unchanged.
 * RU: Принять каналы текущей шины из подтверждённого приёма на route_index.
 * Байты нужны только для проверки. Ошибка сохраняет прежнюю аренду. */
StyxRpcStatus styxrpc_channel_lease_import_element(StyxRpcChannelLease *lease, size_t route_index,
    const void *bytes, size_t size);


/* EN: View the checked route at index until lease release. Return NULL outside the admitted table.
 * RU: Получить проверенный маршрут index до освобождения аренды. NULL вне таблицы. */
const StyxRpcChannelRoute *styxrpc_channel_lease_route(const StyxRpcChannelLease *lease, size_t index);

/* EN: Admit a module grant the host authenticated for this exact live lease.
 * It will use the pinned module. Failure leaves lease and index unchanged.
 * RU: Принять полномочие модуля, проверенное хостом для точной живой аренды.
 * Используется удерживаемый модуль. Ошибка сохраняет аренду и index. */
StyxRpcStatus styxrpc_channel_lease_admit_module(StyxRpcChannelLease *lease,
    const StyxRpcChannelRoute *route, size_t *index);


/* EN: Import a typed reverse message delivered for lease, authenticating each
 * module token on the pinned module before changing the route table.
 * RU: Принять типизированное встречное сообщение для lease, проверив каждый
 * токен на удерживаемом модуле до изменения таблицы маршрутов. */
StyxRpcStatus styxrpc_channel_lease_import_message(StyxRpcChannelLease *lease,
    const char *shape, const void *bytes, size_t size);


/* EN: Authenticate distinct tokens with optional stop(state) on the caller.
 * Publish all routes together on success. Cancellation preserves the lease.
 * RU: Проверить отдельные токены с опросом stop(state) в вызывающем потоке.
 * При успехе добавить все маршруты вместе. При отмене сохранить аренду. */
StyxRpcStatus styxrpc_channel_lease_import_message_until(StyxRpcChannelLease *lease,
    const char *shape, const void *bytes, size_t size, StyxRpcCallStop stop, void *state);

#ifdef __cplusplus
}
#endif
#endif
