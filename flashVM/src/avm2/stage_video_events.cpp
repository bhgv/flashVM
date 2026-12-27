/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver the coalesced host StageVideo availability on the active
 * Stage. No decoder or window callback enters ActionScript directly.
 * RU: Доставлять объединённую доступность StageVideo хоста на активной Stage.
 * Обработчики декодера и окна не входят непосредственно в ActionScript.
 */
#include "stage.hpp"
#include "builtin_version.hpp"
#include "service_events.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{
const unsigned long StageVideoReported = 2; /* EN: Private Stage boolean. RU: Закрытый флаг Stage. */
}


/* [GC:] EN/RU: See stage.hpp. / См. stage.hpp. */
FVM_Result stage_video_availability_event(FVM_Object &stage)
{
    FVM_Context *context = stage.owner;
    if (!stage_document(stage) ||
        !native_version_allowed(NativeStageVideoAvailabilityEvent,
                                context->swf_info.version, context->avm2_api_profile))
    {
        return FVM_OK;
    }
    const bool available = context->stage_video.count != 0;
    const fvm_movieclip_storage::Slots::const_iterator prior = stage.indexed.find(StageVideoReported);
    if (prior != stage.indexed.end() && prior->second.boolean == available)
    {
        return FVM_OK;
    }
    FVM_Value value;
    const FVM_Result result = fvm_value_string(&value, available ? "available" : "unavailable");
    if (result != FVM_OK)
    {
        return result;
    }
    /* EN: Mark before invoking the listener, so later changes coalesce at the
     * next owner boundary. RU: Отметить до вызова, последующие изменения
     * объединяются на следующей границе исполнения владельца. */
    fvm_value_boolean(&stage.indexed[StageVideoReported], available);
    return service_event(stage, NativeStageVideoAvailabilityEvent, "stageVideoAvailability", &value);
}
}
