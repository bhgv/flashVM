/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver explicit contacts using the shared input path.
 * RU: Доставлять явные контакты по общему пути ввода.
 */
#include "input_delivery.hpp"
#include "input_target.hpp"
#include "builtin_version.hpp"
#include "input_event_fields.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/stage_update.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result touch_stage_event(FVM_Context *context, FVM_TouchPhase phase, const FVM_TouchSample &sample,
                             FVM_ExecutionWorkScope &work)
{
    if (!context->swf_loaded)
    {
        return FVM_NOT_FOUND;
    }
    if (!context->swf_is_avm2 ||
        !native_version_allowed(NativeTouchEvent, context->swf_info.version, context->avm2_api_profile))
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
    const LoaderEvent id = phase == FVM_TOUCH_EVENT_BEGIN ? TouchBegin : phase == FVM_TOUCH_EVENT_MOVE ?
        TouchMove : phase == FVM_TOUCH_EVENT_END ? TouchEnd : TouchTap;
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope roots(context, path);
    FVM_Object *event = 0;
    result = prepare_input_event(*target, id, path, work, event);
    if (result != FVM_OK || !event)
    {
        return result;
    }
    FVM_ObjectRootScope retained_event(context, event);

    /* EN: Project once for the original target; bubbling retains this snapshot.
     * RU: Проецировать один раз для исходной цели; при всплытии сохранить снимок. */
    double x = sample.stage_x, y = sample.stage_y;
    result = target_local(*target, x, y);
    if (result != FVM_OK)
    {
        return result;
    }
    event->indexed[EventClass] = number(NativeTouchEvent);
    event->indexed[InputTouchId] = number(static_cast<double>(sample.point_id));
    fvm_value_boolean(&event->indexed[InputPrimary], sample.primary);
    event->indexed[InputStageX] = number(sample.stage_x);
    event->indexed[InputStageY] = number(sample.stage_y);
    event->indexed[InputLocalX] = number(x);
    event->indexed[InputLocalY] = number(y);
    event->indexed[InputSizeX] = number(sample.size_x);
    event->indexed[InputSizeY] = number(sample.size_y);
    event->indexed[InputPressure] = number(sample.pressure);
    input_event_modifiers(*event, context->keyboard);
    FVM_StageUpdateEventScope redraw(context, true);
    return deliver_event_path(*target, *event, path, work, 0, 0);
}
}
