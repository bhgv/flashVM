/* Copyright (c) 2026 bhgv
 * EN: Caller-owned ADT fields on a scoped UniBus and the receiver's local layout.
 * RU: Поля ADT владельца на шине одного вызова и локальная раскладка получателя.
 */
#ifndef DVM_LIVE_FIELDS_H
#define DVM_LIVE_FIELDS_H
#include "channel_proxy.h"
#include "../../native/terminal/scalar_record.h"
#include "../../native/terminal/live_variable.h"

#define DVM_LIVE_FIELD_RECORD_CAPACITY (STYX_LIVE_STRING_FRAME + 2U * STYX_SCALAR_RECORD_CAPACITY) /* One field and its envelope. */

struct DVM_StyxValueFrame; /* Rooted staging for one managed field. */

typedef enum DVM_LiveFieldResult
{
    DVM_LIVE_FIELD_FAILED, /* No confirmed scalar result or committed write. */
    DVM_LIVE_FIELD_OK, /* Confirmed read or committed write. */
    DVM_LIVE_FIELD_CONFLICT, /* Owner rejected a conditional write without applying it. */
    DVM_LIVE_FIELD_BUSY /* Local-only guard contention before touching the value. */
} DVM_LiveFieldResult;

typedef struct DVM_LiveFieldLayout
{
    StyxScalarLayout frame; /* Flattened NC64 lanes in source order. */
    char kind[STYX_CALL_VALUES]; /* Exact field kind at each ordinal. */
    char shape[STYX_CALL_VALUES][STYX_SHAPE_MAX + 1]; /* One checked frame shape per managed field. */
} DVM_LiveFieldLayout;


/* EN: Check one finite ADT schema and compute its scalar and managed field layouts.
 * RU: Проверить конечную схему ADT и вычислить раскладку её скалярных и управляемых полей. */
int dvm_live_field_layout(const char *shape, DVM_LiveFieldLayout *layout);


/* EN: Before publishing the bus, enable fields for schemas containing ref ADTs.
 * Return zero on allocation failure. A scalar-only bus needs no extra table.
 * RU: До публикации шины разрешить поля для схем со ссылками на ADT.
 * Вернуть ноль при нехватке памяти. Шине без ссылок таблица не нужна. */
int dvm_live_fields_enable(DVM_CallChannels *channels, DVM_ChannelBus *bus);

/* [GC:] EN: Share the table with a field publisher before starting its pump.
 * The returned pin must be released independently of channels.
 * RU: Разделить таблицу с публикатором до запуска службы.
 * Полученный корень нужно снять независимо от channels. */
DVM_LiveFields *dvm_live_fields_share(DVM_LiveFields *fields);


/* [GC:] EN: Reuse an object identity or append a rooted owner. Zero on refusal.
 * RU: Повторно использовать идентификатор объекта либо добавить корень. Ноль при отказе. */
int dvm_live_fields_export(DVM_LiveFields *fields, void *object, const char *shape,
    unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE]);


/* EN: Snapshot the owner count for transactional encoder rollback. A NULL table is empty.
 * RU: Получить размер таблицы для отката кодека. NULL означает пустую таблицу. */
size_t dvm_live_fields_count(const DVM_LiveFields *fields);


/* [GC:] EN: Release newly staged owners, or consume the table after sealing the call.
 * RU: Освободить новые корни при откате либо таблицу после закрытия вызова. */
void dvm_live_fields_truncate(DVM_LiveFields *fields, size_t count);
void dvm_live_fields_destroy(DVM_LiveFields *fields);


/* [GC:] EN: Resolve a returned key against its original object and checked schema.
 * Returns one managed owner, or NULL. The caller independently roots it.
 * RU: Вернуть удержанную исходную ссылку по ключу и проверенной схеме либо NULL. */
void *dvm_live_fields_original(const DVM_LiveFields *fields, const char *shape,
    const unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE]);


/* EN: Serve a pending field request on the active caller using guarded memory access.
 * RU: Обслужить запрос поля у активного владельца под защитой доступа к памяти. */
void dvm_live_fields_progress(DVM_CallChannels *channels, DVM_ChannelBus *bus, const DVM_ChannelOperation *operation);


/* EN: Convert one scalar lane between NC64 storage and a single S-record.
 * RU: Преобразовать скалярный слот NC64 в S-запись и обратно. */
int dvm_live_field_encode(char kind, const void *slot, void *bytes, size_t capacity, size_t *used);
int dvm_live_field_decode(char kind, const void *bytes, size_t size, void *slot);


/* [GC:] EN: Snapshot, decode or encode one bounded, rooted string field. The
 * caller clears any staged value, or moves its owners into the destination.
 * RU: Снять снимок, декодировать или записать одну строку с корнем и ограничением длины.
 * Вызывающий освобождает временное значение либо переносит его в место назначения. */
int dvm_live_managed_snapshot(const char *shape, const void *slot, struct DVM_StyxValueFrame *frame);
int dvm_live_string_decode(const void *bytes, size_t size, struct DVM_StyxValueFrame *frame);
int dvm_live_string_encode(const struct DVM_StyxValueFrame *frame, void *bytes, size_t capacity, size_t *used);


/* EN: Exchange one request over an exact reverse endpoint, with its sticky cancellation.
 * RU: Выполнить один запрос на точном встречном маршруте с его отменой. */
int dvm_live_fields_exchange(DVM_Provider *peer, DVM_Cancel *scope, const unsigned char *token,
    const void *request, size_t size,
    void *reply, size_t capacity, size_t *received);

/* EN: Open a native pin on an exact reverse field service during import.
 * RU: Открыть нативное удержание точной встречной службы при приёме. */
int dvm_live_fields_hold(DVM_Provider *peer, DVM_Cancel *scope, DVM_VfsHandle *out);
#endif
