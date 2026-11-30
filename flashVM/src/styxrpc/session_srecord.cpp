/* Copyright (c) 2026 bhgv
 * [GC:] EN: Adapt unified S-record framing to channel values and VFS constructors.
 * RU: Связать единые S-записи со значениями канала и конструкторами VFS.
 */
#include "session_srecord.hpp"
#include "../core/runtime.hpp"
#include "../capi/channel_options.h"
#include "../capi/variable_refs.hpp"
#include "styxrpc/named_cell.h"
#include <cstdlib>
#include <cstring>

extern "C"
{
#include "managed_values.h"
#include "session_methods.h"
}

namespace
{


/* EN: Allocate and frame a borrowed body under the channel's complete byte quota.
 * RU: Выделить и упаковать заимствованное тело с квотой полного кадра канала. */
FVM_Result pack(unsigned long tag, const unsigned char *body, size_t length,
    unsigned char **out, size_t *size)
{
    size_t count;
    if (fvm_sunified_write(tag, body, length, NULL, 0, &count) != FVM_S_OK || count > STYXRPC_NAMED_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *wire = static_cast<unsigned char *>(std::malloc(count));
    if (!wire)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (fvm_sunified_write(tag, body, length, wire, count, &count) != FVM_S_OK)
    {
        std::free(wire);
        return FVM_INVALID_ARGUMENT;
    }
    *out = wire;
    *size = count;
    return FVM_OK;
}


/* EN: Decode an exact integer whose byte width was already validated.
 * RU: Декодировать точное целое, ширина которого уже проверена. */
FVM_Result unpack_integer(FVM_Context *context, const FVM_SUnified &record, FVM_Value *out)
{
    uint64_t bits = 0;
    for (size_t i = 0; i < record.body_size; ++i)
    {
        bits = (bits << 8) | record.body[i];
    }
    if (record.tag == STYXRPC_SRECORD_INT64)
    {
        const int64_t value = bits <= INT64_MAX ? static_cast<int64_t>(bits) :
            -1 - static_cast<int64_t>(UINT64_MAX - bits);
        return fvm_styxrpc_return_big(context, value, out);
    }
    const int64_t value = bits <= INT32_MAX ? static_cast<int64_t>(bits) :
        -1 - static_cast<int64_t>(UINT32_MAX - bits);
    fvm_value_number(out, static_cast<double>(value));
    return FVM_OK;
}


/* [GC:] EN: Read a dense Array of integer octets into a separately owned buffer.
 * RU: Прочитать плотный Array целых байтов в отдельный собственный буфер. */
FVM_Result read_array(const FVM_Value *value, unsigned char **bytes, size_t *size)
{
    if (value->type != FVM_VALUE_OBJECT || value->object->resource_kind != FVM_RESOURCE_ARRAY ||
        !value->object->resource_result_valid || value->object->resource_result.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Object &array = *value->object;
    const double length = array.resource_result.number;
    if (!(length >= 0 && length <= STYXRPC_NAMED_MAX) || length != array.indexed.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *owned = static_cast<unsigned char *>(std::malloc(length ? static_cast<size_t>(length) : 1));
    if (!owned)
    {
        return FVM_OUT_OF_MEMORY;
    }
    unsigned long index = 0;
    for (fvm_detail::map<unsigned long, FVM_Value>::const_iterator it = array.indexed.begin();
        it != array.indexed.end(); ++it, ++index)
    {
        const FVM_Value &item = it->second;
        if (it->first != index || item.type != FVM_VALUE_NUMBER ||
            !(item.number >= 0 && item.number <= 255) || item.number != static_cast<unsigned char>(item.number))
        {
            std::free(owned);
            return FVM_INVALID_ARGUMENT;
        }
        owned[index] = static_cast<unsigned char>(item.number);
    }
    *bytes = owned;
    *size = index;
    return FVM_OK;
}


/* [GC:] EN: Copy a dense byte Array as standalone SRecordData.
 * RU: Скопировать плотный байтовый Array в отдельный SRecordData. */
FVM_Result new_body(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    if (argc != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SUnified record = FVM_SUnified();
    unsigned char *bytes;
    FVM_Result status = read_array(args, &bytes, &record.body_size);
    if (status == FVM_OK)
    {
        record.body = bytes;
        status = fvm_record_object(context, record, true, out);
        std::free(bytes);
    }
    return status;
}


/* [GC:] EN: Inspect a complete byte Array, or build a record from tag and body.
 * RU: Проверить полный байтовый Array или собрать запись из тега и тела. */
FVM_Result new_record(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    if (argc != 1 && argc != 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (argc == 2 && (args->type != FVM_VALUE_NUMBER || !(args->number > 0 && args->number <= FVM_SRECORD_U32) ||
        args->number != static_cast<unsigned long>(args->number)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value *input = args + argc - 1;
    bool body = false;
    const FVM_SUnified *object = fvm_record_view(context, input, &body);
    unsigned char *owned = NULL;
    size_t size;
    FVM_Result status = FVM_OK;
    if (!object)
    {
        status = read_array(input, &owned, &size);
    }
    else
    {
        size = body ? object->body_size : object->size;
    }
    if (status != FVM_OK)
    {
        return status;
    }
    const unsigned char *data = object ? (body ? object->body : object->wire) : owned;
    unsigned char *packed = NULL;
    if (argc == 2)
    {
        status = pack(static_cast<unsigned long>(args->number), data, size, &packed, &size);
        data = packed;
    }
    if (status == FVM_OK)
    {
        FVM_SUnified record;
        status = styxrpc_named_srecord_read(data, size, &record) ?
            fvm_record_object(context, record, false, out, true, input) : FVM_INVALID_ARGUMENT;
    }
    std::free(packed);
    std::free(owned);
    return status;
}
}


/* EN/RU: See session_srecord.hpp. / См. session_srecord.hpp. */
bool fvm_record_mode(const FVM_Value *value, FVM_RecordMode *mode)
{
    char name[12];
    if (!fvm_styxrpc_name(value, name, sizeof(name)))
    {
        return false;
    }
    if (!std::strcmp(name, "mixed"))
    {
        *mode = FVM_RECORD_MIXED;
    }
    else if (!std::strcmp(name, "bytes"))
    {
        *mode = FVM_RECORD_BYTES;
    }
    else if (!std::strcmp(name, "srecord"))
    {
        *mode = FVM_RECORD_WIRE;
    }
    else if (!std::strcmp(name, "legacy"))
    {
        *mode = FVM_RECORD_LEGACY;
    }
    else
    {
        return false;
    }
    return true;
}


/* EN/RU: See session_srecord.hpp. / См. session_srecord.hpp. */
FVM_RecordMode fvm_record_projection(unsigned flags, FVM_RecordMode fallback)
{
    if (flags & FVM_CHANNEL_SRECORD)
    {
        return FVM_RECORD_WIRE;
    }
    if (flags & FVM_CHANNEL_SRECORD_DATA)
    {
        return FVM_RECORD_BODY;
    }
    return fallback;
}


/* [GC:] EN/RU: See session_srecord.hpp. / См. session_srecord.hpp. */
FVM_Result fvm_record_encode(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, bool copy, bool nested, unsigned char **wire, size_t *size)
{
    bool body = false;
    const FVM_SUnified *record = fvm_record_view(context, value, &body);
    if (record)
    {
        if (body)
        {
            const unsigned long tag = record->wire ? record->tag : STYXRPC_SRECORD_BYTES;
            return pack(tag, record->body, record->body_size, wire, size);
        }
        unsigned char *bytes = static_cast<unsigned char *>(std::malloc(record->size));
        if (!bytes)
        {
            return FVM_OUT_OF_MEMORY;
        }
        std::memcpy(bytes, record->wire, record->size);
        *size = record->size;
        *wire = bytes;
        return FVM_OK;
    }
    unsigned char *legacy;
    size_t length;
    FVM_Result status = copy ? fvm_named_encode(context, route, value, &legacy, &length) :
        fvm_named_encode_message(context, route, value, &legacy, &length);
    if (status == FVM_OK)
    {
        if (nested && (legacy[0] == STYXRPC_NAMED_VECTOR || legacy[0] == STYXRPC_NAMED_STRUCTURED))
        {
            status = styxrpc_named_srecord_pack_container(legacy, length, wire, size) ? FVM_OK : FVM_INVALID_ARGUMENT;
        }
        else
        {
            status = pack(legacy[0], legacy + 1, length - 1, wire, size);
        }
        std::free(legacy);
    }
    return status;
}


/* [GC:] EN/RU: See session_srecord.hpp. / См. session_srecord.hpp. */
FVM_Result fvm_record_encode_flags(FVM_Context *context, const FVM_NamedRoute &route,
    const FVM_Value *value, unsigned flags, bool nested, unsigned char **wire, size_t *size)
{
    const unsigned projection = flags & FVM_CHANNEL_RECORD_MASK;
    const bool copy = (flags & FVM_CHANNEL_COPY) != 0;
    if (copy && fvm_is_variable_ref(value))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!projection)
    {
        return fvm_record_encode(context, route, value, copy, nested, wire, size);
    }
    const bool want_body = projection == FVM_CHANNEL_SRECORD_DATA;
    bool is_body = false;
    if (fvm_record_view(context, value, &is_body))
    {
        return want_body == is_body ?
            fvm_record_encode(context, route, value, copy, nested, wire, size) : FVM_INVALID_ARGUMENT;
    }
    unsigned char *bytes;
    size_t length;
    FVM_Result status = read_array(value, &bytes, &length);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_SUnified view;
    if (!want_body && styxrpc_named_srecord_read_profile(bytes, length, nested, &view))
    {
        *wire = bytes;
        *size = length;
        return FVM_OK;
    }
    status = want_body ? pack(STYXRPC_SRECORD_BYTES, bytes, length, wire, size) : FVM_INVALID_ARGUMENT;
    std::free(bytes);
    return status;
}


/* [GC:] EN/RU: See session_srecord.hpp. / См. session_srecord.hpp. */
FVM_Result fvm_record_legacy_view(FVM_Context *context, FVM_RecordMode mode,
    const unsigned char *bytes, size_t size, FVM_Value *out)
{
    if (!size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *wire;
    size_t length;
    FVM_Result status = pack(bytes[0], bytes + 1, size - 1, &wire, &length);
    if (status == FVM_OK)
    {
        FVM_SUnified view;
        status = styxrpc_named_srecord_read_profile(wire, length, false, &view) ?
            fvm_record_object(context, view, mode == FVM_RECORD_BODY, out, false) : FVM_INVALID_ARGUMENT;
        std::free(wire);
    }
    return status;
}


/* [GC:] EN/RU: See session_srecord.hpp. / См. session_srecord.hpp. */
FVM_Result fvm_record_decode(FVM_Context *context, const FVM_NamedRoute &route, FVM_RecordMode mode, bool nested,
    const unsigned char *wire, size_t size, FVM_Value *out)
{
    FVM_SUnified record;
    if (!styxrpc_named_srecord_read_profile(wire, size, nested, &record) ||
        (mode == FVM_RECORD_BYTES && record.tag != STYXRPC_SRECORD_BYTES))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool container = nested && (record.tag == STYXRPC_SRECORD_VECTOR || record.tag == STYXRPC_SRECORD_STRUCTURE);
    if (mode == FVM_RECORD_MIXED && record.tag >= STYXRPC_SRECORD_INT32 && record.tag <= STYXRPC_SRECORD_INT64)
    {
        return unpack_integer(context, record, out);
    }
    if (mode == FVM_RECORD_WIRE || mode == FVM_RECORD_BODY || (record.tag > STYXRPC_NAMED_STRUCTURED && !container))
    {
        const bool body = mode == FVM_RECORD_BODY || (mode != FVM_RECORD_WIRE && record.tag == STYXRPC_SRECORD_BYTES);
        return fvm_record_object(context, record, body, out, nested);
    }
    size_t length;
    unsigned char *legacy;
    if (container)
    {
        if (!styxrpc_named_srecord_unpack_container(wire, size, &legacy, &length))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    else
    {
        length = 1 + record.body_size;
        legacy = static_cast<unsigned char *>(std::malloc(length));
        if (!legacy)
        {
            return FVM_OUT_OF_MEMORY;
        }
        legacy[0] = static_cast<unsigned char>(record.tag);
        std::memcpy(legacy + 1, record.body, record.body_size);
    }
    FVM_Result status = fvm_named_decode(context, route, legacy, length, out);
    std::free(legacy);
    return status;
}


/* [GC:] EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" FVM_Result fvm_styxrpc_record_members(FVM_Context *context, FVM_Object *vfs)
{
    FVM_Result status = fvm_object_define_method_rooted(context, vfs, "srecordData", new_body, NULL, NULL);
    return status == FVM_OK ?
        fvm_object_define_method_rooted(context, vfs, "srecord", new_record, NULL, NULL) : status;
}


/* [GC:] EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" FVM_Result fvm_styxrpc_exchange_record_encode(FVM_Context *context, const FVM_Value *value, unsigned flags,
    unsigned char **wire, size_t *size)
{
    const FVM_NamedRoute route = {NULL, NULL, NULL};
    if (fvm_is_variable_ref(value))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *frame;
    size_t extent;
    FVM_Result status = fvm_record_encode_flags(context, route, value, flags | FVM_CHANNEL_COPY, true, &frame, &extent);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_SUnified record;
    if (!styxrpc_named_srecord_read(frame, extent, &record) ||
        record.tag == STYXRPC_NAMED_CELL_REF || record.tag == STYXRPC_SRECORD_TICKET)
    {
        std::free(frame);
        return FVM_INVALID_ARGUMENT;
    }
    *wire = frame;
    *size = extent;
    return FVM_OK;
}


/* [GC:] EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" FVM_Result fvm_styxrpc_exchange_record_decode(FVM_Context *context,
    const unsigned char *wire, size_t size, unsigned flags, FVM_Value *out)
{
    FVM_SUnified record;
    if (!styxrpc_named_srecord_read(wire, size, &record) || record.tag == STYXRPC_SRECORD_TICKET)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (flags & FVM_CHANNEL_RECORD_MASK)
    {
        return fvm_record_object(context, record, (flags & FVM_CHANNEL_SRECORD_DATA) != 0, out);
    }
    if (record.tag == STYXRPC_NAMED_VALUE || record.tag == STYXRPC_NAMED_UNDEFINED ||
        (record.tag >= STYXRPC_SRECORD_INT32 && record.tag <= STYXRPC_SRECORD_INT64))
    {
        const FVM_NamedRoute route = {NULL, NULL, NULL};
        return fvm_record_decode(context, route, FVM_RECORD_MIXED, true, wire, size, out);
    }
    return fvm_record_object(context, record, record.tag == STYXRPC_SRECORD_BYTES, out);
}
