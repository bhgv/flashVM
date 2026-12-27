/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver normalized host gestures and expose declared capabilities.
 * RU: Доставлять нормализованные жесты хоста и объявленные возможности.
 */
#include "input_delivery.hpp"
#include "input_event_fields.hpp"
#include "input_target.hpp"
#include "builtin_version.hpp"
#include "vector_value.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/stage_update.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: One source of truth for both delivery and capability names.
 * RU: Единый источник имён для доставки и для возможностей. */
struct GestureSpec
{
    FVM_GestureEventKind kind; /* Host capability bit. / Бит возможности хоста. */
    LoaderEvent event;        /* Shared event spelling. / Общее имя события. */
    GlobalNative type;        /* Exact native class. / Точный нативный класс. */
};


const GestureSpec Specs[] = {
    {FVM_GESTURE_EVENT_PAN, GesturePan, NativeTransformGestureEvent},
    {FVM_GESTURE_EVENT_ROTATE, GestureRotate, NativeTransformGestureEvent},
    {FVM_GESTURE_EVENT_ZOOM, GestureZoom, NativeTransformGestureEvent},
    {FVM_GESTURE_EVENT_SWIPE, GestureSwipe, NativeTransformGestureEvent},
    {FVM_GESTURE_EVENT_TWO_FINGER_TAP, GestureTwoFingerTap, NativeGestureEvent},
    {FVM_GESTURE_EVENT_PRESS_AND_TAP, GesturePressAndTap, NativePressAndTapGestureEvent}
};
const size_t SpecCount = sizeof(Specs) / sizeof(*Specs);
const char *const Phases[] = {"all", "begin", "update", "end"}; /* Public GesturePhase strings. */


/* EN: Look up a single event kind; bit combinations never enter this path.
 * RU: Найти один вид события; сочетания битов сюда не попадают. */
const GestureSpec *gesture_spec(FVM_GestureEventKind kind)
{
    for (size_t i = 0; i < SpecCount; ++i)
    {
        if (kind == Specs[i].kind)
        {
            return &Specs[i];
        }
    }
    return 0;
}


/* [GC:] EN: Fill the projected locations of a rooted event for its original target.
 * RU: Заполнить проецированные координаты удерживаемого события для исходной цели. */
FVM_Result locations(FVM_Object &event, FVM_Object &target, const FVM_GestureEventSample &sample)
{
    double x = sample.stage_x, y = sample.stage_y;
    FVM_Result result = target_local(target, x, y);
    if (result != FVM_OK)
    {
        return result;
    }
    event.indexed[InputStageX] = number(sample.stage_x);
    event.indexed[InputStageY] = number(sample.stage_y);
    event.indexed[InputLocalX] = number(x);
    event.indexed[InputLocalY] = number(y);
    if (sample.kind == FVM_GESTURE_EVENT_PRESS_AND_TAP)
    {
        x = sample.tap_stage_x;
        y = sample.tap_stage_y;
        result = target_local(target, x, y);
        if (result == FVM_OK)
        {
            event.indexed[InputTapStageX] = number(sample.tap_stage_x);
            event.indexed[InputTapStageY] = number(sample.tap_stage_y);
            event.indexed[InputTapLocalX] = number(x);
            event.indexed[InputTapLocalY] = number(y);
        }
    }
    return result;
}


/* EN: Preserve neutral values for fields not associated with the gesture.
 * RU: Сохранить нейтральные значения полей, не относящихся к жесту. */
void transform_values(FVM_Object &event, const FVM_GestureEventSample &sample)
{
    switch (sample.kind)
    {
    case FVM_GESTURE_EVENT_PAN:
    case FVM_GESTURE_EVENT_SWIPE:
        event.indexed[InputOffsetX] = number(sample.offset_x);
        event.indexed[InputOffsetY] = number(sample.offset_y);
        break;
    case FVM_GESTURE_EVENT_ROTATE:
        event.indexed[InputRotation] = number(sample.rotation);
        break;
    case FVM_GESTURE_EVENT_ZOOM:
        event.indexed[InputScaleX] = number(sample.scale_x);
        event.indexed[InputScaleY] = number(sample.scale_y);
        break;
    default:
        break;
    }
}
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result gesture_capability_vector(FVM_Context *context, unsigned long mask, FVM_Value &out)
{
    if (!mask)
    {
        out = object(0);
        return FVM_OK;
    }
    size_t count = 0;
    for (size_t i = 0; i < SpecCount; ++i)
    {
        if (mask & Specs[i].kind)
        {
            ++count;
        }
    }
    FVM_Result result = new_vector(context, VectorStringType, count, true, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, out.object);
    VectorValue &items = *vector_value(context, out);
    count = 0;
    for (size_t i = 0; i < SpecCount; ++i)
    {
        if (mask & Specs[i].kind)
        {
            result = fvm_value_string(&items.elements[count++], loader_event_name(Specs[i].event));
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result gesture_stage_event(FVM_Context *context, const FVM_GestureEventSample &sample,
                               FVM_ExecutionWorkScope &work)
{
    const GestureSpec *spec = gesture_spec(sample.kind);
    if (!spec || sample.phase < FVM_GESTURE_EVENT_PHASE_ALL || sample.phase > FVM_GESTURE_EVENT_PHASE_END)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!context->swf_loaded)
    {
        return FVM_NOT_FOUND;
    }
    if (!context->swf_is_avm2 ||
        !native_version_allowed(spec->type, context->swf_info.version, context->avm2_api_profile))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *stage = 0;
    FVM_Result result = find_input_stage(context, stage);
    if (result != FVM_OK || !stage)
    {
        return result == FVM_OK ? FVM_NOT_FOUND : result;
    }
    FVM_ObjectRootScope retained_stage(context, stage);
    FVM_Object *target = 0;
    result = pointer_target(*stage, sample.stage_x, sample.stage_y, work, target);
    if (result != FVM_OK || !target)
    {
        return result == FVM_OK ? FVM_NOT_FOUND : result;
    }
    FVM_ObjectRootScope retained_target(context, target);
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope roots(context, path);
    FVM_Object *event = 0;
    result = prepare_input_event(*target, spec->event, path, work, event);
    if (result != FVM_OK || !event)
    {
        return result;
    }
    FVM_ObjectRootScope retained_event(context, event);
    result = locations(*event, *target, sample);
    if (result != FVM_OK)
    {
        return result;
    }
    event->indexed[EventClass] = number(spec->type);
    result = fvm_value_string(&event->indexed[InputGesturePhase], Phases[sample.phase]);
    if (result != FVM_OK)
    {
        return result;
    }
    transform_values(*event, sample);
    input_event_modifiers(*event, context->keyboard);
    fvm_value_boolean(&event->indexed[InputControl], context->keyboard.down[FVM_KEY_CONTROL]);
    FVM_StageUpdateEventScope redraw(context, true);
    return deliver_event_path(*target, *event, path, work, 0, 0);
}
}
