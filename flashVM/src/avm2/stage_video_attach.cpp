/* Copyright (c) 2026 bhgv
 * [GC:] EN: Versioned StageVideo attachment over the owner source table.
 * RU: Версионная привязка StageVideo через таблицу источников владельца.
 */
#include "stage_video_objects.hpp"
#include "caller_api_level.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "flashvm/stage_video.h"

namespace fvm_avm2
{


/* EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
bool stage_video_camera_denied(FVM_Context *context, const FVM_Value &name)
{
    return core_name(name, "attachCamera") && !caller_api_at_least(context, FVM_AVM2_API_FP11_4);
}


/* EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
bool stage_video_method(FVM_Context *context, const FVM_Value &name)
{
    return core_name(name, "attachNetStream") ||
        (core_name(name, "attachCamera") && !stage_video_camera_denied(context, name));
}


/* [GC:] EN/RU: See stage_video_objects.hpp. / См. stage_video_objects.hpp. */
FVM_Result call_stage_video(FVM_Object &handle, const FVM_Value &name, size_t count,
                            const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = handle.owner;
    if (stage_video_camera_denied(context, name))
    {
        return raise_error(context, NativeReferenceError, "StageVideo.attachCamera requires FP11.4",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (!stage_video_method(context, name))
    {
        return FVM_NOT_FOUND;
    }
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "StageVideo attachment expects one argument",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool camera = core_name(name, "attachCamera");
    FVM_Value source = args[0];
    const FVM_Result converted = coerce(context, source, camera ? CameraType : NetStreamType);
    if (converted != FVM_OK)
    {
        return converted == FVM_ERROR ?
            raise_error(context, NativeTypeError, "StageVideo attachment requires the declared source type or null",
                FVM_AVM2_COERCION_ERROR) : converted;
    }
    unsigned int index = 0;
    const FVM_Result alive = stage_video_require_live(handle, index);
    if (alive != FVM_OK)
    {
        return alive;
    }
    FVM_Object *object = source.type == FVM_VALUE_OBJECT ? source.object : 0;
    const FVM_Result result = camera ? fvm_stage_video_attach_camera(context, index, object) :
        fvm_stage_video_attach(context, index, object);
    if (camera && result == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeArgumentError, "StageVideo Camera is not the current authorized source", 2004);
    }
    if (result == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return result;
}
}
