/* Copyright (c) 2026 bhgv
 * EN: Native detached queues for the standard FP11.4 MessageChannel.
 * RU: Нативные отделённые очереди стандартного MessageChannel FP11.4.
 */
#ifndef FVM_AVM2_STANDARD_MESSAGE_CHANNEL_HPP
#define FVM_AVM2_STANDARD_MESSAGE_CHANNEL_HPP
#include "standard_worker_state.hpp"

namespace fvm_avm2
{
/* EN: Stable native queue, all mutable fields protected by its group mutex.
 * RU: Стабильная нативная очередь, изменяемые поля защищены мьютексом группы. */
struct StandardChannelRecord
{
    StandardWorkerGroup &group; /* Borrowed registry / Реестр. */
    size_t index, sender, receiver; /* Immutable IDs after publication / ID после публикации. */
    StandardChannelPhase phase; /* Monotonic state / Монотонная фаза. */
    StandardWorkerPacket *queue[StandardChannelQueueLimit]; /* Owned FIFO / Собственная FIFO. */
    size_t head, count, notices; /* Ring counters and pending events / Счётчики кольца и событий. */
    StandardChannelRecord(StandardWorkerGroup &owner, size_t from, size_t to);
    ~StandardChannelRecord();
};

/* [GC:] EN: Encode/decode detached data in the calling heap, outside the group lock.
 * RU: Кодировать/декодировать отделённые данные в куче вызывающего вне lock. */
FVM_Result pack_worker_value(FVM_Context *context, StandardWorkers &session,
    const FVM_Value &value, StandardWorkerPacket &packet);
FVM_Result unpack_worker_value(FVM_Context *context, StandardWorkers &session,
    const StandardWorkerPacket &packet, FVM_Value &out);

/* EN: Validate an exact local facade. Stable records live until all workers join.
 * RU: Проверить точное локальное представление; записи живут до join всех потоков. */
StandardChannelRecord *standard_channel_record(StandardWorkers &session, FVM_Object *object);

/* [GC:] EN: Create or materialize an owner-local pinned identity.
 * RU: Создать либо материализовать удерживаемый локальный объект. */
FVM_Result standard_channel_facade(FVM_Context *context, StandardWorkers &session, size_t id, FVM_Value &out);
FVM_Result standard_channel_create(FVM_Context *context, StandardWorkers &session,
    StandardWorkerRecord &sender, const FVM_Value &receiver, FVM_Value &out);

/* EN: Refresh endpoint retirement and queue state with the group lock held.
 * RU: Обновить состояние концов и очереди под lock группы. */
void refresh_standard_channel(StandardChannelRecord &channel);
const char *standard_channel_phase_name(StandardChannelPhase phase);

/* [GC:] EN: Owner-local member access and queue dispatch; events outside the lock.
 * RU: Доступ к членам и очереди в контексте владельца; события вне lock. */
FVM_Result read_standard_channel(FVM_Context *context, StandardWorkers &session,
    const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out);
FVM_Result call_standard_channel(Script &script, StandardWorkers &session,
    const FVM_Value &receiver, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);
FVM_Result poll_standard_channels(FVM_Context *context, StandardWorkers &session, int &pending);
}
#endif
