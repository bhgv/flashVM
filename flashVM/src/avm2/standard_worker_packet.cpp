/* Copyright (c) 2026 bhgv
 * [GC:] EN: Worker payload codec, never retaining pointers into a guest heap.
 * RU: Кодек пакетов Worker, не удерживающий указатели в гостевую кучу.
 */
#include "standard_message_channel.hpp"
#include "standard_sync.hpp"
#include "byte_array_shared.hpp"
#include "amf3.hpp"
#include "activation.hpp"
#include "host_bindings.hpp"
#include "native_library.hpp"
#include <algorithm>

namespace fvm_avm2
{
/* EN/RU: See standard_worker_state.hpp. / См. standard_worker_state.hpp. */
void StandardWorkerPacket::swap(StandardWorkerPacket &other)
{
    std::swap(type, other.type);
    std::swap(number, other.number);
    std::swap(boolean, other.boolean);
    std::swap(channel, other.channel);
    std::swap(sync_id, other.sync_id);
    std::swap(shared_id, other.shared_id);
    text.swap(other.text);
    wire.swap(other.wire);
}

/* [GC:] EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
FVM_Result pack_worker_value(FVM_Context *context, StandardWorkers &session,
    const FVM_Value &value, StandardWorkerPacket &packet)
{
    if (value.metatable || (value.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&value) > StandardWorkerStringLimit))
    {
        return raise_error(context, NativeArgumentError, "Worker payload outside supported transport", 2004);
    }
    packet.type = value.type;
    packet.number = value.number;
    packet.boolean = value.boolean;
    if (value.type == FVM_VALUE_OBJECT)
    {
        ByteArray *bytes = byte_array(context, value);
        if (bytes && bytes->shared())
        {
            if (!byte_array_shareable_admitted(context) || bytes->shared_arena() != session.group->shared_bytes)
            {
                return raise_error(context, NativeArgumentError, "Shared ByteArray requires its FP11.5 Worker group", 2004);
            }
            packet.shared_id = bytes->shared_id();
            return FVM_OK;
        }
        StandardChannelRecord *channel = standard_channel_record(session, value.object);
        if (channel)
        {
            packet.channel = channel->index;
            return FVM_OK;
        }
        StandardSyncRecord *sync = standard_sync_record(session, value.object);
        if (sync)
        {
            if (!standard_worker_admitted(context, sync->kind))
            {
                return raise_error(context, NativeArgumentError, "Synchronization requires FP11.5", 2004);
            }
            packet.sync_id = sync->index;
            return FVM_OK;
        }
        const FVM_Result status = write_amf3_transport(context, value,
            std::min(byte_array_limit(context), StandardWorkerStringLimit), packet.wire);
        return status == FVM_UNSUPPORTED || status == FVM_INVALID_ARGUMENT ?
            raise_error(context, NativeArgumentError, "Unsupported Worker object transport", 2004) : status;
    }
    if (value.type == FVM_VALUE_STRING)
    {
        packet.text = fvm_detail::string(value.string, fvm_value_string_size(&value));
    }
    return FVM_OK;
}

/* [GC:] EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
FVM_Result unpack_worker_value(FVM_Context *context, StandardWorkers &session,
    const StandardWorkerPacket &packet, FVM_Value &out)
{
    fvm_value_undefined(&out);
    switch (packet.type)
    {
    case FVM_VALUE_OBJECT:
        if (packet.shared_id != static_cast<size_t>(-1))
        {
            if (!byte_array_shareable_admitted(context))
            {
                return raise_error(context, NativeReferenceError, "Shared ByteArray requires FP11.5", 1069);
            }
            const FVM_Result created = new_byte_array(context, 3, out);
            return created == FVM_OK ? byte_array(context, out)->attach_shared(*session.group->shared_bytes, packet.shared_id) : created;
        }
        if (packet.sync_id != StandardSyncLimit)
        {
            return standard_sync_facade(context, session, packet.sync_id, out);
        }
        if (packet.channel != StandardChannelLimit)
        {
            return standard_channel_facade(context, session, packet.channel, out);
        }
        {
            size_t used = 0;
            const FVM_Result status = read_amf3_transport(context, packet.wire.begin(), packet.wire.size(), out, used);
            return status == FVM_OK && used != packet.wire.size() ? FVM_ERROR : status;
        }
    case FVM_VALUE_STRING:
        return fvm_native_result(context, fvm_value_string_bytes(&out, packet.text.c_str(), packet.text.size()), &out);
    case FVM_VALUE_NUMBER:
        fvm_value_number(&out, packet.number);
        break;
    case FVM_VALUE_BOOLEAN:
        fvm_value_boolean(&out, packet.boolean);
        break;
    case FVM_VALUE_NULL:
        out.type = FVM_VALUE_NULL;
        break;
    default:
        break;
    }
    return FVM_OK;
}
}
