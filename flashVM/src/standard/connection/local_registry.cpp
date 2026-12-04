/* Copyright (c) 2026 bhgv
 * EN: Register local receiver names and move native messages between context owners.
 * RU: Регистрировать локальных получателей и передавать нативные сообщения между контекстами.
 */
#include "local_connection.hpp"
#include "../../avm1/scope_keywords.hpp"
#include "channel_sync.h"
#include <climits>

namespace fvm_local
{


/* EN: Initialize an empty FIFO. / RU: Инициализировать пустую очередь FIFO. */
Queue::Queue() : head(0), tail(0), count(0)
{
}


/* EN: Release unconsumed messages. / RU: Освободить недоставленные сообщения. */
Queue::~Queue()
{
    while (head)
    {
        delete pop();
    }
}


/* EN: Adopt a detached message at the tail. / RU: Принять отдельное сообщение в хвост. */
void Queue::push(Message *message)
{
    message->next = 0;
    if (tail)
    {
        tail->next = message;
    }
    else
    {
        head = message;
    }
    tail = message;
    ++count;
}


/* EN: Transfer the oldest message or return null. / RU: Передать старое сообщение или вернуть null. */
Message *Queue::pop()
{
    Message *message = head;
    if (message)
    {
        head = message->next;
        if (!head)
        {
            tail = 0;
        }
        --count;
    }
    return message;
}
}


/* EN: Initialize the runtime-scoped owner mailbox. / RU: Создать очередь владельца в пределах runtime. */
FVM_LocalConnectionState::FVM_LocalConnectionState(FVM_Runtime *owner)
    : next(0), runtime(owner), id(0), bindings(0), pending(0), binding_count(0), pending_count(0), ipc_cursor(0),
      last_route(0), last_ticket(0)
{
}

namespace
{
FVM_LocalConnectionState *registry = 0; /* Active native owner mailboxes, protected by the port registry lock. */
unsigned long last_id = 0;               /* Sequence never reuses IDs, even after owner destruction. */


/* EN: Scope only native registry operations. / RU: Ограничить область блокировки нативными операциями. */
class RegistryLock
{
    RegistryLock(const RegistryLock &);            /* Locks cannot be copied. */
    RegistryLock &operator=(const RegistryLock &); /* Locks cannot be assigned. */

  public:


    /* EN: Acquire registry lock. / RU: Захватить реестр. */
    RegistryLock()
    {
        fvm_port_registry_lock();
    }


    /* EN: Release registry lock. / RU: Освободить реестр. */
    ~RegistryLock()
    {
        fvm_port_registry_unlock();
    }
};


/* EN: Find a route in a stable binding list. / RU: Найти маршрут в неизменном списке привязок. */
fvm_local::Binding *find(FVM_LocalConnectionState *state, const fvm_local::Name &name)
{
    for (fvm_local::Binding *entry = state->bindings; entry; entry = entry->next)
    {
        if (entry->name.domain == name.domain && fvm_avm1_folded_name_equal(entry->name.channel, name.channel))
        {
            return entry;
        }
    }
    return 0;
}


/* EN: Find route and owner under the registry lock, restricted to the same runtime.
 * RU: Найти маршрут и владельца под блокировкой, в пределах одного runtime. */
FVM_LocalConnectionState *lookup(FVM_Runtime *runtime, const fvm_local::Name &name, fvm_local::Binding *&binding)
{
    for (FVM_LocalConnectionState *state = registry; state; state = state->next)
    {
        if (state->runtime == runtime && (binding = find(state, name)))
        {
            return state;
        }
    }
    return 0;
}


/* [GC:] EN: Release a detached binding and both pins on its owner.
 * RU: Освободить снятую привязку и оба удержания у владельца. */
void release(FVM_Context *context, fvm_local::Binding *binding)
{
    fvm_gc_unpin(context, binding->object);
    fvm_gc_unpin(context, binding->factories);
    delete binding;
}
}

namespace fvm_local
{


/* EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
FVM_LocalConnectionState *state(FVM_Context *context)
{
    if (!context->local_connections)
    {
        FVM_LocalConnectionState *created = new (std::nothrow) FVM_LocalConnectionState(context->runtime);
        if (!created)
        {
            return 0;
        }
        RegistryLock lock;
        if (last_id == ULONG_MAX)
        {
            delete created;
            return 0;
        }
        created->id = ++last_id;
        created->next = registry;
        registry = created;
        context->local_connections = created;
    }
    return context->local_connections;
}


/* [GC:] EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
FVM_Result bind(FVM_Context *context, FVM_Object *object, FVM_Object *factories, const Name &name,
    const fvm_connections::Origin &origin, FVM_Value *out)
{
    FVM_LocalConnectionState *owner = state(context);
    if (!owner)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (owner->binding_count >= max_connections || owner->last_route == ULONG_MAX)
    {
        return FVM_OK;
    }
    for (Binding *entry = owner->bindings; entry; entry = entry->next)
    {
        if (entry->object == object)
        {
            return FVM_OK;
        }
    }

    Binding *binding = new Binding;
    try
    {
        binding->name = name;
        binding->origin = origin;
    }
    catch (const std::bad_alloc &)
    {
        delete binding;
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = fvm_gc_pin(context, object);
    if (result != FVM_OK)
    {
        delete binding;
        return result;
    }
    result = fvm_gc_pin(context, factories);
    if (result != FVM_OK)
    {
        fvm_gc_unpin(context, object);
        delete binding;
        return result;
    }
    binding->object = object;
    binding->factories = factories;
    {
        RegistryLock lock;
        Binding *existing = 0;
        if (!lookup(owner->runtime, name, existing) &&
            (!context->local_connection_ipc || ipc_listen(binding->listener, name)))
        {
            binding->route_id = ++owner->last_route;
            binding->next = owner->bindings;
            owner->bindings = binding;
            ++owner->binding_count;
            fvm_value_boolean(out, 1);
            return FVM_OK;
        }
    }
    release(context, binding);
    return FVM_OK;
}


/* [GC:] EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
void unbind(FVM_Context *context, FVM_Object *object)
{
    FVM_LocalConnectionState *owner = context->local_connections;
    if (!owner)
    {
        return;
    }
    Binding *removed = 0;
    {
        RegistryLock lock;
        Binding **link = &owner->bindings;
        while (*link && (*link)->object != object)
        {
            link = &(*link)->next;
        }
        if (*link)
        {
            removed = *link;
            *link = removed->next;
            --owner->binding_count;
        }
    }
    if (removed)
    {
        release(context, removed);
    }
}


/* EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
bool available(FVM_LocalConnectionState *sender, const Name &name)
{
    RegistryLock lock;
    Binding *binding = 0;
    return lookup(sender->runtime, name, binding) != 0;
}


/* EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
Binding *route(FVM_LocalConnectionState *sender, Message *message, bool &handed_off)
{
    handed_off = false;
    if (!message->reachable)
    {
        return 0;
    }
    RegistryLock lock;
    Binding *binding = 0;
    FVM_LocalConnectionState *target = lookup(sender->runtime, message->destination, binding);
    if (target == sender)
    {
        return binding;
    }
    if (target && target->inbox.count < max_messages)
    {
        target->inbox.push(message);
        handed_off = true;
    }
    return 0;
}


/* EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
Binding *receiver(FVM_LocalConnectionState *owner, const Name &name)
{
    /* Only the current owner can mutate its bindings. */
    return find(owner, name);
}


/* EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
void complete(Message *message)
{
    {
        RegistryLock lock;
        for (FVM_LocalConnectionState *sender = registry; sender; sender = sender->next)
        {
            if (sender->id == message->sender_id)
            {
                sender->receipts.push(message);
                return;
            }
        }
    }
    delete message;
}


/* EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
unsigned int queued(const Queue &queue)
{
    RegistryLock lock;
    return queue.count;
}


/* EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
Message *take(Queue &queue)
{
    RegistryLock lock;
    return queue.pop();
}


/* [GC:] EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
FVM_Object *finish(FVM_Context *context, FVM_LocalConnectionState *owner, unsigned long ticket)
{
    Pending **link = &owner->pending;
    while (*link && (*link)->ticket != ticket)
    {
        link = &(*link)->next;
    }
    if (!*link)
    {
        return 0;
    }
    Pending *finished = *link;
    *link = finished->next;
    --owner->pending_count;
    FVM_Object *object = finished->object;
    fvm_gc_unpin(context, object);
    delete finished;
    return object;
}
}

namespace fvm_connections
{


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
void close_local_connections(FVM_Context *context)
{
    FVM_LocalConnectionState *owner = context->local_connections;
    if (!owner)
    {
        return;
    }
    {
        RegistryLock lock;
        FVM_LocalConnectionState **link = &registry;
        while (*link != owner)
        {
            link = &(*link)->next;
        }
        *link = owner->next;
    }
    context->local_connections = 0;
    while (owner->bindings)
    {
        fvm_local::Binding *binding = owner->bindings;
        owner->bindings = binding->next;
        release(context, binding);
    }
    while (fvm_local::Message *message = owner->inbox.pop())
    {
        message->delivered = false;
        fvm_local::complete(message);
    }
    while (owner->pending)
    {
        fvm_local::finish(context, owner, owner->pending->ticket);
    }
    delete owner;
}
}
