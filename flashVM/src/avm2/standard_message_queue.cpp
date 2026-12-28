/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bounded FIFO, cancellable waits and detached payload dispatch.
 * RU: Ограниченная FIFO, отменяемые ожидания и передача отделённых пакетов.
 */
#include "standard_message_channel.hpp"
#include "activation.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "flashvm/standard.h"
#include "monotonic_port.h"
#include <memory>
#include <algorithm>

namespace fvm_avm2
{
/* EN: Represent native wait outcomes separately from guest errors.
 * RU: Отделить результат нативного ожидания от ошибок гостя. */
enum ChannelOutcome { QueueReady, QueueClosed, QueueCancelled, QueueTimeout, QueueFailed };

/* EN: Native wait deadline; primordial waits are finite, child waits cancellable.
 * RU: Нативный тайм-аут; ожидания первичного конечны, дочернего отменяемы. */
class ChannelWait
{
    StandardWorkers &session_;
    double start_;
    bool clock_;
  public:
    explicit ChannelWait(StandardWorkers &session) : session_(session), start_(0),
        clock_(session.current || fvm_port_monotonic_ms(&start_)) {}
    /* EN: Check cancellation under the group lock before any operation.
     * RU: Проверить отмену под lock группы перед операцией. */
    bool cancelled() const
    {
        return session_.group->records[session_.current]->stop_requested;
    }
    /* EN: Release group lock during a short condition wait; reacquire on return.
     * RU: Освободить lock на коротком ожидании condition, затем захватить. */
    ChannelOutcome wait()
    {
        if (cancelled())
        {
            return QueueCancelled;
        }
        double now = start_;
        if (!clock_ || (!session_.current && !fvm_port_monotonic_ms(&now)))
        {
            return QueueFailed;
        }
        if (!session_.current && now - start_ >= 15000.0)
        {
            return QueueTimeout;
        }
        return fvm_port_sync_wait_ms(session_.group->sync, 10UL) ? QueueReady : QueueFailed;
    }
};

/* [GC:] EN: Translate wait result only after releasing the native mutex.
 * RU: Преобразовать результат ожидания только после освобождения мьютекса. */
static FVM_Result wait_result(FVM_Context *context, ChannelOutcome status)
{
    if (status == QueueReady)
    {
        return FVM_OK;
    }
    if (status == QueueClosed || status == QueueTimeout)
    {
        return raise_error(context, NativeIllegalOperationError,
            status == QueueClosed ? "MessageChannel closed" : "MessageChannel wait timed out", 0);
    }
    return FVM_ERROR;
}

/* EN: Put a complete packet in FIFO, or wait cooperatively with explicit limit.
 * RU: Поставить полный пакет в FIFO либо отменяемо ждать при явном лимите. */
static FVM_Result enqueue(StandardWorkers &session, StandardChannelRecord &channel,
    std::auto_ptr<StandardWorkerPacket> &packet, size_t limit, bool block, ChannelOutcome &outcome)
{
    StandardWorkerLock lock(*session.group);
    ChannelWait wait(session);
    outcome = QueueReady;
    while (true)
    {
        refresh_standard_channel(channel);
        if (wait.cancelled())
        {
            outcome = QueueCancelled;
        }
        else if (channel.phase != StandardChannelOpen)
        {
            outcome = QueueClosed;
        }
        else if (channel.count < limit)
        {
            break;
        }
        else if (!block)
        {
            return FVM_OUT_OF_MEMORY;
        }
        else
        {
            outcome = wait.wait();
        }
        if (outcome != QueueReady)
        {
            return FVM_OK;
        }
    }
    if (packet->bytes() > channel.group.limit - channel.group.retained)
    {
        return FVM_OUT_OF_MEMORY;
    }
    channel.group.retained += packet->bytes();
    const size_t tail = (channel.head + channel.count) % StandardChannelQueueLimit;
    channel.queue[tail] = packet.release();
    ++channel.count;
    if (channel.notices < StandardChannelQueueLimit)
    {
        ++channel.notices;
    }
    fvm_port_sync_signal_all(channel.group.sync);
    return FVM_OK;
}

/* EN: Remove exactly one native packet, releasing storage before guest decode.
 * RU: Извлечь ровно один нативный пакет, освободив бюджет до декодирования. */
static ChannelOutcome dequeue(StandardWorkers &session, StandardChannelRecord &channel,
    bool block, std::auto_ptr<StandardWorkerPacket> &packet)
{
    StandardWorkerLock lock(*session.group);
    ChannelWait wait(session);
    while (true)
    {
        refresh_standard_channel(channel);
        if (wait.cancelled())
        {
            return QueueCancelled;
        }
        if (channel.count)
        {
            packet.reset(channel.queue[channel.head]);
            channel.queue[channel.head] = 0;
            channel.head = (channel.head + 1U) % StandardChannelQueueLimit;
            --channel.count;
            channel.group.retained -= packet->bytes();
            refresh_standard_channel(channel);
            fvm_port_sync_signal_all(channel.group.sync);
            return QueueReady;
        }
        if (channel.phase == StandardChannelClosed)
        {
            return QueueClosed;
        }
        if (!block)
        {
            return QueueReady;
        }
        const ChannelOutcome status = wait.wait();
        if (status != QueueReady)
        {
            return status;
        }
    }
}

/* [GC:] EN: Dispatch send, with safe argument conversion and budget accounting.
 * RU: Выполнить send с безопасным преобразованием аргументов и учётом бюджета. */
static FVM_Result send(Script &script, StandardWorkers &session, StandardChannelRecord &channel,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script.context;
    double requested = -1;
    if (count == 2)
    {
        const FVM_Result status = fvm_value_to_number(context, &args[1], &requested);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    if (requested != -1 && (!(requested >= 1 && requested <= 2147483647.0) ||
        requested != static_cast<long>(requested)))
    {
        return raise_error(context, NativeArgumentError, "Invalid MessageChannel queue limit", 2004);
    }
    const bool block = requested != -1;
    const size_t limit = block ? std::min(static_cast<size_t>(requested), StandardChannelQueueLimit) : StandardChannelQueueLimit;
    FVM_Result status = charge_byte_array(script, args[0].type == FVM_VALUE_STRING ? fvm_value_string_size(&args[0]) : 0);
    if (status != FVM_OK)
    {
        return status;
    }
    std::auto_ptr<StandardWorkerPacket> packet(new StandardWorkerPacket());
    status = pack_worker_value(context, session, args[0], *packet);
    if (status != FVM_OK)
    {
        return status;
    }
    ChannelOutcome outcome;
    status = enqueue(session, channel, packet, limit, block, outcome);
    fvm_value_undefined(&out);
    return status == FVM_OK ? wait_result(context, outcome) : status;
}

/* EN: Standard Boolean conversion, without invoking guest callbacks.
 * RU: Стандартное преобразование Boolean без вызовов гостя. */
static bool as_boolean(const FVM_Value &value)
{
    switch (value.type)
    {
    case FVM_VALUE_BOOLEAN: return value.boolean != 0;
    case FVM_VALUE_NUMBER: return value.number != 0 && value.number == value.number;
    case FVM_VALUE_STRING: return fvm_value_string_size(&value) != 0;
    case FVM_VALUE_OBJECT: return true;
    default: return false;
    }
}

/* [GC:] EN/RU: See standard_message_channel.hpp. / См. standard_message_channel.hpp. */
FVM_Result call_standard_channel(Script &script, StandardWorkers &session, const FVM_Value &receiver,
    const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script.context;
    StandardChannelRecord *channel = standard_channel_record(session, receiver.object);
    if (!channel)
    {
        return raise_error(context, NativeReferenceError, "Stale MessageChannel", 1069);
    }
    const bool sending = core_name(key, "send"), receiving = core_name(key, "receive");
    if ((sending && session.current != channel->sender) || (receiving && session.current != channel->receiver) ||
        (!sending && !receiving && session.current != channel->sender && session.current != channel->receiver))
    {
        return raise_error(context, NativeIllegalOperationError, "MessageChannel endpoint access denied", 0);
    }
    if (sending)
    {
        return send(script, session, *channel, count, args, out);
    }
    if (receiving)
    {
        const FVM_Result charged = charge_byte_array(script, StandardWorkerStringLimit);
        if (charged != FVM_OK)
        {
            return charged;
        }
        std::auto_ptr<StandardWorkerPacket> packet;
        const ChannelOutcome outcome = dequeue(session, *channel, count && as_boolean(args[0]), packet);
        if (outcome != QueueReady)
        {
            return wait_result(context, outcome);
        }
        if (packet.get())
        {
            return unpack_worker_value(context, session, *packet, out);
        }
        fvm_value_undefined(&out);
        out.type = FVM_VALUE_NULL;
        return FVM_OK;
    }
    StandardWorkerLock lock(*session.group);
    refresh_standard_channel(*channel);
    if (channel->phase == StandardChannelOpen)
    {
        channel->phase = channel->count ? StandardChannelClosing : StandardChannelClosed;
        fvm_port_sync_signal_all(session.group->sync);
    }
    fvm_value_undefined(&out);
    return FVM_OK;
}
}
