/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stable channel identities, endpoint retirement, and owner-local notifications.
 * RU: Стабильные ID каналов, завершение концов и уведомления в контексте владельца.
 */
#include "standard_message_channel.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "service_events.hpp"
#include "flashvm/gc.h"
#include "../core/object_root_scope.hpp"
#include <memory>

namespace fvm_avm2
{
/* EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
StandardChannelRecord::StandardChannelRecord(StandardWorkerGroup &owner, size_t from, size_t to)
    : group(owner), index(StandardChannelLimit), sender(from), receiver(to),
      phase(StandardChannelOpen), head(0), count(0), notices(0)
{
    for (size_t i = 0; i < StandardChannelQueueLimit; ++i)
    {
        queue[i] = 0;
    }
}

/* EN: Destroy remaining native packets after workers join.
 * RU: Удалить оставшиеся нативные пакеты после join потоков. */
StandardChannelRecord::~StandardChannelRecord()
{
    for (size_t i = 0; i < StandardChannelQueueLimit; ++i)
    {
        delete queue[i];
    }
}

/* EN: Check endpoint liveness under the group lock.
 * RU: Проверить жив ли конец под lock группы. */
static bool retired(StandardWorkerRecord &worker)
{
    return worker.stop_requested || standard_worker_phase(worker) == StandardTerminated;
}

/* EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
void refresh_standard_channel(StandardChannelRecord &channel)
{
    if (channel.phase == StandardChannelClosed)
    {
        return;
    }
    const StandardChannelPhase previous = channel.phase;
    if (retired(*channel.group.records[channel.receiver]))
    {
        while (channel.count)
        {
            StandardWorkerPacket *packet = channel.queue[channel.head];
            channel.group.retained -= packet->bytes();
            delete packet;
            channel.queue[channel.head] = 0;
            channel.head = (channel.head + 1U) % StandardChannelQueueLimit;
            --channel.count;
        }
        channel.notices = 0;
        channel.phase = StandardChannelClosed;
    }
    else if (channel.phase == StandardChannelClosing || retired(*channel.group.records[channel.sender]))
    {
        channel.phase = channel.count ? StandardChannelClosing : StandardChannelClosed;
    }
    if (channel.phase != previous)
    {
        fvm_port_sync_signal_all(channel.group.sync);
    }
}

/* EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
const char *standard_channel_phase_name(StandardChannelPhase phase)
{
    return phase == StandardChannelOpen ? "open" : phase == StandardChannelClosing ? "closing" : "closed";
}

/* EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
StandardChannelRecord *standard_channel_record(StandardWorkers &session, FVM_Object *object)
{
    StandardWorkerLock lock(*session.group);
    for (size_t i = 0; i < session.group->channel_count; ++i)
    {
        if (object && session.channel_facades[i] == object)
        {
            return session.group->channels[i];
        }
    }
    return 0;
}

/* [GC:] EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
FVM_Result standard_channel_facade(FVM_Context *context, StandardWorkers &session, size_t id, FVM_Value &out)
{
    if (id >= StandardChannelLimit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!session.channel_facades[id])
    {
        StandardWorkerLock lock(*session.group);
        if (id >= session.group->channel_count)
        {
            return FVM_NOT_FOUND;
        }
        StandardChannelRecord &channel = *session.group->channels[id];
        refresh_standard_channel(channel);
        session.channel_reported[id] = channel.phase;
    }
    return standard_worker_local_facade(context, NativeStandardMessageChannel, session.channel_facades[id], out);
}

/* [GC:] EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
FVM_Result standard_channel_create(FVM_Context *context, StandardWorkers &session,
    StandardWorkerRecord &sender, const FVM_Value &receiver_value, FVM_Value &out)
{
    StandardWorkerRecord *receiver = receiver_value.type == FVM_VALUE_OBJECT ?
        standard_worker_record(session, receiver_value.object) : 0;
    if (!receiver || receiver == &sender || (session.current && session.current != sender.index &&
        session.current != receiver->index))
    {
        return raise_error(context, NativeArgumentError, "Invalid MessageChannel endpoints", 2004);
    }
    std::auto_ptr<StandardChannelRecord> candidate(new StandardChannelRecord(*session.group, sender.index, receiver->index));
    FVM_Object *local = 0;
    FVM_Result status = standard_worker_local_facade(context, NativeStandardMessageChannel, local, out);
    if (status != FVM_OK)
    {
        return status;
    }
    {
        StandardWorkerLock lock(*session.group);
        if (retired(sender) || retired(*receiver))
        {
            status = FVM_INVALID_ARGUMENT;
        }
        else if (session.group->channel_count >= StandardChannelLimit)
        {
            status = FVM_OUT_OF_MEMORY;
        }
        else
        {
            const size_t id = session.group->channel_count++;
            candidate->index = id;
            session.group->channels[id] = candidate.release();
            session.channel_facades[id] = local;
            session.channel_reported[id] = StandardChannelOpen;
            return FVM_OK;
        }
    }
    fvm_gc_unpin(context, local);
    fvm_value_undefined(&out);
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(context, NativeIllegalOperationError, "MessageChannel endpoint terminated", 0) : status;
}

/* [GC:] EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
FVM_Result read_standard_channel(FVM_Context *context, StandardWorkers &session,
    const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out)
{
    StandardChannelRecord *channel = standard_channel_record(session, receiver.object);
    if (!channel)
    {
        return raise_error(context, NativeReferenceError, "Stale MessageChannel", 1069);
    }
    StandardChannelPhase phase;
    bool available;
    {
        StandardWorkerLock lock(*session.group);
        refresh_standard_channel(*channel);
        phase = channel->phase;
        available = channel->count != 0;
    }
    if (core_name(key, "messageAvailable"))
    {
        fvm_value_boolean(&out, available);
        return FVM_OK;
    }
    return fvm_value_string(&out, standard_channel_phase_name(phase));
}

/* [GC:] EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
FVM_Result poll_standard_channels(FVM_Context *, StandardWorkers &session, int &pending)
{
    for (size_t i = 0; i < StandardChannelLimit; ++i)
    {
        bool message = false, change = false;
        StandardChannelPhase phase;
        {
            StandardWorkerLock lock(*session.group);
            if (i >= session.group->channel_count)
            {
                break;
            }
            StandardChannelRecord &channel = *session.group->channels[i];
            refresh_standard_channel(channel);
            phase = channel.phase;
            if (session.channel_facades[i])
            {
                if (channel.receiver == session.current && channel.notices)
                {
                    --channel.notices;
                    message = true;
                    if (channel.notices)
                    {
                        pending = 1;
                    }
                }
                change = (channel.receiver == session.current || channel.sender == session.current) &&
                    phase != session.channel_reported[i];
            }
        }
        if (message)
        {
            const FVM_Result status = service_event(*session.channel_facades[i], NativeEvent, "channelMessage");
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (change)
        {
            session.channel_reported[i] = phase;
            const FVM_Result status = service_event(*session.channel_facades[i], NativeEvent, "channelState");
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    return FVM_OK;
}
}
