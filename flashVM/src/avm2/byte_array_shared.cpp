/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native shared buffer lifetime, access, attachment and capacity control.
 * RU: Время жизни общей памяти, доступ, привязка и контроль ёмкости.
 */
#include "byte_array_shared.hpp"
#include "activation.hpp"
#include "domain_memory.hpp"
#include "standard_worker_state.hpp"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "byte_array_ids.h"
#include <algorithm>
#include <limits>

namespace fvm_avm2
{
namespace
{

/* EN: Native lock with no guest interactions. / RU: Нативный lock без гостевых вызовов. */
class ArenaLock
{
    FVM_PortSync *sync_; /* Borrowed lock / Заимствованный lock. */
    ArenaLock(const ArenaLock &);
    ArenaLock &operator=(const ArenaLock &);

  public:
    /* EN: Acquire existing lock if non-null. / RU: Захватить существующий ненулевой lock. */
    explicit ArenaLock(FVM_PortSync *sync) : sync_(sync)
    {
        if (sync_)
        {
            fvm_port_sync_lock(sync_);
        }
    }

    /* EN: Release lock on all exits. / RU: Освободить lock при любом выходе. */
    ~ArenaLock()
    {
        if (sync_)
        {
            fvm_port_sync_unlock(sync_);
        }
    }
};
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
SharedByteArena::SharedByteArena(size_t limit)
    : sync_(fvm_port_sync_create()), count_(0), references_(1), retained_(0), limit_(limit)
{
}


/* EN: Destroy only after the last reference, with no locks held.
 * RU: Удалить после последней ссылки, без удерживаемых lock. */
SharedByteArena::~SharedByteArena()
{
    if (sync_)
    {
        fvm_port_sync_destroy(sync_);
    }
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
void SharedByteArena::release()
{
    bool last;
    {
        ArenaLock lock(sync_);
        last = --references_ == 0;
    }
    if (last)
    {
        delete this;
    }
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
FVM_Result SharedByteArena::publish(Bytes &data, bool subscribed, size_t &id)
{
    ArenaLock lock(sync_);
    if (count_ == SharedByteLimit || data.capacity() > limit_ - retained_ ||
        references_ == std::numeric_limits<size_t>::max())
    {
        return FVM_OUT_OF_MEMORY;
    }
    id = count_++;
    retained_ += data.capacity();
    slots_[id].data.swap(data);
    slots_[id].subscribers = subscribed ? 1U : 0U;
    ++references_;
    return FVM_OK;
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
FVM_Result SharedByteArena::retain_slot(size_t id)
{
    ArenaLock lock(sync_);
    if (id >= count_)
    {
        return FVM_NOT_FOUND;
    }
    if (references_ == std::numeric_limits<size_t>::max())
    {
        return FVM_OUT_OF_MEMORY;
    }
    ++references_;
    return FVM_OK;
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
FVM_Result SharedByteArena::subscribe(size_t id)
{
    ArenaLock lock(sync_);
    SharedByteSlot &slot = slots_[id];
    if (slot.data.size() < MinDomainMemory)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (slot.subscribers == std::numeric_limits<size_t>::max())
    {
        return FVM_OUT_OF_MEMORY;
    }
    ++slot.subscribers;
    return FVM_OK;
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
void SharedByteArena::unsubscribe(size_t id)
{
    ArenaLock lock(sync_);
    --slots_[id].subscribers;
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
ByteArrayReadAccess::ByteArrayReadAccess(const ByteArray &bytes) : bytes_(bytes), arena_(bytes.arena_)
{
    if (arena_)
    {
        fvm_port_sync_lock(arena_->sync_);
    }
}


/* EN: Release guard before guest allocation or callbacks. / RU: Освободить lock до гостевых вызовов. */
ByteArrayReadAccess::~ByteArrayReadAccess()
{
    if (arena_)
    {
        fvm_port_sync_unlock(arena_->sync_);
    }
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
const Bytes &ByteArrayReadAccess::data() const
{
    return arena_ ? arena_->slots_[bytes_.shared_id_].data : bytes_.data;
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
size_t ByteArrayReadAccess::available() const
{
    const size_t end = std::min(bytes_.read_end, data().size());
    return bytes_.position < end ? end - bytes_.position : 0;
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
Bytes &ByteArrayWriteAccess::data()
{
    return arena_ ? arena_->slots_[writable_.shared_id_].data : writable_.data;
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
FVM_Result ByteArrayWriteAccess::resize(Script &script, size_t size)
{
    return resize(script.context, script.work, size);
}


/* EN/RU: See byte_array_shared.hpp. / См. byte_array_shared.hpp. */
FVM_Result ByteArrayWriteAccess::resize(FVM_Context *context, FVM_ExecutionWorkScope &work, size_t size)
{
    if (!arena_)
    {
        const FVM_Result status = check_domain_memory_length(context, writable_, size);
        return status == FVM_OK ? resize_amf_bytes(work, writable_.data, size, byte_array_limit(context)) : status;
    }
    SharedByteSlot &slot = arena_->slots_[writable_.shared_id_];
    if (size < MinDomainMemory && slot.subscribers)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t prior = slot.data.capacity();
    const size_t available = arena_->limit_ - arena_->retained_;
    const size_t limit = std::min(byte_array_limit(context), prior + available);
    const FVM_Result status = resize_amf_bytes(work, slot.data, size, limit);
    if (status == FVM_OK)
    {
        arena_->retained_ += slot.data.capacity() - prior;
    }
    return status;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
size_t ByteArray::available() const
{
    ByteArrayReadAccess access(*this);
    return access.available();
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
bool ByteArray::restrict_to_local()
{
    if (arena_)
    {
        return false;
    }
    local_only_ = true;
    return true;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArray::attach_shared(SharedByteArena &arena, size_t id)
{
    if (arena_ || local_only_ || !data.empty())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result status = arena.retain_slot(id);
    if (status == FVM_OK)
    {
        arena_ = &arena;
        shared_id_ = id;
    }
    return status;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
void ByteArray::release_shared()
{
    if (arena_)
    {
        SharedByteArena *arena = arena_;
        if (!domains_.empty())
        {
            arena->unsubscribe(shared_id_);
        }
        arena_ = 0;
        shared_id_ = 0;
        arena->release();
    }
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArray::set_shareable(Script &script, bool enabled)
{
    if (enabled == shared())
    {
        return FVM_OK;
    }
    if (backing_borrows_)
    {
        return raise_error(script.context, NativeIllegalOperationError, "ByteArray backing is borrowed by a codec", 0);
    }
    if (enabled)
    {
        if (local_only_ || read_end != static_cast<size_t>(-1))
        {
            return raise_error(script.context, NativeIllegalOperationError, "ByteArray is reserved for a local native consumer", 0);
        }
        StandardWorkers *session = 0;
        const FVM_Result status = standard_worker_session(script.context, session);
        if (status != FVM_OK)
        {
            return status;
        }
        SharedByteArena *arena = session->group->shared_bytes;
        const FVM_Result published = arena->publish(data, domain_subscribed(), shared_id_);
        if (published == FVM_OK)
        {
            arena_ = arena;
        }
        return published;
    }
    // EN: Snapshot under lock, then detach only this facade. No guest allocation.
    // RU: Снять копию под lock, затем отделить только этот объект. Без гостевых выделений.
    Bytes copy;
    {
        ByteArrayReadAccess access(*this);
        const Bytes &source = access.data();
        if (source.size() > byte_array_limit(script))
        {
            return FVM_OUT_OF_MEMORY;
        }
        const FVM_Result status = charge_byte_array(script, source.size());
        if (status != FVM_OK)
        {
            return status;
        }
        copy = source;
    }
    release_shared();
    data.swap(copy);
    return FVM_OK;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
bool byte_array_shareable_member(const FVM_Value &key)
{
    return core_name(key, "shareable");
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
bool byte_array_shareable_admitted(FVM_Context *context)
{
    return caller_api_at_least(context, FVM_AVM2_API_FP11_5);
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
ByteArray *local_byte_array(FVM_Context *context, const FVM_Value &value)
{
    ByteArray *bytes = byte_array(context, value);
    return bytes && bytes->restrict_to_local() ? bytes : 0;
}
}
