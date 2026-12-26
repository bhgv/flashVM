/* Copyright (c) 2026 bhgv
 * EN: Share the SWF 10 translation adapter between interpreted and JIT access.
 * RU: Общий адаптер переноса SWF 10 для интерпретируемого и JIT-доступа.
 */
#include "display_spatial.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/runtime.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{


/* EN/RU: See display_spatial.hpp. / См. display_spatial.hpp. */
unsigned int display_translation_axis(const FVM_Value &name, unsigned int version)
{
    if (core_name(name, "x"))
    {
        return FVM_SCENE3D_AXIS_X;
    }
    if (core_name(name, "y"))
    {
        return FVM_SCENE3D_AXIS_Y;
    }
    return spatial_display_property(name, version) ? FVM_SCENE3D_AXIS_Z : FVM_SCENE3D_AXIS_COUNT;
}


/* EN/RU: See display_spatial.hpp. / См. display_spatial.hpp. */
bool spatial_display_property(const FVM_Value &name, unsigned int version)
{
    return version >= FVM_SWF_VERSION_10 && core_name(name, "z");
}


/* [GC:] EN/RU: See display_spatial.hpp. / См. display_spatial.hpp. */
FVM_Result read_display_translation(FVM_Object &clip, const FVM_Value &name,
                                    unsigned int version, FVM_Value &out)
{
    const unsigned int axis = display_translation_axis(name, version);
    if (axis == FVM_SCENE3D_AXIS_COUNT)
    {
        return FVM_NOT_FOUND;
    }
    double position = 0;
    const FVM_Result status = fvm_scene3d_clip_get_translation(clip.owner, &clip, axis, &position);
    if (status == FVM_OK)
    {
        fvm_value_number(&out, position);
    }
    return status;
}


/* [GC:] EN/RU: See display_spatial.hpp. / См. display_spatial.hpp. */
FVM_Result write_display_translation(FVM_Object &clip, const FVM_Value &name,
                                     unsigned int version, FVM_Value value)
{
    const unsigned int axis = display_translation_axis(name, version);
    if (axis == FVM_SCENE3D_AXIS_COUNT)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = clip.owner;
    const FVM_Result converted = coerce(context, value, NumberType);
    if (converted != FVM_OK)
    {
        return converted;
    }
    const FVM_Result status = fvm_scene3d_clip_set_translation(context, &clip, axis, value.number);
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(context, NativeArgumentError, "Invalid spatial translation", FVM_AVM2_SPATIAL_MATRIX_ERROR) :
        status;
}
}
