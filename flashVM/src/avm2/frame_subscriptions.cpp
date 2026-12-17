/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep weak display subscriptions in the registration order of each frame event.
 * RU: Хранить слабые подписки сцены в порядке регистрации каждого кадрового события.
 */
#include "frame_subscriptions.hpp"
#include "loader.hpp"
#include "../core/execution_work_scope.hpp"
#include "../gc/common/weak_object.hpp"
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
class FrameListeners; /* Private listener table resource holding one record per frame event. */

namespace
{


/* EN: Index the independently registered broadcasts, with a sentinel for other events.
 * RU: Индексировать независимые кадровые подписки, отдельно обозначая остальные события. */
enum Broadcast
{
    EnterBroadcast,       /* ENTER_FRAME registration. */
    ConstructedBroadcast, /* FRAME_CONSTRUCTED registration. */
    ExitBroadcast,        /* EXIT_FRAME registration. */
    RenderBroadcast,      /* RENDER registration, visited by the host presenter. */
    NotBroadcast          /* No registration, also the size of the record array. */
};


/* EN: Map an event id to its local subscription slot. Other events require no record.
 * RU: Сопоставить id со слотом подписки. Для остальных событий запись не нужна. */
Broadcast broadcast_slot(LoaderEvent id)
{
    switch (id)
    {
    case EnterFrame: return EnterBroadcast;
    case FrameConstructed: return ConstructedBroadcast;
    case ExitFrame: return ExitBroadcast;
    case StageRender: return RenderBroadcast;
    default: return NotBroadcast;
    }
}
}


/* [GC:] EN: One intrusive registration in the context list, embedded in its listener table resource.
 * RU: Одна встроенная запись в списке контекста, принадлежащая ресурсу таблицы слушателей. */
class FrameSubscription
{
    FrameSubscription **link_; /* Slot that points to this registration while linked. */
    FrameSubscription *next_;  /* Link to an older registration for any frame event. */
    FrameListeners *owner_;    /* Borrowed resource owning this record. */
    Broadcast event_;          /* Independent broadcast selected by this registration. */

    FrameSubscription(const FrameSubscription &);
    FrameSubscription &operator=(const FrameSubscription &);

  public:


    /* EN: Prepare an unlinked record. RU: Подготовить запись вне списка. */
    FrameSubscription() : link_(0), next_(0), owner_(0), event_(NotBroadcast)
    {
    }


    /* EN: Remove a registration before its owner releases storage.
     * RU: Удалить регистрацию до освобождения хранилища. */
    ~FrameSubscription()
    {
        unlink();
    }


    /* EN: Return whether the record is on the context list.
     * RU: Проверить, находится ли запись в списке контекста. */
    bool linked() const
    {
        return link_ != 0;
    }


    /* EN: Insert one new subscription at head. Preserve the order of an already active event.
     * RU: Вставить новую подписку в head, сохранив порядок уже активного события. */
    void link(FrameSubscription *&head, FrameListeners &owner, Broadcast event)
    {
        if (link_)
        {
            return;
        }
        owner_ = &owner;
        event_ = event;
        link_ = &head;
        next_ = head;
        if (next_)
        {
            next_->link_ = &next_;
        }
        head = this;
    }


    /* EN: Remove this registration and allow it to rejoin at the newest position.
     * RU: Снять подписку, чтобы при повторной регистрации она встала последней. */
    void unlink()
    {
        if (!link_)
        {
            return;
        }
        *link_ = next_;
        if (next_)
        {
            next_->link_ = link_;
        }
        link_ = 0;
        next_ = 0;
    }


    /* [GC:] EN: Borrow the matching target, if alive, and the next older entry in the context list.
     * RU: Заимствовать живую цель выбранного события и следующую более раннюю запись списка. */
    FrameSubscription *read(Broadcast event, FVM_Object *&target) const;
};


/* [GC:] EN: Own independent subscriptions and one shared weak target for a private listener table.
 * RU: Владеть отдельными подписками и общей слабой целью закрытой таблицы слушателей. */
class FrameListeners
{
    FVM_WeakObjectRef target_;           /* Borrowed target, cleared by its owner collector. */
    FVM_Object &table_;                 /* Listener table that owns this resource. */
    FrameSubscription records_[NotBroadcast]; /* One record per supported broadcast. */

    FrameListeners(const FrameListeners &);
    FrameListeners &operator=(const FrameListeners &);

  public:


    /* [GC:] EN: Observe target weakly while table owns this resource.
     * RU: Наблюдать target слабой ссылкой, пока ресурс принадлежит table. */
    FrameListeners(FVM_Object &target, FVM_Object &table) : target_(target), table_(table)
    {
    }


    /* EN: Borrow the registration for the validated event index.
     * RU: Заимствовать запись по проверенному индексу события. */
    FrameSubscription &record(Broadcast event)
    {
        return records_[event];
    }


    /* EN: Report whether the resource still owns at least one linked event.
     * RU: Проверить, осталась ли хотя бы одна зарегистрированная подписка. */
    bool active() const
    {
        for (size_t i = 0; i < NotBroadcast; ++i)
        {
            if (records_[i].linked())
            {
                return true;
            }
        }
        return false;
    }


    /* [GC:] EN: Return the live target only while its current listener table owns this record.
     * RU: Вернуть живую цель, пока её текущая таблица слушателей владеет записью. */
    FVM_Object *target() const
    {
        FVM_Object *target = target_.get();
        FVM_Object *current = 0;
        return target && event_table(*target, false, current) == FVM_OK && current == &table_ ? target : 0;
    }
};


/* [GC:] EN/RU: See FrameSubscription. / См. FrameSubscription. */
FrameSubscription *FrameSubscription::read(Broadcast event, FVM_Object *&target) const
{
    target = event_ == event ? owner_->target() : 0;
    return next_;
}

namespace
{


/* [GC:] EN: Retire every registration owned by the listener table's resource.
 * RU: Снять все подписки, которыми владеет ресурс таблицы слушателей. */
void release_subscriptions(void *data)
{
    delete static_cast<FrameListeners *>(data);
}


/* EN: Borrow frame registrations from a table that uses this resource, or return null.
 * RU: Заимствовать кадровые подписки таблицы с этим ресурсом либо вернуть ноль. */
FrameListeners *registration(FVM_Object &table)
{
    return table.release_resource == release_subscriptions ? static_cast<FrameListeners *>(table.resource) : 0;
}


/* [GC:] EN: Check for live listeners of id and retire their registration if weak targets expired.
 * RU: Проверить живых слушателей id и снять подписку после исчезновения слабых целей. */
bool frame_subscribed(FVM_Object &target, LoaderEvent id)
{
    FVM_Object *table = 0;
    if (event_table(target, false, table) != FVM_OK || !table)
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
}


/* [GC:] EN/RU: See frame_subscriptions.hpp. / См. frame_subscriptions.hpp. */
FVM_Result register_frame_subscription(FVM_Object &target, FVM_Object &table, LoaderEvent id)
{
    const Broadcast event = broadcast_slot(id);
    if (event == NotBroadcast || !loader_instance(target.owner, DisplayObjectType, object(&target)))
    {
        return FVM_OK;
    }
    FrameListeners *listeners = registration(table);
    if (!listeners)
    {
        if (table.release_resource)
        {
            return FVM_INVALID_ARGUMENT;
        }
        listeners = new (std::nothrow) FrameListeners(target, table);
        if (!listeners)
        {
            return FVM_OUT_OF_MEMORY;
        }
        table.resource = listeners;
        table.release_resource = release_subscriptions;
    }
    listeners->record(event).link(target.owner->avm2_frame_subscriptions, *listeners, event);
    return FVM_OK;
}


/* [GC:] EN/RU: See frame_subscriptions.hpp. / См. frame_subscriptions.hpp. */
void unregister_frame_subscription(FVM_Object &table, LoaderEvent id)
{
    const Broadcast event = broadcast_slot(id);
    FrameListeners *listeners = registration(table);
    if (listeners && event != NotBroadcast)
    {
        listeners->record(event).unlink();
        if (!listeners->active())
        {
            fvm_release_object_resource(table.owner, &table);
        }
    }
}


/* [GC:] EN/RU: See frame_subscriptions.hpp. / См. frame_subscriptions.hpp. */
FVM_Result collect_frame_subscribers(FVM_Context &context, LoaderEvent id,
                                     const fvm_detail::map<size_t, bool> *within,
                                     fvm_detail::vector<FVM_Value> &out, FVM_ExecutionWorkScope &work)
{
    const Broadcast event = broadcast_slot(id);
    FrameSubscription *entry = context.avm2_frame_subscriptions;
    while (entry)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *target = 0;
        entry = entry->read(event, target);
        if (target && (!within || within->find(reinterpret_cast<size_t>(target)) != within->end()) &&
            frame_subscribed(*target, id))
        {
            out.push_back(object(target));
        }
    }
    return FVM_OK;
}
}
