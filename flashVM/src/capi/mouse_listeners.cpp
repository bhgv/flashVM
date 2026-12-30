/* FlashVM: strongly rooted Mouse registrations and mutation-safe synchronous notification. */
#include "../avm2/input_events.hpp"
#include "../standard/stage_update.hpp"
#include "../core/mouse_state.hpp"
#include "../core/touch_validation.hpp"
#include "../core/gesture_event_validation.hpp"
#include "../core/optional_method.hpp"
#include "../core/mouse_limits.h"
#include "../core/value_vector_root_scope.hpp"
#include "../core/listener_work.hpp"
#include <new>

namespace
{ /* Restore recursive-dispatch protection on every return and C++ unwind path. */


class DeliveryScope
{
    FVM_Context *context_;                           /* Borrowed until the dispatch scope is left. */
    DeliveryScope(const DeliveryScope &);            /* A live delivery cannot be copied. */
    DeliveryScope &operator=(const DeliveryScope &); /* Nor can its guard be assigned. */

  public:


    /* Protect delivery before any script getter or callback can run. */
    explicit DeliveryScope(FVM_Context *context) : context_(context)
    {
        context_->mouse_dispatching = true;
    }


    /* Restore ordinary dispatch, including after handler exceptions. */
    ~DeliveryScope()
    {
        context_->mouse_dispatching = false;
    }
};
} // namespace


/* [GC:] Retain identity once, independently of the current Mouse global binding. */
extern "C" FVM_Result fvm_input_add_mouse_listener(FVM_Context *context, FVM_Object *listener)
{
    if (!fvm_mouse_context_usable(context) || !listener || listener->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_listener_add_budgeted(context, context->mouse_listeners, listener, FVM_MOUSE_MAX_LISTENERS);
}


/* Remove a current registration without allocating; an active delivery retains its own snapshot. */
extern "C" FVM_Result fvm_input_remove_mouse_listener(FVM_Context *context, FVM_Object *listener, int *removed)
{
    if (!fvm_mouse_context_usable(context) || !listener || listener->owner != context || !removed)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_listener_remove_budgeted(context, context->mouse_listeners, listener, removed);
}

namespace
{


/* [GC:] Prepare a strong receiver snapshot before publishing coordinates; arguments are native Numbers. */
FVM_Result dispatch(FVM_Context *context,
                    const char *handler,
                    FVM_MouseEventType type,
                    double x,
                    double y,
                    unsigned int argc,
                    const FVM_Value *args,
                    bool redraw_eligible)
{
    if (context->player9_system_paused)
    {
        return fvm_input_set_pointer(context, x, y);
    }
    try
    {


        FVM_ExecutionWorkScope work(context);
        fvm_detail::vector<FVM_Value> recipients;


        /* [GC:] Pending receivers survive unsubscription and collection inside earlier handlers. */
        FVM_ValueVectorRootScope roots(context, recipients);
        recipients.reserve(context->mouse_listeners.size());
        for (size_t i = 0; i < context->mouse_listeners.size(); ++i)
        {
            FVM_Result charged = work.step();
            if (charged != FVM_OK)
            {
                return charged;
            }
            FVM_Value value;
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_OBJECT;
            value.object = context->mouse_listeners[i];
            recipients.push_back(value);
        }
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }


        DeliveryScope delivery(context);
        result = fvm_input_set_pointer(context, x, y);
        if (result == FVM_OK)
        {
            result = fvm_exec_drag_update(context);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        result = fvm_avm2::mouse_stage_event(context, type, x, y, argc != 0, argc ? args[0].number : 0, work);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < recipients.size() && !context->player9_system_paused; ++i)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }


            FVM_StageUpdateEventScope redraw(context, redraw_eligible);
            result = fvm_object_call_optional_args(context, recipients[i].object, handler, argc, args);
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

} // namespace


/* Validate a primary-pointer transition before shared rooted dispatch can change state. */
extern "C" FVM_Result fvm_input_dispatch_mouse(FVM_Context *context, FVM_MouseEventType type, double x, double y)
{
    if (!fvm_mouse_context_usable(context) || !fvm_mouse_event_valid(type, x, y) || context->mouse_dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *handler = type == FVM_MOUSE_EVENT_MOVE   ? "onMouseMove"
                          : type == FVM_MOUSE_EVENT_DOWN ? "onMouseDown"
                                                         : "onMouseUp";
    return dispatch(context, handler, type, x, y, 0, 0, true);
}


/* Preserve a signed finite line delta as a Number; hit testing and platform normalization belong to host. */
extern "C" FVM_Result fvm_input_dispatch_mouse_wheel(FVM_Context *context, double delta, double x, double y)
{
    if (!fvm_mouse_context_usable(context) || !fvm_mouse_wheel_valid(delta, x, y) || context->mouse_dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value value;
    fvm_value_number(&value, delta);
    return dispatch(context, "onMouseWheel", FVM_MOUSE_EVENT_MOVE, x, y, FVM_MOUSE_WHEEL_DELTA_ARGS, &value, false);
}


/* [GC:] EN/RU: See touch.h. / См. touch.h. */
extern "C" FVM_Result fvm_input_dispatch_touch(FVM_Context *context, FVM_TouchPhase phase,
                                                const FVM_TouchSample *sample)
{
    if (!fvm_mouse_context_usable(context) || context->mouse_dispatching ||
        !fvm_touch_sample_valid(phase, sample))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_TouchSample snapshot = *sample;
    try
    {
        DeliveryScope guard(context);
        FVM_ExecutionWorkScope work(context);
        return fvm_avm2::touch_stage_event(context, phase, snapshot, work);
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


/* [GC:] EN/RU: See gesture_event.h. / См. gesture_event.h. */
extern "C" FVM_Result fvm_input_dispatch_gesture_event(FVM_Context *context,
                                                        const FVM_GestureEventSample *sample)
{
    if (!fvm_mouse_context_usable(context) || context->mouse_dispatching ||
        !fvm_gesture_event_valid(sample))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_GestureEventSample snapshot = *sample;
    try
    {
        DeliveryScope guard(context);
        FVM_ExecutionWorkScope work(context);
        return fvm_avm2::gesture_stage_event(context, snapshot, work);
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


/* EN/RU: See gesture_event.h. / См. gesture_event.h. */
extern "C" FVM_Result fvm_input_set_gesture_event_mask(FVM_Context *context, unsigned long mask)
{
    if (!fvm_mouse_context_usable(context) || (mask & ~FVM_GESTURE_EVENT_MASK_ALL))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->gesture_event_mask = mask;
    return FVM_OK;
}


/* EN/RU: See gesture_event.h. / См. gesture_event.h. */
extern "C" FVM_Result fvm_input_get_gesture_event_mask(FVM_Context *context, unsigned long *mask)
{
    if (!fvm_mouse_context_usable(context) || !mask)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *mask = context->gesture_event_mask;
    return FVM_OK;
}


/* EN/RU: See touch.h. / См. touch.h. */
extern "C" FVM_Result fvm_input_set_max_touch_points(FVM_Context *context, unsigned long count)
{
    if (!fvm_mouse_context_usable(context) || count > 2147483647UL)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->max_touch_points = count;
    return FVM_OK;
}


/* EN/RU: See touch.h. / См. touch.h. */
extern "C" FVM_Result fvm_input_get_max_touch_points(FVM_Context *context, unsigned long *count)
{
    if (!fvm_mouse_context_usable(context) || !count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *count = context->max_touch_points;
    return FVM_OK;
}


/* EN/RU: See touch.h. / См. touch.h. */
extern "C" FVM_Result fvm_input_set_multitouch_mode(FVM_Context *context, FVM_MultitouchMode mode)
{
    if (!fvm_mouse_context_usable(context) || (mode != FVM_MULTITOUCH_MODE_NONE &&
        mode != FVM_MULTITOUCH_MODE_GESTURE && mode != FVM_MULTITOUCH_MODE_TOUCH_POINT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->multitouch_mode = mode;
    return FVM_OK;
}


/* EN/RU: See touch.h. / См. touch.h. */
extern "C" FVM_Result fvm_input_get_multitouch_mode(FVM_Context *context, FVM_MultitouchMode *mode)
{
    if (!fvm_mouse_context_usable(context) || !mode)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *mode = context->multitouch_mode;
    return FVM_OK;
}


/* [GC:] EN/RU: See mouse.h. / См. mouse.h. */
extern "C" FVM_Result fvm_input_dispatch_secondary_click(FVM_Context *context, double x, double y)
{
    if (!fvm_mouse_context_usable(context) || !fvm_mouse_event_valid(FVM_MOUSE_EVENT_UP, x, y) ||
        context->mouse_dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        DeliveryScope guard(context);
        FVM_ExecutionWorkScope work(context);
        return fvm_avm2::secondary_stage_click(context, x, y, work);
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


/* [GC:] EN/RU: See mouse.h. / См. mouse.h. */
extern "C" FVM_Result fvm_input_dispatch_middle_pointer(FVM_Context *context, FVM_MouseEventType type, double x, double y)
{
    if (!fvm_mouse_context_usable(context) || (type != FVM_MOUSE_EVENT_DOWN && type != FVM_MOUSE_EVENT_UP) ||
        !fvm_mouse_event_valid(type, x, y) ||
        context->mouse_dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        DeliveryScope guard(context);
        FVM_ExecutionWorkScope work(context);
        return fvm_avm2::middle_stage_pointer(context, type == FVM_MOUSE_EVENT_DOWN, x, y, work);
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


/* [GC:] EN: Cancel the current Stage press within one guarded host delivery.
 * RU: Отменить текущее нажатие Stage в рамках одной защищённой доставки хоста. */
extern "C" FVM_Result fvm_input_cancel_primary_pointer(FVM_Context *context)
{
    if (!fvm_mouse_context_usable(context) || context->mouse_dispatching)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        DeliveryScope guard(context);
        FVM_ExecutionWorkScope work(context);
        return fvm_avm2::cancel_primary_pointer(context, work);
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
