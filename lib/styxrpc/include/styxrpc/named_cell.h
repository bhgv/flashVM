/* Copyright (c) 2026 bhgv
 * EN: Leased value cells carried by reference on named StyxRPC channels.
 * RU: Арендуемые ячейки значений, передаваемые по ссылке в именованных каналах.
 */
#ifndef STYXRPC_NAMED_CELL_H
#define STYXRPC_NAMED_CELL_H
#include "styxrpc/named_srecord.h"

#define STYXRPC_CELL_NONCE 16U /* Entropy supplied by the issuing registry. */
#define STYXRPC_CELL_TOKEN 24U /* Nonce plus a never-reused registry serial. */
#define STYXRPC_CELL_NEW 4U /* Create and hold a cell, reply with its token. */
#define STYXRPC_CELL_ATTACH 5U /* Hold the cell identified by one token. */
#define STYXRPC_CELL_GET 6U /* Reply with the current value frame. */
#define STYXRPC_CELL_SET 7U /* Replace the value frame. */
#define STYXRPC_CELL_SAMPLE 8U /* Read revision and value in one reply. */
#define STYXRPC_CELL_COMMIT 9U /* Try to replace a value at the expected revision. */
#define STYXRPC_HAS_TYPED_CELLS 1 /* SDK supplies typed cell creation and validation. */
#define STYXRPC_CELL_NEW_TYPED 24U /* Create a checked cell from a type byte and a value frame. */
#define STYXRPC_CELL_OFFER 25U /* Queue a detached graph at a sampled revision. */
#define STYXRPC_CELL_RECV_OFFER 26U /* Consume the draft on the creating fid. */
#define STYXRPC_CELL_TYPE_PREFIX 1U /* Width of the declared type before the initial frame. */
#define STYXRPC_CELL_ANY 0U /* Legacy untyped admission. */
#define STYXRPC_CELL_BOOLEAN 1U /* Boolean frame. */
#define STYXRPC_CELL_NUMBER 2U /* Binary64 number frame. */
#define STYXRPC_CELL_INT32 3U /* Binary64 frame holding a signed Int32. */
#define STYXRPC_CELL_UINT32 4U /* Binary64 frame holding an unsigned Int32. */
#define STYXRPC_CELL_STRING 5U /* Text frame or null. */
#define STYXRPC_CELL_REVISION 8U /* Opaque big-endian UInt64 revision, never zero. */
#define STYXRPC_CELL_VERSIONED_MAX (STYXRPC_NAMED_MAX + STYXRPC_CELL_REVISION) /* Revision and full frame. */
#define STYXRPC_NAMED_STRUCTURED 11U /* FVMG snapshot with separately retained live slots. */
#define STYXRPC_NAMED_CARRIER_MAX 8192U /* Maximum typed byte-array element count. */
#define STYXRPC_NAMED_ATTACHMENTS 64U /* Maximum live slots per structured message. */
#define STYXRPC_NAMED_TYPED_MAX (STYXRPC_NAMED_RECORD_MAX + STYXRPC_NAMED_VECTOR_HEADER + \
    STYXRPC_NAMED_ATTACHMENTS * (STYXRPC_CELL_TOKEN + 1U + 2U * STYXRPC_NAMED_VECTOR_LENGTH)) /* Temporary counted container, including restored selectors and lengths. */
#define STYXRPC_NAMED_CELL_REF 8U /* Cell token with an optional counted member path. */
#define STYXRPC_CELL_PATH_KEYS 32U /* Maximum path component count. */
#define STYXRPC_CELL_PATH_INDEX 0U /* Explicit UInt32 index. */
#define STYXRPC_CELL_PATH_NAME 1U /* Explicit counted name. */
#define STYXRPC_CELL_PATH_LEGACY 2U /* Counted name with numeric coercion. */
#define STYXRPC_CELL_PATH_INDEX_MAX UINT32_C(4294967294) /* Largest graph index. */
#define STYXRPC_CELL_PATH_KEY_MAX 65535U /* UInt16 length limit for one counted key. */
#define STYXRPC_TABLE_CONST_NAME UINT32_C(0x10000) /* FVMG Table attribute for an own name. */
#define STYXRPC_TABLE_CONST_INDEX UINT32_C(0x20000) /* FVMG Table attribute for an own decimal index. */
#define STYXRPC_TABLE_READONLY UINT32_C(0x40000) /* FVMG Table shape attribute under the empty name. */

#ifdef __cplusplus
extern "C" {
#endif

/* EN: One live slot in a structured message. All bytes borrow a complete frame.
 * RU: Живой слот структурированного сообщения. Байты заимствуются у полного кадра. */
typedef struct StyxRpcNamedAttachment
{
    StyxRpcNamedField path;      /* Nonempty typed selector record with a zero token. */
    StyxRpcNamedField reference; /* Cell or exact module-variable descriptor. */
} StyxRpcNamedAttachment;


/* EN: Check the entire envelope and return borrowed spans. No I/O or allocation.
 * Invalid input leaves snapshot, attachments and count unchanged.
 * RU: Проверить оболочку и вернуть заимствованные участки. Без I/O и выделений.
 * При отказе оставить snapshot, attachments и count без изменений. */
int styxrpc_named_structured_read(const void *frame, size_t size, StyxRpcNamedField *snapshot,
    StyxRpcNamedAttachment *attachments, size_t capacity, size_t *count);


/* EN: Encode a graph and count live slots. With frame NULL and zero capacity,
 * calculate size only. Invalid descriptors leave frame and size unchanged.
 * RU: Закодировать граф и count живых слотов. При NULL frame и нулевой capacity
 * вычислить размер. Неверные дескрипторы сохраняют frame и size. */
int styxrpc_named_structured_write(const StyxRpcNamedField *snapshot, const StyxRpcNamedAttachment *attachments,
    size_t count, void *frame, size_t capacity, size_t *size);


/* EN: Check one portable value or exact module-reference graph for the typed
 * byte carrier. Reject registry tokens that need a named rendezvous pin.
 * RU: Проверить переносимое значение или граф точных ссылок для байтового
 * канала. Отклонить жетоны реестра, которым нужно удержание именованного канала. */
int styxrpc_named_carrier_value(const void *frame, size_t size);


/* EN: One typed selector. Only index or name is used according to kind.
 * RU: Типизированный ключ. Используется index или name в зависимости от kind. */
typedef struct StyxRpcCellPathKey
{
    unsigned kind;         /* STYXRPC_CELL_PATH_INDEX, NAME or LEGACY. */
    uint32_t index;        /* Numeric selector for INDEX. */
    StyxRpcNamedField name; /* Borrowed counted bytes for NAME or LEGACY. */
} StyxRpcCellPathKey;

/* EN: Read a complete descriptor with typed or legacy keys. With keys == NULL,
 * publish only count. Failure preserves outputs. Key bytes borrow frame.
 * RU: Прочитать полный дескриптор с типизированными или прежними ключами.
 * При keys == NULL вернуть только count. При ошибке выходы сохраняются. */
int styxrpc_named_cell_path_read(const void *frame, size_t size,
    StyxRpcCellPathKey *keys, size_t capacity, size_t *count);

/* EN: Write a path with typed or legacy keys into a separate buffer. Zero keys
 * write a root descriptor. With a NULL frame and zero capacity, publish only
 * the required size. Failure preserves all outputs.
 * RU: Записать путь с типизированными или прежними ключами в отдельный буфер.
 * Ноль ключей даёт корневой дескриптор. При frame == NULL и нулевой capacity
 * вернуть только необходимый размер. При ошибке выходы сохраняются. */
int styxrpc_named_cell_path_write(const void *token, const StyxRpcCellPathKey *keys,
    size_t count, void *frame, size_t capacity, size_t *size);

/* EN: Validate a root or all-legacy tag-8 descriptor and publish borrowed key spans and count.
 * If keys is NULL, only count is published and capacity is ignored. Failed
 * validation preserves all outputs. The token begins at byte 1.
 * RU: Проверить корневой или прежний дескриптор тега 8 и выдать ключи и число.
 * При keys == NULL выдать только число, capacity не используется. При ошибке
 * выходы не меняются. Жетон начинается с байта 1. */
int styxrpc_named_cell_ref_read(const void *frame, size_t size,
    StyxRpcNamedField *keys, size_t capacity, size_t *count);


/* EN: Write the borrowed token and count key spans to a separate frame buffer.
 * Count zero writes a root descriptor. Failure preserves frame and size.
 * RU: Записать заимствованный жетон и count ключей в отдельный буфер.
 * Нулевой count выбирает корневой дескриптор. При ошибке выходы сохраняются. */
int styxrpc_named_cell_ref_write(const void *token, const StyxRpcNamedField *keys,
    size_t count, void *frame, size_t capacity, size_t *size);


/* EN: Check one counted tagged scalar frame for the shared-cell profile.
 * RU: Проверить скалярный кадр с тегом и длиной для общей ячейки. */
int styxrpc_cell_scalar(const void *frame, size_t size);


/* EN: Check the borrowed tagged frame and size. Scalars and checked FVMG envelopes
 * qualify. The receiving VM validates the graph body. Returns one on acceptance.
 * RU: Проверить заимствованный кадр и длину. Принимаются скаляры и проверенные
 * оболочки FVMG. Тело графа проверяет принимающая VM. Возвращает единицу при успехе. */
int styxrpc_cell_value(const void *frame, size_t size);

/* EN: Supply issuer entropy before serving endpoints. Callback fills bytes and
 * returns one. It must be thread-safe and must not reenter the registry.
 * RU: Задать источник энтропии до обслуживания участников. Колбэк заполняет
 * bytes и возвращает единицу. Он потокобезопасен, повторный вход запрещён. */
typedef int (*StyxRpcCellEntropy)(void *state, unsigned char *bytes, size_t size);


/* EN: Enable cell creation on a fresh registry. Borrow state until destruction.
 * RU: Включить создание ячеек в новом реестре. state заимствован до удаления. */
int styxrpc_named_cells_enable(StyxRpcNamedRegistry *registry, StyxRpcCellEntropy entropy, void *state);


/* EN: Create a value cell, returning an owned lease and a token.
 * RU: Создать ячейку значения и вернуть собственную аренду и жетон. */
StyxRpcVfsFile *styxrpc_cell_create(struct StyxClient *session,
    const void *frame, size_t size, void *token);

/* EN: Acquire a new owned fid for an existing token on its issuing session.
 * RU: Получить собственный fid для действующего жетона в выдавшей сессии. */
StyxRpcVfsFile *styxrpc_cell_attach(struct StyxClient *session, const void *token);

/* EN: Read one owned value frame. Release it with free. Serialize fid operations.
 * RU: Получить собственный кадр значения. Освободить через free. Операции fid последовательны. */
StyxRpcIoOutcome styxrpc_cell_get(StyxRpcVfsFile *lease, unsigned char **frame, size_t *size);

/* EN: Atomically replace the value with a borrowed value frame. Never retry an uncertain write.
 * RU: Атомарно заменить значение заимствованным кадром значения. Без повтора при неопределённости. */
StyxRpcIoOutcome styxrpc_cell_set(StyxRpcVfsFile *lease, const void *frame, size_t size);


/* EN: Create from borrowed frame, polling stop(state) through the exchange.
 * Publish the owned lease and STYXRPC_CELL_TOKEN bytes only on success.
 * RU: Создать из заимствованного frame с проверкой stop(state).
 * Выдать собственный fid и STYXRPC_CELL_TOKEN байт только при успехе. */
StyxRpcIoOutcome styxrpc_cell_create_until(struct StyxClient *session, const void *frame, size_t size,
    void *token, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);


/* EN: Create a typed cell with a fixed admission policy. For AUTHORED only
 * the returned creator fid can publish a marker. Other leases can clear it.
 * RU: Создать ячейку с неизменной проверкой записи. Для AUTHORED маркер
 * публикует только возвращённый fid создателя. Другие аренды могут записать null. */
StyxRpcIoOutcome styxrpc_cell_create_typed_until(struct StyxClient *session, unsigned type, const void *frame,
    size_t size, void *token, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);


/* EN: Acquire a lease from the borrowed token with optional stop(state).
 * Give out the owned fid only after the issuing session confirms attachment.
 * RU: Получить аренду по заимствованному жетону с проверкой stop(state).
 * Выдать собственный fid в out после подтверждения выдавшей сессии. */
StyxRpcIoOutcome styxrpc_cell_attach_until(struct StyxClient *session, const void *token, StyxRpcVfsFile **out,
    StyxRpcNamedStop stop, void *state);


/* EN: Read a complete owned frame with optional stop(state) using a private fid.
 * Borrow the token and keep its cell live on session. Release bytes with free.
 * RU: Прочитать собственный кадр с проверкой stop(state) через временный fid.
 * Удерживать ячейку в session и жетон до возврата. Освободить bytes через free. */
StyxRpcIoOutcome styxrpc_cell_read_until(struct StyxClient *session, const void *token, unsigned char **bytes,
    size_t *size, StyxRpcNamedStop stop, void *state);


/* EN: Replace the value using a private fid. Borrow token and frame, and keep
 * the cell live on session. A write interrupted after submission can be uncertain.
 * RU: Заменить значение через временный fid. Удерживать жетон, кадр и ячейку в
 * session. Прерванная после отправки запись может иметь неопределённый исход. */
StyxRpcIoOutcome styxrpc_cell_write_until(struct StyxClient *session, const void *token, const void *frame,
    size_t size, StyxRpcNamedStop stop, void *state);

/* EN: Sample the current revision and value together on a private fid.
 * Borrow session, token and optional stop(state). Keep the cell live. On success
 * publish revision and a malloc-owned value frame; failures preserve outputs.
 * RU: Прочитать ревизию и значение через временный fid. Заимствовать session,
 * token и stop(state). Удерживать ячейку. При успехе выдать ревизию и кадр
 * для free, при ошибке сохранить выходные параметры. */
StyxRpcIoOutcome styxrpc_cell_sample_until(struct StyxClient *session, const void *token,
    uint64_t *revision, unsigned char **frame, size_t *size, StyxRpcNamedStop stop, void *state);


/* EN: With a private fid, replace frame only if revision still matches. On OK,
 * applied is one on replacement or zero on conflict. After submission a lost
 * result is UNCERTAIN, so reconcile before retrying. Borrow all inputs.
 * RU: Через временный fid заменить frame только при совпадении revision.
 * При OK applied равно единице после замены или нулю при конфликте. Потеря
 * результата после отправки даёт UNCERTAIN. Все входы заимствуются. */
StyxRpcIoOutcome styxrpc_cell_commit_until(struct StyxClient *session, const void *token,
    uint64_t revision, const void *frame, size_t size, int *applied, StyxRpcNamedStop stop, void *state);

/* EN: Compare and replace on an already owned fid. The caller serializes its operations.
 * RU: Сравнить ревизию и записать через собственный fid. Вызывающий упорядочивает его операции. */
StyxRpcIoOutcome styxrpc_cell_commit(StyxRpcVfsFile *file, uint64_t revision,
    const void *frame, size_t size, int *applied);


/* EN: Offer one borrowed, detached graph on a non-creator fid. On OK, queued
 * is one if recorded at revision or zero if stale, occupied or creator gone.
 * RU: Предложить отделённый граф через fid получателя. При OK queued равен
 * единице при приёме либо нулю при конфликте, занятом слоте или уходе создателя. */
StyxRpcIoOutcome styxrpc_cell_offer(StyxRpcVfsFile *file, uint64_t revision,
    const void *frame, size_t size, int *queued);


/* EN: Consume the creator's current offer. On OK, revision and size are zero
 * and frame NULL for an empty queue. Otherwise free the returned owned frame.
 * RU: Принять предложение через fid создателя. При OK пустая очередь даёт
 * нулевые revision и size и нулевой frame. Принятый кадр освободить через free. */
StyxRpcIoOutcome styxrpc_cell_recv_offer(StyxRpcVfsFile *file, uint64_t *revision,
    unsigned char **frame, size_t *size);

#define STYXRPC_HAS_CELL_OFFERS 1 /* SDK implements authored graph proposals. */

#define STYXRPC_HAS_AUTHORED_CELLS 1 /* SDK recognizes issuer-controlled authored cells. */
#define STYXRPC_CELL_AUTHORED 6U /* Null or opaque authored-value marker; only creator can publish a marker. */
#define STYXRPC_CELL_AUTHORED_MARKER 17U /* Text tag followed by sixteen lowercase hex digits. */

#define STYXRPC_HAS_AUTHORED_GRAPH_CELLS 1 /* SDK recognizes complete authored cell snapshots. */
#define STYXRPC_CELL_AUTHORED_GRAPH 7U /* Null or one of the last two graphs approved by the creator. */
#define STYXRPC_NAMED_AUTHORED_GRAPH 12U /* Cell-only graph frame with an issuer serial. */
#define STYXRPC_CELL_GRAPH_PREFIX 9U /* Tag and nonzero big-endian UInt64 serial. */

/* EN: Validate a complete authored frame and borrow its FVMG payload. Outputs
 * are optional and preserved on failure. Null is a separate scalar frame.
 * RU: Проверить полный классовый кадр и заимствовать его тело FVMG. Выходы
 * необязательны и сохраняются при ошибке. Null является отдельным скаляром. */
int styxrpc_cell_graph(const void *frame, size_t size, uint64_t *serial, StyxRpcNamedField *graph);

#ifdef __cplusplus
}
#endif
#endif
