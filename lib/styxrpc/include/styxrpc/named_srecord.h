/* Copyright (c) 2026 bhgv
 * EN: Unified S-record profile for named Styx channels.
 * RU: Профиль единой S-записи для именованных каналов Styx.
 */
#ifndef STYXRPC_NAMED_SRECORD_H
#define STYXRPC_NAMED_SRECORD_H
#include "styxrpc/named_channel.h"
#include "flashvm/sunified.h"

#define STYXRPC_NAMED_RECORD_MAX (FVM_SRECORD_BODY_MAX + FVM_SUNIFIED_OVERHEAD) /* Complete frame bound before parsing L and CRC. */
#define STYXRPC_SRECORD_BYTES 12U   /* Opaque SRecordData body. */
#define STYXRPC_SRECORD_SEQUENCE 13U /* Adjacent complete S-records, in order. */
#define STYXRPC_SRECORD_VECTOR 14U   /* One or more complete typed field records. */
#define STYXRPC_SRECORD_STRUCTURE 15U /* Graph then alternating path/reference records. */
#define STYXRPC_SRECORD_PATH 16U     /* Token-free typed path in a Structure. */
#define STYXRPC_SRECORD_TICKET 17U   /* One-shot lease handoff on a paired carrier. */
#define STYXRPC_SRECORD_INT32 18U    /* Exact big-endian signed Int32. */
#define STYXRPC_SRECORD_BYTE 19U     /* Unsigned byte. */
#define STYXRPC_SRECORD_INT64 20U    /* Exact big-endian signed Int64. */
#define STYXRPC_SRECORD_DEPTH 32U  /* Maximum declared sequence nesting depth. */

#define STYXRPC_CARRIER_RESERVE 12U /* Retain one unified record and its named-cell leases. */
#define STYXRPC_CARRIER_TAKE 13U    /* Move a ticket's record and leases to a receiving fid. */
#define STYXRPC_CARRIER_DROP 14U    /* Idempotently discard one exact unclaimed ticket. */
#define STYXRPC_NAMED_HOLD_RECORD 15U /* Hold the cells of a complete record on this fid. */
#define STYXRPC_CHANNEL_NEW 17U     /* Create a private channel with a big-endian UInt32 capacity. */
#define STYXRPC_CHANNEL_JOIN 18U    /* Join a live private channel by its capability. */
#define STYXRPC_CHANNEL_TRY_RECV 19U /* Poll this channel for one frame. */
#define STYXRPC_CHANNEL_TRY_SEND 20U /* Try to send one frame without joining the wait queue. */
#define STYXRPC_CHANNEL_STATE 21U   /* Read the queued, sending and receiving counts. */
#define STYXRPC_CHANNEL_CAPACITY 22U /* Replace a private channel's UInt32 capacity. */
#define STYXRPC_CHANNEL_LEAVE 23U  /* Retire this enrollment before the client releases its file object. */
#define STYXRPC_CHANNEL_TOKEN 24U   /* Sixteen bytes of entropy and an issuer-local UInt64. */
#define STYXRPC_CHANNEL_COUNT_BYTES 4U /* Big-endian extent of one capacity or counter. */
#define STYXRPC_CHANNEL_STATE_BYTES (3U * STYXRPC_CHANNEL_COUNT_BYTES) /* Three counters in wire order. */
#define STYXRPC_CARRIER_TICKET 24U  /* Sixteen bytes of entropy and a UInt64 serial. */
#define STYXRPC_CARRIER_PENDING 128U /* Maximum reserved carrier transfers per issuer. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: Open a unified S-record channel with 0..8 slots. Participants
 * agree on capacity. Success transfers an owned fid to out.
 * RU: Открыть единый канал S-записей с 0..8 слотами. Участники согласуют
 * ёмкость. При успехе out получает собственный fid. */
StyxRpcIoOutcome styxrpc_named_open_srecord_until(struct StyxClient *session, const char *path,
    unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);

/* EN: Create or join a private channel. With join NULL create one with capacity
 * (zero grows as needed) and issue token. Otherwise join the supplied token and
 * ignore capacity. On success out owns one fid and token contains the capability.
 * RU: Создать либо присоединиться к частному каналу. При join == NULL создать
 * канал с capacity (ноль допускает рост) и выдать token, иначе присоединиться
 * по join. При успехе out владеет fid, а token содержит право подключения. */
StyxRpcIoOutcome styxrpc_channel_private_until(struct StyxClient *session, uint32_t capacity,
    const unsigned char *join, unsigned char token[STYXRPC_CHANNEL_TOKEN], StyxRpcVfsFile **out,
    StyxRpcNamedStop stop, void *state);

/* EN: Like send or recv, with a confirmed empty/full result. On success an
 * empty poll returns NULL and zero bytes, and a refused send sets accepted=0.
 * RU: Как send или recv, с подтверждённым пустым/полным результатом. Пустое
 * чтение выдаёт NULL и ноль, отказ буфера устанавливает accepted=0. */
StyxRpcIoOutcome styxrpc_channel_try_recv(StyxRpcVfsFile *file, unsigned char **bytes, size_t *size,
    StyxRpcNamedStop stop, void *state);
StyxRpcIoOutcome styxrpc_channel_try_send(StyxRpcVfsFile *file, const void *bytes, size_t size,
    int *accepted, StyxRpcNamedStop stop, void *state);

/* EN: Read three counts from an idle private fid, or update its capacity.
 * RU: Прочитать три счётчика со свободного частного fid либо задать ёмкость. */
StyxRpcIoOutcome styxrpc_channel_private_state(StyxRpcVfsFile *file, uint32_t counts[3]);
StyxRpcIoOutcome styxrpc_channel_private_capacity(StyxRpcVfsFile *file, uint32_t capacity);


/* EN: Return one for a schema whose body consists of complete child records.
 * RU: Вернуть единицу для схемы, тело которой состоит из полных дочерних записей. */
int styxrpc_named_srecord_has_children(unsigned long tag);


/* EN: Convert a counted legacy Vector or Structure frame to/from a nested S-record.
 * Return one and transfer a malloc-owned buffer to output and its size to used.
 * On failure, preserve both outputs. The borrowed input must stay stable until return.
 * RU: Преобразовать кадр Vector или Structure во вложенную S-запись и обратно.
 * При успехе вернуть единицу, буфер для free и его длину. При ошибке выходы прежние.
 * Заимствованный вход должен оставаться неизменным до возврата. */
int styxrpc_named_srecord_pack_container(const void *input, size_t size, unsigned char **output, size_t *used);
int styxrpc_named_srecord_unpack_container(const void *input, size_t size, unsigned char **output, size_t *used);


/* EN: Check one whole named S-record and schema-declared sequences within its
 * transport limits. View borrows frame. Unknown nonzero tags are opaque.
 * RU: Проверить целую запись и объявленные схемой последовательности с учётом
 * лимитов канала. View заимствует frame. Неизвестные ненулевые теги непрозрачны. */
int styxrpc_named_srecord_read(const void *frame, size_t size, FVM_SUnified *view);


/* EN: Resolve a built-in named channel schema. A NULL result denotes an unknown tag.
 * RU: Получить имя встроенной схемы канала. NULL означает неизвестный тег. */
const char *styxrpc_named_srecord_name(unsigned long tag);

/* EN: Return zero for an invalid individual record, one for a portable frame,
 * or two for a frame needing issuer-retained named-cell leases.
 * RU: Вернуть ноль для неверной записи, единицу для переносимой записи
 * либо два для записи, требующей удержания ячеек выдавшим реестром. */
int styxrpc_named_carrier_class(const void *frame, size_t size);


/* EN: Reserve an owned copy and its leases, returning the one-shot opaque token.
 * Pointers must be valid through return. The optional stop hook borrows state.
 * RU: Зарезервировать копию и аренды, вернуть непрозрачный одноразовый жетон.
 * Указатели действуют до возврата. Функция отмены заимствует state. */
StyxRpcIoOutcome styxrpc_carrier_reserve_until(struct StyxClient *, const void *frame, size_t size,
    unsigned char token[STYXRPC_CARRIER_TICKET], StyxRpcNamedStop stop, void *state);


/* EN: Redeem one token and return the owned frame and a fid holding its leases.
 * Attach the individual references before closing the fid. Failure preserves outputs.
 * RU: Погасить жетон, вернуть собственный кадр и fid с арендами. Присоединить
 * ссылки до закрытия fid. При отказе выходы сохраняются. */
StyxRpcIoOutcome styxrpc_carrier_take_until(struct StyxClient *, const unsigned char token[STYXRPC_CARRIER_TICKET],
    unsigned char **bytes, size_t *size, StyxRpcVfsFile **lease, StyxRpcNamedStop stop, void *state);


/* EN: Release an unclaimed ticket. Repeating a drop after redemption is harmless.
 * RU: Освободить непогашенный жетон. Повтор после погашения безопасен. */
StyxRpcIoOutcome styxrpc_carrier_drop(struct StyxClient *, const unsigned char token[STYXRPC_CARRIER_TICKET]);

/* EN: Pin a whole named frame on a new control fid. Call while a previous
 * owner still holds its cells; success transfers one owned fid to lease.
 * RU: Удержать полный кадр на новом управляющем fid до снятия прежней
 * аренды. При успехе выдать один собственный fid в lease. */
StyxRpcIoOutcome styxrpc_named_hold_record_until(struct StyxClient *, const void *frame, size_t size,
    StyxRpcVfsFile **lease, StyxRpcNamedStop stop, void *state);

#ifdef __cplusplus
}
#endif
#endif
