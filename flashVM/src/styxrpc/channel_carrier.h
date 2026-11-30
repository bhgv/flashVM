/* Copyright (c) 2026 bhgv
 * EN: Project S-records through paired native byte-channel operations.
 * RU: Передавать и распаковывать S-записи через парные нативные байтовые каналы.
 */
#ifndef FVM_STYXRPC_CHANNEL_CARRIER_H
#define FVM_STYXRPC_CHANNEL_CARRIER_H
#include "flashvm/value.h"
#include "styxrpc/named_srecord.h"

#ifdef __cplusplus
extern "C" {
#endif

struct FVM_StyxRpcMovies; /* Pair state lives through the owner context. */
struct StyxRpcChannelMailbox; /* Opaque duplex FIFO. */

typedef struct FVM_StyxCarrier
{
    struct StyxClient *issuer; /* Non-null only for an unconfirmed reservation. */
    unsigned char token[STYXRPC_CARRIER_TICKET]; /* Exact one-shot ticket. */
} FVM_StyxCarrier;


/* EN: Bind the owner's VFS and reference registry for its paired channel calls.
 * RU: Подключить VFS и реестр ссылок владельца к операциям его парных каналов. */
void fvm_styxrpc_carrier_bind(FVM_Context *, struct FVM_StyxRpcMovies *);


/* EN: Check one declared byte-array channel element in a paired script context.
 * RU: Проверить элемент типа «массив байтов» в контексте парного сценария. */
int fvm_styxrpc_carrier_active(FVM_Context *, const char *shape);


/* [GC:] EN: Encode a typed value or a flagged view. Keep a reservation in held
 * until the caller knows whether its native send was accepted. Root packet on return.
 * RU: Закодировать значение или представление. Удерживать резерв в held до
 * подтверждения отправки. Поместить возвращённый packet под корень GC. */
FVM_Result fvm_styxrpc_carrier_pack(FVM_Context *, const FVM_Value *, unsigned flags,
    FVM_StyxCarrier *held, FVM_Value *packet);


/* EN: Retire the ticket of a send known to have stayed local. May do Styx I/O.
 * RU: Освободить жетон заведомо не отправленного сообщения. Возможно Styx I/O. */
void fvm_styxrpc_carrier_discard(FVM_StyxCarrier *held);


/* EN: Retire a ticket stored in one unread managed byte element. The owner
 * provides an exact FIFO element after disarming the channel. May do Styx I/O.
 * RU: Освободить жетон из непрочитанного байтового элемента. Владелец передаёт
 * точный элемент очереди после отключения канала. Возможно Styx I/O. */
void fvm_styxrpc_carrier_discard_element(FVM_Context *, const void *, size_t);


/* EN: Bind cleanup of buffered byte records to the paired issuer. Installation
 * precedes mailbox publication. Return zero on allocation or pin failure.
 * RU: Подключить очистку байтовых слотов к реестру пары до публикации
 * очереди. Ноль при ошибке выделения или удержания подключения. */
int fvm_styxrpc_carrier_mailbox(FVM_Context *, struct StyxRpcChannelMailbox *, const char *shape, unsigned slots);


/* [GC:] EN: Decode an admitted packet under its issuer and selected projection.
 * The packet and output may alias. An idle undefined pass-through has no ticket.
 * RU: Декодировать принятый пакет с учётом владельца и выбранного представления.
 * Пакет и выход могут совпадать. При пустом приёме жетона нет. */
FVM_Result fvm_styxrpc_carrier_unpack(FVM_Context *, const FVM_Value *, unsigned flags, FVM_Value *out);


/* [GC:] EN: Copy a native byte span into an owned SRecordData value.
 * RU: Скопировать нативные байты в собственное значение SRecordData. */
FVM_Result fvm_styxrpc_byte_value(FVM_Context *, const void *, size_t, FVM_Value *);


/* EN: Borrow the bytes of an SRecordData value while its owner remains rooted.
 * RU: Заимствовать байты SRecordData, пока его владелец удерживается корнем. */
int fvm_styxrpc_byte_span(FVM_Context *, const FVM_Value *, const unsigned char **, size_t *);

#ifdef __cplusplus
}
#endif
#endif
