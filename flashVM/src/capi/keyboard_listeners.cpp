/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain keyboard focus and registrations across synchronous delivery.
 * RU: Удерживать фокус клавиатуры и подписки во время синхронной доставки.
 */
#include "../avm2/input_events.hpp"
#include "../avm2/input_target.hpp"
#include "../avm2/stage.hpp"
#include "../standard/stage_update.hpp"
#include "../core/keyboard_state.hpp"
#include "../core/optional_method.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/movieclip_scene.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../core/listener_work.hpp"
#include <new>

namespace
{ /* Restore recursive-dispatch protection on every return and C++ unwind path. */

const fvm_detail::string SceneParentKey("parent"); /* Borrow the scene link without allocating after detachment. */


class DeliveryScope
{
    FVM_Context *context_;                           /* Borrowed until the dispatch scope is left. */
    DeliveryScope(const DeliveryScope &);            /* A live delivery cannot be copied. */
    DeliveryScope &operator=(const DeliveryScope &); /* Nor can its guard be assigned. */

  public:


    /* Protect delivery before any script getter or callback can run. */
    explicit DeliveryScope(FVM_Context *context) : context_(context)
    {
        context_->keyboard_dispatching = true;
    }


    /* Restore ordinary dispatch, including after handler exceptions. */
    ~DeliveryScope()
    {
        context_->keyboard_dispatching = false;
    }
};


/* EN: Check whether target still belongs to the active scene without script calls.
 * RU: Проверить принадлежность target текущей сцене без вызова скрипта. */
FVM_Result removed_focus(FVM_Context *context, FVM_Object *target, bool &removed)
{
    if (target->resource_kind == FVM_RESOURCE_AVM2_STAGE)
    {
        removed = !fvm_avm2::stage_document(*target);
        return FVM_OK;
    }
    return fvm_movieclip_scene_removed(context, target, &removed);
}
} // namespace


/* [GC:] Retain identity once, independently of the current Key global binding. */
extern "C" FVM_Result fvm_input_add_key_listener(FVM_Context *context, FVM_Object *listener)
{
    if (!fvm_keyboard_context_usable(context) || !listener || listener->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_listener_add_budgeted(context, context->keyboard_listeners, listener, FVM_KEYBOARD_MAX_LISTENERS);
}


/* Remove a current registration without allocating; an active delivery retains its own snapshot. */
extern "C" FVM_Result fvm_input_remove_key_listener(FVM_Context *context, FVM_Object *listener, int *removed)
{
    if (!fvm_keyboard_context_usable(context) || !listener || listener->owner != context || !removed)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_listener_remove_budgeted(context, context->keyboard_listeners, listener, removed);
}


namespace
{


/* [GC:] EN: Publish clip as focus, allowing detached clips when selected by Stage.
 * RU: Установить clip как цель фокуса, допуская выбор отсоединённого узла из Stage. */
FVM_Result set_focus(FVM_Context *context, FVM_Object *clip, bool from_stage)
{
    try
    {
        if (!fvm_keyboard_context_usable(context))
        {
            return FVM_INVALID_ARGUMENT;
        }
        bool offstage = false;
        if (clip)
        {
            if (clip->owner != context ||
                (clip->resource_kind != FVM_RESOURCE_AVM2_STAGE &&
                 (clip->resource_kind != FVM_RESOURCE_MOVIECLIP || fvm_movieclip_is_class_prototype(clip))))
            {
                return FVM_INVALID_ARGUMENT;
            }
            offstage = from_stage && clip->resource_kind != FVM_RESOURCE_AVM2_STAGE &&
                !fvm_avm2::attached_to_stage(clip);
            if (!offstage)
            {
                bool removed = false;
                const FVM_Result result = removed_focus(context, clip, removed);
                if (result != FVM_OK || removed)
                {
                    return result != FVM_OK ? result : FVM_INVALID_ARGUMENT;
                }
            }
        }
        /* [GC:] Replacement publishes the new root without any allocating work afterwards. */
        if (context->keyboard_focus != clip || context->keyboard_focus_offstage != offstage)
        {
            context->keyboard_focus = clip;
            context->keyboard_focus_offstage = offstage;
            ++context->keyboard_focus_revision;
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


/* [GC:] EN: Borrow the current selection in out, removing stale staged objects.
 * logical includes a Stage selection waiting offstage. Errors preserve out.
 * RU: Заимствовать выбор в out и освободить ушедшие со сцены объекты.
 * logical включает выбор Stage вне сцены. При ошибке сохранить out. */
FVM_Result get_focus(FVM_Context *context, FVM_Object **out, bool logical)
{
    try
    {
        if (!fvm_keyboard_context_usable(context) || !out)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_stage_focus_attached(context);
        if (context->keyboard_focus && !context->keyboard_focus_offstage)
        {
            bool removed = false;
            FVM_Result result = removed_focus(context, context->keyboard_focus, removed);
            if (result != FVM_OK)
            {
                return result;
            }
            if (removed)
            {
                context->keyboard_focus = 0; /* [GC:] Drop the detached graph's selection root. */
                ++context->keyboard_focus_revision;
            }
        }
        FVM_Object *focus = context->keyboard_focus;
        if (context->keyboard_focus_offstage)
        {
            focus = logical ? focus : 0;
        }
        else if (logical && focus && focus->resource_kind != FVM_RESOURCE_AVM2_STAGE &&
            !fvm_avm2::attached_to_stage(focus))
        {
            focus = 0;
        }
        *out = focus;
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
}


/* EN/RU: See keyboard_state.hpp. / См. keyboard_state.hpp. */
void fvm_stage_focus_attached(FVM_Context *context)
{
    if (context->keyboard_focus_offstage && fvm_avm2::attached_to_stage(context->keyboard_focus))
    {
        context->keyboard_focus_offstage = false;
    }
}


/* [GC:] EN/RU: See keyboard_state.hpp. / См. keyboard_state.hpp. */
void fvm_stage_focus_detached(FVM_Context *context, FVM_Object *subtree)
{
    if (!context->avm2_domains || context->keyboard_focus_offstage)
    {
        return;
    }
    FVM_Object *selected = context->keyboard_focus;
    for (unsigned int level = 0; selected && level <= FVM_MOVIECLIP_ADVANCE_MAX_DEPTH; ++level)
    {
        if (selected == subtree)
        {
            context->keyboard_focus = 0;
            ++context->keyboard_focus_revision;
            return;
        }
        FVM_Object *data = 0;
        if (fvm_movieclip_storage::state(selected, data) != FVM_OK)
        {
            return;
        }
        const fvm_movieclip_storage::Properties::const_iterator parent = data->properties.find(SceneParentKey);
        selected = parent != data->properties.end() && parent->second.type == FVM_VALUE_OBJECT ?
            parent->second.object : 0;
    }
}


/* [GC:] EN/RU: See keyboard_state.hpp. / См. keyboard_state.hpp. */
FVM_Result fvm_stage_focus_set(FVM_Context *context, FVM_Object *target)
{
    return set_focus(context, target, true);
}


/* [GC:] EN/RU: See keyboard_state.hpp. / См. keyboard_state.hpp. */
FVM_Result fvm_stage_focus_get(FVM_Context *context, FVM_Object **out)
{
    return get_focus(context, out, true);
}


/* [GC:] EN: Set clip as focus through the host input API. Null clears focus.
 * RU: Установить clip как цель фокуса через API хоста. Null сбрасывает фокус. */
extern "C" FVM_Result fvm_input_set_keyboard_focus(FVM_Context *context, FVM_Object *clip)
{
    return set_focus(context, clip, false);
}


/* [GC:] EN: Borrow the focus eligible for host key events in out.
 * RU: Заимствовать в out цель фокуса, доступную для клавиатурных событий хоста. */
extern "C" FVM_Result fvm_input_get_keyboard_focus(FVM_Context *context, FVM_Object **out)
{
    return get_focus(context, out, false);
}


/* Prepare all recipients before publication, then resolve each current handler exactly once. */
static FVM_Result
dispatch_keyboard(FVM_Context *context, const FVM_KeyboardState *state, int pressed, bool notify_focus)
{
    if (!fvm_keyboard_context_usable(context) || !fvm_keyboard_state_valid(state) || (pressed != 0 && pressed != 1) ||
        context->keyboard_dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->player9_system_paused)
    {
        return fvm_input_set_keyboard(context, state);
    }
    try
    {


        FVM_ExecutionWorkScope work(context);
        fvm_detail::vector<FVM_Value> recipients;


        /* [GC:] Link the snapshot before any handler can remove a later listener and collect. */
        FVM_ValueVectorRootScope roots(context, recipients);
        FVM_Object *focus = 0;
        FVM_Result status = notify_focus ? fvm_input_get_keyboard_focus(context, &focus) : FVM_OK;
        if (status != FVM_OK)
        {
            return status;
        }
        if (focus && focus->resource_kind == FVM_RESOURCE_AVM2_STAGE)
        {
            focus = 0; /* The Stage receives its keyboard event on the AS3 path. */
        }
        recipients.reserve(context->keyboard_listeners.size() + (focus ? 1 : 0));
        if (focus)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_Value value;
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_OBJECT;
            value.object = focus;
            recipients.push_back(value);
        }
        for (size_t i = 0; i < context->keyboard_listeners.size(); ++i)
        {
            FVM_Result charged = work.step();
            if (charged != FVM_OK)
            {
                return charged;
            }
            FVM_Value value;
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_OBJECT;
            value.object = context->keyboard_listeners[i];
            recipients.push_back(value);
        }
        status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        const FVM_KeyboardState previous = context->keyboard;
        context->keyboard = *state;


        DeliveryScope delivery(context);
        status = fvm_avm2::keyboard_stage_event(context, previous, pressed != 0, work);
        if (status != FVM_OK)
        {
            return status;
        }
        for (size_t i = 0; i < recipients.size() && !context->player9_system_paused; ++i)
        {
            FVM_Result result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }


            FVM_StageUpdateEventScope redraw(context, focus && i == 0);
            result = fvm_object_call_optional(context, recipients[i].object, pressed ? "onKeyDown" : "onKeyUp");
            if (result != FVM_OK)
            {
                return result;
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


/* Preserve the original focus-first public delivery for hosts without scene broadcasts. */
extern "C" FVM_Result fvm_input_dispatch_keyboard(FVM_Context *context, const FVM_KeyboardState *state, int pressed)
{
    return dispatch_keyboard(context, state, pressed, true);
}


/* Publish state and notify registered Key observers without a separate focused-clip call. */
extern "C" FVM_Result
fvm_input_dispatch_key_listeners(FVM_Context *context, const FVM_KeyboardState *state, int pressed)
{
    return dispatch_keyboard(context, state, pressed, false);
}
