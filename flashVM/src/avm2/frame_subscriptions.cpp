/* Copyright (c) 2026 bhgv
 * [GC:] EN: Maintain weak frame event registrations in each context.
 * RU: Поддерживать слабые подписки на кадровые события в каждом контексте.
 */
#include "frame_subscriptions.hpp"
#include "loader.hpp"
#include "../core/execution_work_scope.hpp"
#include "../gc/common/weak_object.hpp"
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Native registration owned by one private listener table.
 * RU: Нативная подписка принадлежит одной закрытой таблице слушателей. */
class FrameSubscription
{
    FrameSubscription **link_; /* Pointer to the owner head or previous next link. */
    FrameSubscription *next_;   /* Newest registrations are inserted at the head. */
    FVM_Object &table_;         /* Borrowed owner of this registration. */
    FVM_WeakObjectRef target_;  /* The subscription never pins the display object. */

    FrameSubscription(const FrameSubscription &);
    FrameSubscription &operator=(const FrameSubscription &);

  public:
    unsigned int mask; /* Active direct frame event kinds. */


    /* [GC:] EN: Observe target for table and add this registration to the owner list.
     * RU: Наблюдать target для table и добавить подписку в список владельца. */
    FrameSubscription(FVM_Object &target, FVM_Object &table)
        : link_(&target.owner->avm2_frame_subscriptions), next_(*link_), table_(table), target_(target), mask(0)
    {
        if (next_)
        {
            next_->link_ = &next_;
        }
        *link_ = this;
    }


    /* [GC:] EN: Unlink the registration as the table releases its resource.
     * RU: Отсоединить подписку при освобождении ресурса таблицы. */
    ~FrameSubscription()
    {
        *link_ = next_;
        if (next_)
        {
            next_->link_ = link_;
        }
    }


    /* [GC:] EN: Borrow the receiver if it still uses this table, and return the next record.
     * RU: Заимствовать получателя, если он ещё использует эту таблицу, и вернуть следующую запись. */
    FrameSubscription *read(FVM_Object *&target) const
    {
        target = target_.get();
        FVM_Object *current = 0;
        if (target && (event_table(*target, false, current) != FVM_OK || current != &table_))
        {
            target = 0;
        }
        return next_;
    }
};

namespace
{
enum FrameMask
{
    EnterSubscription = 1U,       /* ENTER_FRAME is registered. */
    ConstructedSubscription = 2U, /* FRAME_CONSTRUCTED is registered. */
    ExitSubscription = 4U         /* EXIT_FRAME is registered. */
};


/* EN: Encode one frame event id, or return zero for any other event.
 * RU: Кодировать кадровое событие id либо вернуть ноль для иных событий. */
unsigned int frame_mask(LoaderEvent id)
{
    switch (id)
    {
    case EnterFrame: return EnterSubscription;
    case FrameConstructed: return ConstructedSubscription;
    case ExitFrame: return ExitSubscription;
    default: return 0;
    }
}


/* [GC:] EN: Release the private listener table's native registration.
 * RU: Освободить нативную подписку закрытой таблицы слушателей. */
void release_subscription(void *data)
{
    delete static_cast<FrameSubscription *>(data);
}


/* EN: Borrow the table's subscription when it owns one.
 * RU: Заимствовать подписку таблицы, если та ею владеет. */
FrameSubscription *registration(FVM_Object &table)
{
    return table.release_resource == release_subscription ?
        static_cast<FrameSubscription *>(table.resource) : 0;
}
}


/* [GC:] EN/RU: See frame_subscriptions.hpp. / См. frame_subscriptions.hpp. */
FVM_Result register_frame_subscription(FVM_Object &target, FVM_Object &table, LoaderEvent id)
{
    const unsigned int mask = frame_mask(id);
    if (!mask || !loader_instance(target.owner, DisplayObjectType, object(&target)))
    {
        return FVM_OK;
    }
    FrameSubscription *entry = registration(table);
    if (!entry)
    {
        if (table.release_resource)
        {
            return FVM_INVALID_ARGUMENT;
        }
        entry = new (std::nothrow) FrameSubscription(target, table);
        if (!entry)
        {
            return FVM_OUT_OF_MEMORY;
        }
        table.resource = entry;
        table.release_resource = release_subscription;
    }
    entry->mask |= mask;
    return FVM_OK;
}


/* [GC:] EN/RU: See frame_subscriptions.hpp. / См. frame_subscriptions.hpp. */
void unregister_frame_subscription(FVM_Object &table, LoaderEvent id)
{
    FrameSubscription *entry = registration(table);
    if (entry)
    {
        entry->mask &= ~frame_mask(id);
        if (!entry->mask)
        {
            fvm_release_object_resource(table.owner, &table);
        }
    }
}


/* EN/RU: See frame_subscriptions.hpp. / См. frame_subscriptions.hpp. */
bool frame_subscribed(FVM_Object &target, LoaderEvent id)
{
    FVM_Object *table = 0;
    if (event_table(target, false, table) != FVM_OK || !table)
    {
        return false;
    }
    FrameSubscription *entry = registration(*table);
    if (!entry || !(entry->mask & frame_mask(id)))
    {
        return false;
    }
    FVM_Value name;
    fvm_value_string(&name, loader_event_name(id));
    if (has_listener(table, name, true))
    {
        return true;
    }
    unregister_frame_subscription(*table, id);
    return false;
}


/* [GC:] EN/RU: See frame_subscriptions.hpp. / См. frame_subscriptions.hpp. */
FVM_Result append_frame_subscribers(FVM_Context &context, LoaderEvent id,
                                    const fvm_detail::map<size_t, bool> &scheduled,
                                    fvm_detail::vector<FVM_Value> &out, FVM_ExecutionWorkScope &work)
{
    const unsigned int mask = frame_mask(id);
    fvm_detail::vector<FVM_Object *> remaining;
    FrameSubscription *entry = context.avm2_frame_subscriptions;
    while (entry)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const bool interested = (entry->mask & mask) != 0;
        FVM_Object *target = 0;
        entry = entry->read(target);
        if (interested && target && frame_subscribed(*target, id) &&
            scheduled.find(reinterpret_cast<size_t>(target)) == scheduled.end())
        {
            remaining.push_back(target);
        }
    }
    for (size_t i = remaining.size(); i > 0; --i)
    {
        out.push_back(object(remaining[i - 1]));
    }
    return FVM_OK;
}
}
