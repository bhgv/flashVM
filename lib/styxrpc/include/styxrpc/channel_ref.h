/* Copyright (c) 2026 bhgv
 * EN: Serve a native typed ref ADT over the existing UniBus channel protocol.
 * RU: Обслуживать нативный типизированный ref ADT по протоколу каналов UniBus.
 */
#ifndef STYXRPC_CHANNEL_REF_H
#define STYXRPC_CHANNEL_REF_H

#include "styxrpc/channel_client.h"
#include "styxrpc/program.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct StyxRpcFieldRequest
{
    const unsigned char *key; /* Borrowed 16-byte key for the object or a captured array. */
    unsigned ordinal; /* Field ordinal in the declared layout. */
    int indexed; /* True for an array element. */
    uint32_t index; /* Exact element index when indexed. */
    int view; /* True when reading a stable array identity. */
    const void *value; /* Full replacement record, NULL for a read. */
    size_t size; /* Byte extent of value. */
    const void *expected; /* Full comparison record, NULL for an unconditional operation. */
    size_t expected_size; /* Byte extent of expected. */
    uint32_t count; /* Nonzero indicates a whole typed array range, using ordinal zero. */
} StyxRpcFieldRequest;

/* EN: Return OK with one typed read record or an empty successful write. Return
 * MORE for a confirmed compare mismatch. Check the key and exact field type
 * before any mutation. For count > 0 use a single typed graph holding the
 * exact array span. Runs on the issuing server dispatch thread.
 * RU: Вернуть OK с одной записью чтения или пустым ответом записи, MORE при
 * несовпадении. Перед изменением проверить ключ и тип поля. Работает в
 * потоке диспетчера сервера. При count > 0 использовать типизированный граф
 * с одним массивом заданной длины. */
typedef StyxRpcStatus (*StyxRpcRefAccess)(void *, const StyxRpcFieldRequest *, void *, size_t, size_t *);

typedef struct StyxRpcChannelRef
{
    unsigned char key[STYXRPC_FIELD_KEY_SIZE]; /* Nonzero unpredictable key chosen by the issuer. */
    void *context; /* Borrowed through explicit withdrawal or server retirement. */
    StyxRpcRefAccess access; /* Typed field implementation on the original object. */
    void (*pin)(void *, int); /* Optional owner-dispatch notice, 1 on retention open and 0 on close. */
} StyxRpcChannelRef;

/* EN: Issue or re-encode a retained ref node for ordinary typed channel send.
 * Initialize *pid to zero. A subsequent call may use the same PID, owner and
 * key. index is the object's graph index. On success write *used and *pid.
 * On refusal leave *pid unchanged. Use only outside the server's callbacks.
 * The issuing application keeps owner state alive until revoke or server
 * destruction. Revoke with styxrpc_program_server_revoke. No wire I/O here.
 * Pass both server and pid as NULL for a relative node on a module result.
 * Install owner in the result's fields descriptor for that v4 module lease.
 * RU: Выдать или перекодировать узел удерживаемого ref для обычной отправки.
 * Инициализировать *pid нулём. Повторный вызов с тем же PID, владельцем и
 * ключом допустим. index задаёт номер объекта в графе. Успех выдаёт *used
 * и *pid. При отказе *pid не меняется. Вызывать вне колбэков сервера.
 * Владелец удерживает своё состояние до отзыва или уничтожения сервера.
 * Отзыв через styxrpc_program_server_revoke. Сетевого ввода-вывода здесь нет.
 * Для относительного узла результата модуля передать server и pid как NULL
 * и установить owner в fields результата аренды v4. */
StyxRpcStatus styxrpc_channel_ref(StyxRpcServer *, const StyxRpcChannelRef *, unsigned index,
    void *bytes, size_t capacity, size_t *used, uint32_t *pid);

#ifdef __cplusplus
}
#endif
#endif
