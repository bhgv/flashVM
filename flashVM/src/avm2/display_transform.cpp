/* Copyright (c) 2026 bhgv
 * [GC:] EN: Share native Transform ownership and color state with AVM1.
 * RU: Использовать общую с AVM1 привязку Transform и цветовое состояние.
 */
#include "display_transform.hpp"
#include "transform_spatial.hpp"
#include "../swf/format_constants.h"
#include "flashvm/scene3d.h"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "matrix.hpp"
#include "perspective.hpp"
#include "../standard/transform_scene.hpp"
#include "../standard/transform_state.hpp"
#include "flashvm/execution.h"
#include "flashvm/movieclip.h"
#include "flashvm/stage.h"

namespace fvm_avm2
{


/* [GC:] EN/RU: See display_transform.hpp. / См. display_transform.hpp. */
FVM_Result read_display_transform(FVM_Object &display, FVM_Value &out)
{
    const FVM_Result result = fvm_object_get(display.owner, &display, "transform", &out);
    return result == FVM_OK && !transform_target(display.owner, out) ? FVM_UNSUPPORTED : result;
}


/* [GC:] EN/RU: See display_transform.hpp. / См. display_transform.hpp. */
FVM_Result write_display_transform(FVM_Object &display, FVM_Value value, unsigned int version)
{
    FVM_Context *context = display.owner;
    const FVM_Result typed = coerce(context, value, TransformType);
    if (typed != FVM_OK)
    {
        return typed;
    }
    FVM_Object *source = transform_target(context, value);
    if (!source)
    {
        return raise_error(context, NativeTypeError, "Transform must not be null", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    if (version >= FVM_SWF_VERSION_10)
    {
        return fvm_scene3d_clip_copy_transform(context, &display, source);
    }
    const FVM_Result result = fvm_exec_clip_copy_transform(context, &display, source);
    return result == FVM_OK ? fvm_stage_request_update(context) : result;
}


/* [GC:] EN/RU: See display_transform.hpp. / См. display_transform.hpp. */
FVM_Result construct_transform(FVM_Context *context, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "Transform expects one display object", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value target = args[0];
    const FVM_Result typed = coerce(context, target, DisplayObjectType);
    if (typed != FVM_OK)
    {
        return typed;
    }
    if (target.type == FVM_VALUE_NULL)
    {
        return raise_error(context, NativeTypeError, "DisplayObject must not be null", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    return read_display_transform(*target.object, out);
}


/* EN/RU: See display_transform.hpp. / См. display_transform.hpp. */
FVM_Object *transform_target(FVM_Context *context, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT ? fvm_transform_target(context, value.object) : 0;
}


/* EN/RU: See display_transform.hpp. / См. display_transform.hpp. */
const char *transform_property(const FVM_Value &name, unsigned int version)
{
    if (version >= FVM_SWF_VERSION_10 && core_name(name, "matrix3D"))
    {
        return "matrix3D";
    }
    if (version >= FVM_SWF_VERSION_10 && core_name(name, "perspectiveProjection"))
    {
        return "perspectiveProjection";
    }
    const char *const fields[] = {"matrix", "concatenatedMatrix", "colorTransform", "concatenatedColorTransform", "pixelBounds"};
    for (size_t i = 0; i < sizeof(fields) / sizeof(*fields); ++i)
    {
        if (core_name(name, fields[i]))
        {
            return fields[i];
        }
    }
    return 0;
}


/* [GC:] EN/RU: See display_transform.hpp. / См. display_transform.hpp. */
FVM_Result read_transform(FVM_Object &transform, FVM_Object &target, const FVM_Value &name, FVM_Value &out, unsigned int version)
{
    FVM_Context *context = transform.owner;
    if (spatial_transform_member(name))
    {
        if (version < FVM_SWF_VERSION_10)
        {
            return raise_error(context, NativeReferenceError, "Spatial Transform member not found",
                               FVM_AVM2_SEALED_READ_ERROR);
        }
        if (core_name(name, "perspectiveProjection"))
        {
            return read_projection_transform(target, out);
        }
        return core_name(name, "matrix3D") ? read_spatial_transform(target, out) : FVM_NOT_FOUND;
    }
    const bool local = core_name(name, "matrix");
    if (local || core_name(name, "concatenatedMatrix"))
    {
        if (local && version >= FVM_SWF_VERSION_10)
        {
            FVM_Scene3DMatrix pose;
            const FVM_Result read = fvm_scene3d_clip_get_pose(context, &target, &pose);
            if (read == FVM_OK)
            {
                default_value(ObjectType, out);
                return FVM_OK;
            }
            if (read != FVM_NOT_FOUND)
            {
                return read;
            }
        }
        FVM_Affine matrix;
        const FVM_Result result = local ? fvm_movieclip_get_matrix(context, &target, &matrix) :
            fvm_transform_scene_matrix(context, &target, &matrix);
        return result == FVM_OK ? new_matrix_value(context, matrix, out) : result;
    }
    const char *key = transform_property(name, version);
    return key ? fvm_object_get(context, &transform, key, &out) : FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See display_transform.hpp. / См. display_transform.hpp. */
FVM_Result write_transform(FVM_Object &transform, FVM_Object &target, const FVM_Value &name, FVM_Value value, unsigned int version)
{
    FVM_Context *context = transform.owner;
    if (spatial_transform_member(name))
    {
        if (version < FVM_SWF_VERSION_10)
        {
            return raise_error(context, NativeReferenceError, "Spatial Transform member not found",
                               FVM_AVM2_SEALED_WRITE_ERROR);
        }
        if (core_name(name, "matrix3D"))
        {
            return write_spatial_transform(target, value);
        }
        if (core_name(name, "perspectiveProjection"))
        {
            return write_projection_transform(target, value);
        }
    }
    const bool matrix = core_name(name, "matrix");
    if (!matrix && !core_name(name, "colorTransform"))
    {
        return raise_error(context, NativeReferenceError, "Transform property is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Result result = coerce(context, value, matrix ? MatrixType : ColorTransformType);
    if (result != FVM_OK)
    {
        return result;
    }
    if (value.type == FVM_VALUE_NULL)
    {
        if (matrix && version >= FVM_SWF_VERSION_10)
        {
            return promote_spatial_transform(target);
        }
        return raise_error(context, NativeTypeError, "Transform operand must not be null", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    if (matrix)
    {
        const FVM_Affine snapshot = matrix_snapshot(*value.object);
        result = version >= FVM_SWF_VERSION_10 ?
            fvm_scene3d_clip_set_transform(context, &target, &snapshot, 0) :
            fvm_movieclip_set_matrix(context, &target, &snapshot);
    }
    else
    {
        result = fvm_object_set(context, &transform, "colorTransform", &value);
    }
    return result == FVM_OK ? fvm_stage_request_update(context) : result;
}
}
