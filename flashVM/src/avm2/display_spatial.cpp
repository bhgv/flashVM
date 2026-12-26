/* Copyright (c) 2026 bhgv
 * EN: Adapt SWF 10 spatial scalar properties to the common scene3d C ABI.
 * RU: Связать скалярные пространственные свойства SWF 10 с общим C ABI scene3d.
 */
#include "display_spatial.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/runtime.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{
namespace
{
/* EN: Identify the axis and the matching C API without duplicating math.
 * RU: Определить ось и соответствующий C API без дублирования математики. */
struct Scalar
{
    const char *name;
    unsigned int axis;
    unsigned int minimum_version;
    bool introduced; /* EN: New fixed SWF10 trait. / RU: Новый фиксированный trait SWF10. */
    FVM_Result (*read)(FVM_Context *, FVM_Object *, unsigned int, double *);
    FVM_Result (*write)(FVM_Context *, FVM_Object *, unsigned int, double);
};

const Scalar Scalars[] = {
    {"x", FVM_SCENE3D_AXIS_X, 0, false, fvm_scene3d_clip_get_translation, fvm_scene3d_clip_set_translation},
    {"y", FVM_SCENE3D_AXIS_Y, 0, false, fvm_scene3d_clip_get_translation, fvm_scene3d_clip_set_translation},
    {"z", FVM_SCENE3D_AXIS_Z, FVM_SWF_VERSION_10, true,
        fvm_scene3d_clip_get_translation, fvm_scene3d_clip_set_translation},
    {"scaleX", FVM_SCENE3D_AXIS_X, FVM_SWF_VERSION_10, false,
        fvm_scene3d_clip_get_scale, fvm_scene3d_clip_set_scale},
    {"scaleY", FVM_SCENE3D_AXIS_Y, FVM_SWF_VERSION_10, false,
        fvm_scene3d_clip_get_scale, fvm_scene3d_clip_set_scale},
    {"scaleZ", FVM_SCENE3D_AXIS_Z, FVM_SWF_VERSION_10, true,
        fvm_scene3d_clip_get_scale, fvm_scene3d_clip_set_scale},
    {"rotation", FVM_SCENE3D_AXIS_Z, FVM_SWF_VERSION_10, false,
        fvm_scene3d_clip_get_rotation, fvm_scene3d_clip_set_rotation},
    {"rotationX", FVM_SCENE3D_AXIS_X, FVM_SWF_VERSION_10, true,
        fvm_scene3d_clip_get_rotation, fvm_scene3d_clip_set_rotation},
    {"rotationY", FVM_SCENE3D_AXIS_Y, FVM_SWF_VERSION_10, true,
        fvm_scene3d_clip_get_rotation, fvm_scene3d_clip_set_rotation},
    {"rotationZ", FVM_SCENE3D_AXIS_Z, FVM_SWF_VERSION_10, true,
        fvm_scene3d_clip_get_rotation, fvm_scene3d_clip_set_rotation}
};


/* EN: Find a spatial scalar exposed in the executing SWF version.
 * RU: Найти пространственный скаляр в версии выполняемого SWF. */
const Scalar *scalar(const FVM_Value &name, unsigned int version)
{
    for (size_t i = 0; i < sizeof(Scalars) / sizeof(*Scalars); ++i)
    {
        if (version >= Scalars[i].minimum_version && core_name(name, Scalars[i].name))
        {
            return Scalars + i;
        }
    }
    return 0;
}
}


/* EN/RU: See display_spatial.hpp. / См. display_spatial.hpp. */
bool display_spatial_scalar(const FVM_Value &name, unsigned int version)
{
    return scalar(name, version) != 0;
}


/* EN/RU: See display_spatial.hpp. / См. display_spatial.hpp. */
bool spatial_display_property(const FVM_Value &name, unsigned int version)
{
    const Scalar *property = scalar(name, version);
    return property && property->introduced;
}


/* [GC:] EN/RU: See display_spatial.hpp. / См. display_spatial.hpp. */
FVM_Result read_display_spatial(FVM_Object &clip, const FVM_Value &name,
                                unsigned int version, FVM_Value &out)
{
    const Scalar *property = scalar(name, version);
    if (!property)
    {
        return FVM_NOT_FOUND;
    }
    double value = 0;
    const FVM_Result status = property->read(clip.owner, &clip, property->axis, &value);
    if (status == FVM_OK)
    {
        fvm_value_number(&out, value);
    }
    return status;
}


/* [GC:] EN/RU: See display_spatial.hpp. / См. display_spatial.hpp. */
FVM_Result write_display_spatial(FVM_Object &clip, const FVM_Value &name,
                                 unsigned int version, FVM_Value value)
{
    const Scalar *property = scalar(name, version);
    if (!property)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = clip.owner;
    const FVM_Result converted = coerce(context, value, NumberType);
    if (converted != FVM_OK)
    {
        return converted;
    }
    const FVM_Result status = property->write(context, &clip, property->axis, value.number);
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(context, NativeArgumentError, "Invalid spatial scalar", FVM_AVM2_SPATIAL_MATRIX_ERROR) :
        status;
}
}
