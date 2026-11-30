/* Copyright (c) 2026 bhgv
 * [ASINC] [GC:] EN: Carry portable values and exact export references over typed byte channels.
 * RU: Передавать значения и точные ссылки по типизированным байтовым каналам.
 */
#include "session_module_refs.hpp"
#include "session_srecord.hpp"
#include "flashvm/worker.h"
#include "channel_local.h"
#include "../avm1/handlers/support.hpp"
#include "../capi/channel_options.h"
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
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


/* EN: Borrow only an open typed channel with one array of byte per message.
 * RU: Заимствовать только открытый типизированный канал с массивом byte в сообщении. */
bool typed_carrier(FVM_Context *context, const FVM_Value &value)
{
    const StyxRpcChannelQueue *local = fvm_styxrpc_local_channel_queue(context, &value);
    if (local)
    {
        return !std::strcmp(local->grant.shape, "(a[y])");
    }
    const FVM_StyxRemoteChannel *remote = fvm_styxrpc_channel_lookup(context, value.object);
    return remote && remote->set && !std::strcmp(remote->grant.shape, "(a[y])");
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
        fvm_record_encode(context, binding, args, true, true, &frame.bytes, &frame.size);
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
    FVM_Result status = fvm_styxrpc_bytes(context, args, bytes, sizeof(bytes), &size);
    if (status != FVM_OK)
    {
        return status;
    }
    const FVM_NamedRoute binding = route(static_cast<FVM_StyxRpcMovies *>(state));
    if (legacy)
    {
        return styxrpc_cell_value(bytes, size) ? fvm_named_decode(context, binding, bytes, size, out) :
            FVM_INVALID_ARGUMENT;
    }
    return copied_record(bytes, size) ?
        fvm_record_decode(context, binding, FVM_RECORD_MIXED, true, bytes, size, out) : FVM_INVALID_ARGUMENT;
}


/* EN: Check the required value and optional NOWAIT/COPY bit flags.
 * RU: Проверить обязательное значение и необязательные биты NOWAIT/COPY. */
int send_flags(unsigned argc, const FVM_Value *args)
{
    if (argc == 1)
    {
        return 0;
    }
    const int maximum = FVM_CHANNEL_NOWAIT | FVM_CHANNEL_COPY;
    if (argc != 2 || args[1].type != FVM_VALUE_NUMBER ||
        !(args[1].number >= 0 && args[1].number <= maximum))
    {
        return -1;
    }
    const int mode = static_cast<int>(args[1].number);
    return mode == args[1].number ? mode : -1;
}


/* [GC:] EN: Encode one carrier-compatible value or mixed graph, then send it.
 * The original publication must stay live through use by the other VM.
 * RU: Закодировать допустимое значение или смешанный граф и отправить его.
 * Исходная публикация должна оставаться действующей до завершения обращений. */
FVM_Result send_legacy(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    const int flags = send_flags(argc, args);
    if (!self || self->resource_kind != FVM_RESOURCE_STYXRPC_REF_CHANNEL || flags < 0 ||
        ((flags & FVM_CHANNEL_COPY) && fvm_is_variable_ref(args)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_NamedRoute binding = route(static_cast<FVM_StyxRpcMovies *>(state));
    EncodedFrame frame;
    FVM_Result status = flags & FVM_CHANNEL_COPY ? FVM_NOT_FOUND :
        fvm_named_encode_structured(context, binding, args, false, &frame.bytes, &frame.size);
    if (status == FVM_NOT_FOUND)
    {
        status = fvm_named_encode(context, binding, args, &frame.bytes, &frame.size);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (!styxrpc_named_carrier_value(frame.bytes, frame.size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionRoots roots(context, 2);
    FVM_Value *packet = roots.values.begin();
    status = array_from_frame(context, frame, packet);
    if (status == FVM_OK)
    {
        fvm_value_number(packet + 1, flags & FVM_CHANNEL_NOWAIT);
        status = fvm_object_call(context, self->resource_result.object, "send", argc, packet, out);
    }
    return status;
}


/* [GC:] EN: Decode one portable frame and attach its admitted exact references.
 * Return the carrier's undefined when the optional probe found no value.
 * RU: Разобрать переносимый кадр и присоединить допустимые точные ссылки.
 * При пустой пробе сохранить undefined от канала-носителя. */
FVM_Result recv_legacy(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    if (!self || self->resource_kind != FVM_RESOURCE_STYXRPC_REF_CHANNEL || fvm_channel_as_mode(argc, args, 0) < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value packet;
    FVM_Result status = fvm_object_call(context, self->resource_result.object, "recv", argc, args, &packet);
    if (status != FVM_OK)
    {
        return status;
    }
    if (packet.type == FVM_VALUE_UNDEFINED)
    {
        *out = packet;
        return FVM_OK;
    }
    FVM_ObjectRootScope keep(context, packet.type == FVM_VALUE_OBJECT ? packet.object : NULL);
    unsigned char bytes[STYXRPC_NAMED_CARRIER_MAX];
    size_t size;
    status = fvm_styxrpc_bytes(context, &packet, bytes, sizeof(bytes), &size);
    if (status != FVM_OK || !styxrpc_named_carrier_value(bytes, size))
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    return fvm_named_decode(context, route(static_cast<FVM_StyxRpcMovies *>(state)), bytes, size, out);
}

/* EN: Select the paired named registry as issuer of the carrier's leased cells.
 * RU: Выбрать общий реестр пары как владельца аренд байтового носителя. */
FVM_NamedRoute carrier_route(FVM_StyxRpcMovies *movies)
{
    FVM_NamedRoute binding = route(movies);
    binding.client = movies->named ? movies->named : movies->binding->client;
    return binding;
}


/* [GC:] EN: Frame one value, then transfer a broker ticket only when leases
 * are needed. A definitely rejected enqueue retires the unused ticket.
 * RU: Обрамить значение и передать жетон реестра для аренды. Если носитель
 * точно отказал в очереди, освободить непереданный жетон. */
FVM_Result send_record(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    const int flags = send_flags(argc, args);
    if (!self || self->resource_kind != FVM_RESOURCE_STYXRPC_REF_CHANNEL || flags < 0 ||
        ((flags & FVM_CHANNEL_COPY) && fvm_is_variable_ref(args)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_NamedRoute binding = carrier_route(static_cast<FVM_StyxRpcMovies *>(state));
    EncodedFrame frame;
    FVM_Result status = fvm_record_encode(context, binding, args, (flags & FVM_CHANNEL_COPY) != 0,
        true, &frame.bytes, &frame.size);
    if (status != FVM_OK)
    {
        return status;
    }
    const int kind = styxrpc_named_carrier_class(frame.bytes, frame.size);
    if (!kind)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char token[STYXRPC_CARRIER_TICKET];
    EncodedFrame ticket;
    const EncodedFrame *outgoing = &frame;
    if (kind == 2)
    {
        FVM_Worker *worker = NULL;
        fvm_worker_current(context, &worker);
        if (styxrpc_carrier_reserve_until(binding.client, frame.bytes, frame.size, token,
            worker ? fvm_styxrpc_worker_stopped : NULL, worker) != STYXRPC_IO_OK)
        {
            return FVM_ERROR;
        }
        ticket.bytes = static_cast<unsigned char *>(std::malloc(sizeof(token) + FVM_SUNIFIED_OVERHEAD));
        if (!ticket.bytes || fvm_sunified_write(STYXRPC_SRECORD_TICKET, token, sizeof(token),
            ticket.bytes, sizeof(token) + FVM_SUNIFIED_OVERHEAD, &ticket.size) != FVM_S_OK)
        {
            styxrpc_carrier_drop(binding.client, token);
            return FVM_OUT_OF_MEMORY;
        }
        outgoing = &ticket;
    }
    FVM_ExecutionRoots roots(context, 2);
    FVM_Value *packet = roots.values.begin();
    status = array_from_frame(context, *outgoing, packet);
    if (status != FVM_OK)
    {
        if (kind == 2)
        {
            styxrpc_carrier_drop(binding.client, token);
        }
        return status;
    }
    fvm_value_number(packet + 1, flags & FVM_CHANNEL_NOWAIT);
    status = fvm_object_call(context, self->resource_result.object, "send", argc, packet, out);
    if (kind == 2 && status == FVM_OK && out->type == FVM_VALUE_BOOLEAN && !out->boolean)
    {
        styxrpc_carrier_drop(binding.client, token);
    }
    return status;
}


/* [GC:] EN: Redeem a transported token while a temporary fid pins the whole
 * graph, then let the decoded objects own their individual leases.
 * RU: Погасить жетон с удержанием графа временным fid, затем передать аренды
 * декодированным объектам. */
FVM_Result recv_record(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    if (!self || self->resource_kind != FVM_RESOURCE_STYXRPC_REF_CHANNEL || fvm_channel_as_mode(argc, args, 0) < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value packet;
    FVM_Result status = fvm_object_call(context, self->resource_result.object, "recv", argc, args, &packet);
    if (status != FVM_OK)
    {
        return status;
    }
    if (packet.type == FVM_VALUE_UNDEFINED)
    {
        *out = packet;
        return FVM_OK;
    }
    FVM_ObjectRootScope keep(context, packet.type == FVM_VALUE_OBJECT ? packet.object : NULL);
    unsigned char bytes[STYXRPC_NAMED_CARRIER_MAX];
    size_t size;
    FVM_SUnified view;
    status = fvm_styxrpc_bytes(context, &packet, bytes, sizeof(bytes), &size);
    if (status != FVM_OK || !styxrpc_named_srecord_read(bytes, size, &view))
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    const FVM_NamedRoute binding = carrier_route(static_cast<FVM_StyxRpcMovies *>(state));
    if (view.tag != STYXRPC_SRECORD_TICKET)
    {
        return styxrpc_named_carrier_class(bytes, size) == 1 ?
            fvm_record_decode(context, binding, FVM_RECORD_MIXED, true, bytes, size, out) : FVM_INVALID_ARGUMENT;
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
    status = fvm_record_decode(context, binding, FVM_RECORD_MIXED, true, claimed.bytes, claimed.size, out);
    styxrpc_vfs_close(lease, 0);
    return status;
}

}


/* [GC:] EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" FVM_Result fvm_styxrpc_module_ref_carrier(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_StyxRpcMovies *movies = static_cast<FVM_StyxRpcMovies *>(state);
    char option[sizeof("legacy")];
    const bool legacy = argc == 2;
    if (!movies || !movies->refs || !movies->binding->client || (argc != 1 && !legacy) ||
        (legacy && (!fvm_styxrpc_name(args + 1, option, sizeof(option)) || std::strcmp(option, "legacy"))) ||
        args[0].type != FVM_VALUE_OBJECT || !typed_carrier(context, args[0]))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *object;
    FVM_Result status = fvm_object_create(context, &object);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, object);
    object->resource_kind = FVM_RESOURCE_STYXRPC_REF_CHANNEL;
    object->resource_result = *args;
    object->resource_result_valid = true;
    status = fvm_object_define_method_rooted(context, object, "send", legacy ? send_legacy : send_record, state, object);
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object, "recv", legacy ? recv_legacy : recv_record, state, object);
    }
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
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
