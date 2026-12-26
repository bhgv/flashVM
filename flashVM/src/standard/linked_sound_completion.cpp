/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver latest linked Sound completion on the context owner.
 * RU: Доставлять завершение последнего запуска Sound в потоке владельца.
 */
#include "linked_sound_completion.hpp"
#include "microphone.hpp"
#include "linked_sound_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/optional_method.hpp"
#include "flashvm/gc.h"
#include <new>


/* [GC:] Store one pinned receiver for the latest accepted start of each Sound.
 * RU: Хранить один удерживаемый Sound для его последнего принятого запуска. */
struct FVM_ScriptSoundPending
{
    FVM_Object *object;            /* [GC:] Pinned until completion or cancellation. */
    unsigned long instance;        /* Stable Sound identity for mixer controls. */
    unsigned long ticket;          /* Unique playback identity recognized by the provider. */
    FVM_Object *producer_owner;    /* [GC:] Explicitly pinned channel, or null. */
    FVM_LinkedSoundProducer producer; /* Owner-only native producer, or null. */
    bool initial;                  /* Awaiting first block, before native START. */
    bool dynamic;                  /* Created by the dynamic Sound owner. */
    bool cancelled;                /* Global STOP fenced this producer. */
    bool visited;                  /* This poll has already sampled the entry. */
    FVM_ScriptSoundPending *next;  /* Owned context list link, no native worker access. */
};

namespace
{


/* EN: Set and release an owner flag through host/script callbacks.
 * RU: Устанавливать и снимать флаг владельца на время обработчиков. */
class Busy
{
    bool &active_; /* Owner-local flag borrowed until callback return. */

  public:


    /* EN: Enter one dispatch phase. / RU: Войти в одну фазу доставки. */
    explicit Busy(bool &active) : active_(active)
    {
        active_ = true;
    }


    /* EN: Leave on all exits. / RU: Выйти при любом результате. */
    ~Busy()
    {
        active_ = false;
    }
};


/* [GC:] EN: Withdraw one ticket before a user callback can restart its receiver.
 * RU: Удалить билет до перезапуска из пользовательского обработчика. */
void remove(FVM_Context *context, FVM_ScriptSoundPending **position)
{
    FVM_ScriptSoundPending *entry = *position;
    *position = entry->next;
    if (entry->producer_owner)
    {
        fvm_gc_unpin(context, entry->producer_owner);
    }
    fvm_gc_unpin(context, entry->object);
    delete entry;
}
}


/* [GC:] EN/RU: See linked_sound_completion.hpp. / См. linked_sound_completion.hpp. */
FVM_Result fvm_linked_sound_deliver(FVM_Context *context, FVM_Object *root, FVM_ScriptSoundRequest &request)
{
    if (!context->script_sound_callback || context->movieclip_sound_busy)
    {
        return FVM_OK;
    }
    Busy active(context->movieclip_sound_busy);
    return context->script_sound_callback(context, root, &request, context->script_sound_userdata);
}


/* [GC:] EN/RU: See linked_sound_completion.hpp. / См. linked_sound_completion.hpp. */
FVM_Result fvm_linked_sound_start(FVM_Context *context, FVM_Object *self, FVM_Object *root,
    FVM_ScriptSoundRequest &request)
{
    if (!context->script_sound_callback || context->movieclip_sound_busy)
    {
        return FVM_OK;
    }
    const FVM_Result scoped = fvm_linked_sound::copy_scope(context, fvm_linked_sound::sound_state(self), request);
    if (scoped != FVM_OK)
    {
        return scoped;
    }
    fvm_linked_sound::copy_routing(fvm_linked_sound::sound_state(self), request);
    if (context->script_sound_sequence == FVM_SCRIPT_SOUND_MAX_TICKET)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_ScriptSoundPending *pending = context->script_sound_pending;
    while (pending && pending->instance != request.instance)
    {
        pending = pending->next;
    }
    const bool fresh = !pending;
    if (fresh)
    {
        pending = new (std::nothrow) FVM_ScriptSoundPending;
        if (!pending)
        {
            return FVM_OUT_OF_MEMORY;
        }
        const FVM_Result result = fvm_gc_pin(context, self);
        if (result != FVM_OK)
        {
            delete pending;
            return result;
        }
        pending->object = self;
        pending->instance = request.instance;
        pending->ticket = 0;
        pending->producer_owner = 0;
        pending->producer = 0;
        pending->initial = false;
        pending->visited = false;
        pending->dynamic = false;
        pending->cancelled = false;
        pending->next = context->script_sound_pending;
        context->script_sound_pending = pending;
    }
    request.ticket = ++context->script_sound_sequence;
    FVM_Result result;
    try
    {
        result = fvm_linked_sound_deliver(context, root, request);
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        result = FVM_ERROR;
    }
    if (result == FVM_OK && request.outcome == FVM_SCRIPT_SOUND_PENDING)
    {
        pending->ticket = request.ticket;
    }
    else if (fresh)
    {
        remove(context, &context->script_sound_pending);
    }
    return result;
}


/* [GC:] EN/RU: See linked_sound_completion.hpp. / См. linked_sound_completion.hpp. */
FVM_Result fvm_linked_sound_queue_producer(FVM_Context *context, FVM_Object *voice,
    unsigned long instance, FVM_Object *channel, FVM_LinkedSoundProducer producer)
{
    if (!context->script_sound_progressive || !instance || !producer ||
        context->script_sound_sequence == FVM_SCRIPT_SOUND_MAX_TICKET)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ScriptSoundPending *entry = new (std::nothrow) FVM_ScriptSoundPending;
    if (!entry)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = fvm_gc_pin(context, voice);
    if (result != FVM_OK)
    {
        delete entry;
        return result;
    }
    result = fvm_gc_pin(context, channel);
    if (result != FVM_OK)
    {
        fvm_gc_unpin(context, voice);
        delete entry;
        return result;
    }
    entry->object = voice;
    entry->instance = instance;
    entry->ticket = ++context->script_sound_sequence;
    entry->producer_owner = channel;
    entry->producer = producer;
    entry->initial = true;
    entry->visited = false;
    entry->dynamic = true;
    entry->cancelled = false;
    entry->next = context->script_sound_pending;
    context->script_sound_pending = entry;
    return FVM_OK;
}


/* EN/RU: See linked_sound_completion.hpp. / См. linked_sound_completion.hpp. */
void fvm_linked_sound_cancel_producers(FVM_Context *context)
{
    for (FVM_ScriptSoundPending *entry = context->script_sound_pending; entry; entry = entry->next)
    {
        if (entry->dynamic)
        {
            entry->cancelled = true;
        }
    }
}


/* EN/RU: See linked_sound_completion.hpp. / См. linked_sound_completion.hpp. */
bool fvm_linked_sound_producer_active(FVM_Context *context, unsigned long instance)
{
    for (FVM_ScriptSoundPending *entry = context->script_sound_pending; entry; entry = entry->next)
    {
        if (entry->instance == instance)
        {
            return entry->producer && !entry->cancelled;
        }
    }
    return false;
}


/* [GC:] EN/RU: See linked_sound_completion.hpp. / См. linked_sound_completion.hpp. */
void fvm_linked_sound_clear(FVM_Context *context)
{
    fvm_microphone::reset_monitor(context);
    while (context->script_sound_pending)
    {
        remove(context, &context->script_sound_pending);
    }
}


/* [GC:] EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_script_sound_poll(FVM_Context *context)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!context->script_sound_pending || context->script_sound_dispatching ||
        context->movieclip_sound_busy || context->avm1_target_active || context->script_depth)
    {
        return FVM_OK;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        Busy dispatch(context->script_sound_dispatching);
        const unsigned long frontier = context->script_sound_sequence;
        for (FVM_ScriptSoundPending *entry = context->script_sound_pending; entry; entry = entry->next)
        {
            entry->visited = false;
        }
        FVM_ScriptSoundPending **position = &context->script_sound_pending;
        while (*position)
        {
            FVM_ScriptSoundPending *entry = *position;
            if (entry->cancelled)
            {
                remove(context, position);
                continue;
            }
            if (entry->ticket > frontier || entry->visited)
            {
                position = &entry->next;
                continue;
            }
            entry->visited = true;
            FVM_ScriptSoundRequest request = {};
            request.operation = FVM_SCRIPT_SOUND_POLL;
            request.instance = entry->instance;
            request.ticket = entry->ticket;
            FVM_Result result = FVM_OK;
            if (entry->initial)
            {
                request.outcome = FVM_SCRIPT_SOUND_PENDING;
            }
            else
            {
                result = fvm_linked_sound_deliver(context, 0, request);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            if (request.outcome == FVM_SCRIPT_SOUND_PENDING && entry->producer)
            {
                /* [GC:] EN: The callback can stop/restart other voices or replace
                 * the provider. Retain the graph and rediscover the entry by identity.
                 * RU: Callback может остановить другие голоса или заменить хост.
                 * Удерживать граф и повторно найти запись по идентичности. */
                FVM_ObjectRootScope retained(context, entry->object);
                FVM_ObjectRootScope producer_root(context, entry->producer_owner);
                FVM_LinkedSoundProduction state = FVM_SOUND_PRODUCER_CANCEL;
                result = entry->producer(context, entry->producer_owner, entry->initial, state);
                position = &context->script_sound_pending;
                while (*position && (*position)->instance != request.instance)
                {
                    position = &(*position)->next;
                }
                if (!*position)
                {
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    position = &context->script_sound_pending;
                    continue;
                }
                entry = *position;
                entry->initial = false;
                if (result != FVM_OK || entry->cancelled || state == FVM_SOUND_PRODUCER_CANCEL ||
                    state == FVM_SOUND_PRODUCER_EMPTY)
                {
                    FVM_Object *receiver = entry->object;
                    const bool cancelled = entry->cancelled;
                    remove(context, position);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    if (state == FVM_SOUND_PRODUCER_EMPTY && !cancelled)
                    {
                        result = fvm_object_call_optional(context, receiver, "onSoundComplete");
                        if (result != FVM_OK)
                        {
                            return result;
                        }
                    }
                }
                else if (state == FVM_SOUND_PRODUCER_DRAIN)
                {
                    fvm_gc_unpin(context, entry->producer_owner);
                    entry->producer_owner = 0;
                    entry->producer = 0;
                }
                position = &context->script_sound_pending;
                continue;
            }
            if (request.outcome == FVM_SCRIPT_SOUND_PENDING)
            {
                position = &entry->next;
                continue;
            }
            FVM_Object *receiver = entry->object; /* [GC:] The native guard retains the borrowed receiver. */
            remove(context, position);
            if (request.outcome == FVM_SCRIPT_SOUND_COMPLETE)
            {
                result = fvm_object_call_optional(context, receiver, "onSoundComplete");
                if (result != FVM_OK)
                {
                    return result;
                }
                position = &context->script_sound_pending; /* Callback may reset or replace any entry. */
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
