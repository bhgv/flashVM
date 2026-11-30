/* Copyright (c) 2026 bhgv
 * [ASINC] [GC:] EN: Carry portable values and exact export references over typed byte channels.
 * RU: Передавать значения и точные ссылки по типизированным байтовым каналам.
 */
#include "session_module_refs.hpp"
#include "session_srecord.hpp"
#include "flashvm/worker.h"
#include "channel_carrier.h"
#include "../avm1/handlers/support.hpp"
#include "../capi/channel_options.h"
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/runtime.hpp"
#include "styxrpc/channel.h"
#include "styxrpc/channel_mailbox.h"
#include "client.h"
#include <pthread.h>
#include "styxrpc/named_cell.h"
#include <cstdlib>
#include <cstring>

extern "C"
{
#include "movie_load.h"
#include "session_methods.h"
#include "wire_wait.h"
}

namespace
{


/* EN: Borrow the same paired scope and ordinary mount as the enclosing SWF.
 * RU: Заимствовать область пары и обычное подключение текущего SWF. */
FVM_NamedRoute route(FVM_StyxRpcMovies *movies)
{
    const FVM_NamedRoute result = {movies->binding, NULL, movies->refs};
    return result;
}


/* EN: Keep an encoded frame until it is copied to an AS Array.
 * RU: Удерживать кодированный кадр до копирования в Array языка AS. */
struct EncodedFrame
{
    unsigned char *bytes; /* Owned by this stack frame after a successful encode. */
    size_t size;          /* Exact byte count in bytes. */


    /* EN: Initialize both outputs for failure paths. / RU: Инициализировать выходы для ошибок. */
    EncodedFrame() : bytes(NULL), size(0) {}


    /* EN: Drop any completed encoding. / RU: Освободить завершённое кодирование. */
    ~EncodedFrame() { free(bytes); }
};


/* [GC:] EN: Copy one validated bounded frame into a dense AS byte Array.
 * RU: Скопировать один проверенный кадр в плотный байтовый Array языка AS. */
FVM_Result array_from_frame(FVM_Context *context, const EncodedFrame &frame, FVM_Value *out)
{
    FVM_ExecutionRoots roots(context, frame.size);
    for (size_t i = 0; i < frame.size; ++i)
    {
        fvm_value_number(&roots.values[i], frame.bytes[i]);
    }
    return fvm_exec_literal_array(context, static_cast<unsigned>(frame.size), roots.values.begin(), out);
}


/* [GC:] EN: Make one independent hybrid Table whose named and numeric keys remain distinct.
 * RU: Создать независимый гибридный Table с разными пространствами имён и индексов. */
FVM_Result new_table(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *object;
    FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
    return status;
}


/* EN: Check a standalone copied record without adopting a root reference.
 * RU: Проверить самостоятельную запись копии без присоединения корневой ссылки. */
bool copied_record(const unsigned char *bytes, size_t size)
{
    FVM_SUnified view;
    return styxrpc_named_carrier_class(bytes, size) == 1 &&
        styxrpc_named_srecord_read(bytes, size, &view) &&
        view.tag != STYXRPC_NAMED_INT_REF && view.tag != STYXRPC_NAMED_MODULE_REF;
}


/* [GC:] EN: Pack one copied value, resolving live members while sampling the graph.
 * RU: Упаковать значение по копии, прочитав живые члены при создании снимка. */
FVM_Result pack_val(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    char option[sizeof("legacy")];
    const bool legacy = argc == 2;
    if ((argc != 1 && !legacy) || fvm_is_variable_ref(args) ||
        (legacy && (!fvm_styxrpc_name(args + 1, option, sizeof(option)) || std::strcmp(option, "legacy"))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    EncodedFrame frame;
    const FVM_NamedRoute binding = route(static_cast<FVM_StyxRpcMovies *>(state));
    FVM_Result status = legacy ? fvm_named_encode(context, binding, args, &frame.bytes, &frame.size) :
        fvm_record_encode(context, binding, args, true, &frame.bytes, &frame.size);
    if (status != FVM_OK)
    {
        return status;
    }
    if (frame.size > STYXRPC_NAMED_CARRIER_MAX || (legacy ? !styxrpc_cell_value(frame.bytes, frame.size) :
        !copied_record(frame.bytes, frame.size)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return array_from_frame(context, frame, out);
}


/* [GC:] EN: Unpack one dense byte Array into a new independently owned value graph.
 * RU: Разобрать плотный Array байтов в новый граф значения с независимым владением. */
FVM_Result unpack_val(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    char option[sizeof("legacy")];
    const bool legacy = argc == 2;
    if ((argc != 1 && !legacy) ||
        (legacy && (!fvm_styxrpc_name(args + 1, option, sizeof(option)) || std::strcmp(option, "legacy"))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char bytes[STYXRPC_NAMED_CARRIER_MAX];
    size_t size;
    const unsigned char *input = bytes;
    FVM_Result status = FVM_OK;
    if (!fvm_styxrpc_byte_span(context, args, &input, &size))
    {
        status = fvm_styxrpc_bytes(context, args, bytes, sizeof(bytes), &size);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    const FVM_NamedRoute binding = route(static_cast<FVM_StyxRpcMovies *>(state));
    if (legacy)
    {
        return size <= sizeof(bytes) && styxrpc_cell_value(input, size) ?
            fvm_named_decode(context, binding, input, size, out) :
            FVM_INVALID_ARGUMENT;
    }
    return copied_record(input, size) ?
        fvm_record_decode(context, binding, FVM_RECORD_MIXED, input, size, out) : FVM_INVALID_ARGUMENT;
}


/* EN: Select the paired registry that issues and holds the carrier's leases.
 * RU: Выбрать реестр пары, выдающий и удерживающий аренды носителя. */
FVM_NamedRoute carrier_route(FVM_Context *context)
{
    FVM_StyxRpcMovies *movies = context->styxrpc_movies;
    FVM_NamedRoute binding = route(movies);
    binding.client = movies->named ? movies->named : movies->binding->client;
    return binding;
}
}


/* EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" void fvm_styxrpc_carrier_bind(FVM_Context *context, FVM_StyxRpcMovies *movies)
{
    context->styxrpc_movies = movies;
}


/* EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" int fvm_styxrpc_carrier_active(FVM_Context *context, const char *shape)
{
    return context->styxrpc_movies && !std::strcmp(shape, "(a[y])");
}


/* [GC:] EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" FVM_Result fvm_styxrpc_byte_value(FVM_Context *context, const void *bytes, size_t size, FVM_Value *out)
{
    FVM_SUnified view = FVM_SUnified();
    view.body = static_cast<const unsigned char *>(bytes);
    view.body_size = size;
    return fvm_record_object(context, view, true, out);
}


/* EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" int fvm_styxrpc_byte_span(FVM_Context *context, const FVM_Value *value,
    const unsigned char **bytes, size_t *size)
{
    bool body;
    const FVM_SUnified *view = fvm_record_view(context, value, &body);
    if (!view || !body)
    {
        return 0;
    }
    *bytes = view->body;
    *size = view->body_size;
    return 1;
}


/* [GC:] EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" FVM_Result fvm_styxrpc_carrier_pack(FVM_Context *context, const FVM_Value *value, unsigned flags,
    FVM_StyxCarrier *held, FVM_Value *packet)
{
    if ((flags & FVM_CHANNEL_COPY) && fvm_is_variable_ref(value))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_NamedRoute binding = carrier_route(context);
    EncodedFrame frame;
    FVM_Result status = fvm_record_encode_flags(context, binding, value, flags, &frame.bytes, &frame.size);
    if (status != FVM_OK)
    {
        return status;
    }
    const int kind = styxrpc_named_carrier_class(frame.bytes, frame.size);
    if (!kind)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (kind == 1)
    {
        return fvm_styxrpc_byte_value(context, frame.bytes, frame.size, packet);
    }
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    if (styxrpc_carrier_reserve_until(binding.client, frame.bytes, frame.size, held->token,
        worker ? fvm_styxrpc_worker_stopped : NULL, worker) != STYXRPC_IO_OK)
    {
        return FVM_ERROR;
    }
    held->issuer = binding.client;
    unsigned char ticket[STYXRPC_CARRIER_TICKET + FVM_SUNIFIED_OVERHEAD];
    size_t size;
    if (fvm_sunified_write(STYXRPC_SRECORD_TICKET, held->token, sizeof(held->token),
        ticket, sizeof(ticket), &size) != FVM_S_OK)
    {
        return FVM_ERROR;
    }
    return fvm_styxrpc_byte_value(context, ticket, size, packet);
}


/* EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" void fvm_styxrpc_carrier_discard(FVM_StyxCarrier *held)
{
    if (held->issuer)
    {
        styxrpc_carrier_drop(held->issuer, held->token);
        held->issuer = NULL;
    }
}


namespace
{


/* EN: Borrow the ticket from a complete checked byte element, or return NULL.
 * RU: Заимствовать жетон из целого проверенного байтового элемента или вернуть NULL. */
const unsigned char *element_ticket(const void *bytes, size_t size)
{
    FVM_SRecord element, array;
    FVM_SUnified ticket;
    size_t used;
    if (fvm_srecord_read(bytes, size, STYXRPC_MANAGED_LIMIT, &element, &used) != FVM_S_OK ||
        used != size || element.tag != STYXRPC_CHANNEL_ELEMENT_TAG ||
        fvm_srecord_read(element.payload, element.size, STYXRPC_MANAGED_LIMIT, &array, &used) != FVM_S_OK ||
        used != element.size || array.tag != STYXRPC_VALUE_BYTE_ARRAY ||
        !styxrpc_named_srecord_read(array.payload, array.size, &ticket) ||
        ticket.tag != STYXRPC_SRECORD_TICKET || ticket.body_size != STYXRPC_CARRIER_TICKET)
    {
        return NULL;
    }
    return ticket.body;
}


struct MailboxCleanup
{
    StyxClient *issuer; /* Owned native peer connection, independent of a VM. */
    size_t count;      /* Tickets from the retired two-direction buffer. */
    unsigned char tickets[2U * STYXRPC_CHANNEL_GROUP_CAPACITY][STYXRPC_CARRIER_TICKET]; /* Exact unread transfers. */
};


/* EN: Copy a token while the retiring mailbox still owns its frozen slots.
 * RU: Скопировать жетон, пока отзываемая очередь владеет замороженными слотами. */
void collect_ticket(void *state, const void *bytes, size_t size)
{
    MailboxCleanup *cleanup = static_cast<MailboxCleanup *>(state);
    const unsigned char *ticket = element_ticket(bytes, size);
    if (ticket && cleanup->count < sizeof(cleanup->tickets) / sizeof(cleanup->tickets[0]))
    {
        std::memcpy(cleanup->tickets[cleanup->count++], ticket, STYXRPC_CARRIER_TICKET);
    }
}


/* EN: Retire unread transfers outside dispatcher and collector locks.
 * RU: Освободить непрочитанные передачи вне диспетчера и сборщика. */
void *retire_mailbox(void *state)
{
    MailboxCleanup *cleanup = static_cast<MailboxCleanup *>(state);
    for (size_t i = 0; i < cleanup->count; ++i)
    {
        styxrpc_carrier_drop(cleanup->issuer, cleanup->tickets[i]);
    }
    styxclientfree(cleanup->issuer);
    std::free(cleanup);
    return NULL;
}


/* EN: Transfer cleanup to a native worker when network retirement is needed.
 * A failure to schedule falls back to the closing session's ticket teardown.
 * RU: При необходимости передать сетевую очистку нативному потоку.
 * При отказе запуска жетоны освободятся при закрытии сессии. */
void finish_mailbox(void *state)
{
    MailboxCleanup *cleanup = static_cast<MailboxCleanup *>(state);
    pthread_attr_t attributes;
    pthread_t thread;
    if (cleanup->count && !pthread_attr_init(&attributes))
    {
        const int started = !pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED) &&
            !pthread_create(&thread, &attributes, retire_mailbox, cleanup);
        pthread_attr_destroy(&attributes);
        if (started)
        {
            return;
        }
    }
    styxclientfree(cleanup->issuer);
    std::free(cleanup);
}
}


/* EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" void fvm_styxrpc_carrier_discard_element(FVM_Context *context, const void *bytes, size_t size)
{
    const unsigned char *ticket = element_ticket(bytes, size);
    if (ticket)
    {
        styxrpc_carrier_drop(carrier_route(context).client, ticket);
    }
}


/* EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" int fvm_styxrpc_carrier_mailbox(FVM_Context *context, StyxRpcChannelMailbox *mailbox,
    const char *shape, unsigned slots)
{
    if (!slots || !fvm_styxrpc_carrier_active(context, shape))
    {
        return 1;
    }
    MailboxCleanup *cleanup = static_cast<MailboxCleanup *>(std::calloc(1, sizeof(MailboxCleanup)));
    if (!cleanup)
    {
        return 0;
    }
    cleanup->issuer = carrier_route(context).client;
    if (!styxclientretain(cleanup->issuer))
    {
        std::free(cleanup);
        return 0;
    }
    if (!styxrpc_channel_mailbox_cleanup(mailbox, collect_ticket, finish_mailbox, cleanup))
    {
        finish_mailbox(cleanup);
        return 0;
    }
    return 1;
}


/* [GC:] EN/RU: See channel_carrier.h. / См. channel_carrier.h. */
extern "C" FVM_Result fvm_styxrpc_carrier_unpack(FVM_Context *context, const FVM_Value *packet,
    unsigned flags, FVM_Value *out)
{
    if (packet->type == FVM_VALUE_UNDEFINED || packet->type == FVM_VALUE_NULL)
    {
        *out = *packet;
        return FVM_OK;
    }
    FVM_ObjectRootScope keep(context, packet->type == FVM_VALUE_OBJECT ? packet->object : NULL);
    const unsigned char *bytes;
    size_t size;
    unsigned char storage[STYXRPC_NAMED_CARRIER_MAX];
    FVM_SUnified view;
    if (!fvm_styxrpc_byte_span(context, packet, &bytes, &size))
    {
        if (fvm_styxrpc_bytes(context, packet, storage, sizeof(storage), &size) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bytes = storage;
    }
    if (size > STYXRPC_NAMED_CARRIER_MAX || !styxrpc_named_srecord_read(bytes, size, &view))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_NamedRoute binding = carrier_route(context);
    const FVM_RecordMode mode = fvm_record_projection(flags, FVM_RECORD_MIXED);
    if (view.tag != STYXRPC_SRECORD_TICKET)
    {
        return styxrpc_named_carrier_class(bytes, size) == 1 ?
            fvm_record_decode(context, binding, mode, bytes, size, out) : FVM_INVALID_ARGUMENT;
    }
    EncodedFrame claimed;
    StyxRpcVfsFile *lease = NULL;
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    if (view.body_size != STYXRPC_CARRIER_TICKET ||
        styxrpc_carrier_take_until(binding.client, view.body, &claimed.bytes, &claimed.size, &lease,
            worker ? fvm_styxrpc_worker_stopped : NULL, worker) != STYXRPC_IO_OK)
    {
        return FVM_ERROR;
    }
    FVM_Result status = fvm_record_decode(context, binding, mode, claimed.bytes, claimed.size, out);
    if (status == FVM_OK)
    {
        status = fvm_record_keep_lease(context, out, &lease);
    }
    styxrpc_vfs_close(lease, 0);
    return status;
}


/* [GC:] EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" FVM_Result fvm_styxrpc_val_members(FVM_Context *context, FVM_Object *object, FVM_StyxRpcMovies *movies)
{
    static const char *const names[] = {"newTable", "packVal", "unpackVal"};
    static const FVM_NativeFunction methods[] = {new_table, pack_val, unpack_val};
    FVM_Result status = FVM_OK;
    for (size_t i = 0; status == FVM_OK && i < sizeof methods / sizeof methods[0]; ++i)
    {
        status = fvm_object_define_method_rooted(context, object, names[i], methods[i], movies, NULL);
    }
    return status;
}
