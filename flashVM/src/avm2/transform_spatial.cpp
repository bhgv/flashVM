/* Copyright (c) 2026 bhgv
 * [GC:] EN: Adapt typed Transform values to attached clip poses and relative
 * matrices through the same C ABI used by native hosts.
 * RU: Связывать типизированные Transform с привязанными позами клипов
 * и относительные матрицы через тот же C ABI, что используют нативные хосты.
 */
#include "transform_spatial.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "matrix3d.hpp"
#include "../swf/format_constants.h"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "flashvm/stage.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Create an independent script value from the C ABI's copied coefficients.
 * RU: Создать независимое значение скрипта из скопированных коэффициентов C ABI. */
FVM_Result matrix_value(FVM_Context *context, const FVM_Scene3DMatrix &matrix, FVM_Value &out)
{
    Matrix3DData data;
    std::memcpy(data.values, matrix.values, sizeof(data.values));
    return new_matrix3d_value(context, data, out);
}
}


/* EN/RU: See transform_spatial.hpp. / См. transform_spatial.hpp. */
bool spatial_transform_member(const FVM_Value &name)
{
    return core_name(name, "matrix3D") || core_name(name, "perspectiveProjection") ||
        core_name(name, "getRelativeMatrix3D");
}


/* EN/RU: See transform_spatial.hpp. / См. transform_spatial.hpp. */
size_t spatial_transform_arity(const FVM_Value &name, unsigned int version)
{
    return version >= FVM_SWF_VERSION_10 && core_name(name, "getRelativeMatrix3D") ?
        1 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See transform_spatial.hpp. / См. transform_spatial.hpp. */
FVM_Result read_spatial_transform(FVM_Object &target, FVM_Value &out)
{
    FVM_Object *matrix = 0;
    const FVM_Result status = fvm_scene3d_clip_get_matrix3d(target.owner, &target, &matrix);
    if (status == FVM_NOT_FOUND)
    {
        default_value(ObjectType, out);
        return FVM_OK;
    }
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(matrix);
    }
    return status;
}


/* [GC:] EN/RU: See transform_spatial.hpp. / См. transform_spatial.hpp. */
FVM_Result write_spatial_transform(FVM_Object &target, FVM_Value value)
{
    FVM_Context *context = target.owner;
    const FVM_Result typed = coerce(context, value, Matrix3DType);
    if (typed != FVM_OK)
    {
        return typed == FVM_ERROR ? raise_error(context, NativeTypeError, "Expected Matrix3D or null",
            FVM_AVM2_COERCION_ERROR) : typed;
    }
    FVM_Result status;
    if (value.type == FVM_VALUE_NULL)
    {
        /* EN: Null returns the DisplayObject to identity in the AS3 SWF 10
         * profile; the independent C ABI's null/null form still preserves XY.
         * RU: Null возвращает DisplayObject к единичной матрице в профиле
         * AS3 SWF 10; независимый C ABI с двумя null сохраняет прежнюю XY. */
        const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
        status = fvm_scene3d_clip_set_transform(context, &target, &identity, 0);
    }
    else
    {
        status = fvm_scene3d_clip_bind_matrix3d(context, &target, value.object);
        if (status == FVM_ERROR)
        {
            return raise_error(context, NativeArgumentError,
                "Error #2189: A Matrix3D can not be assigned to more than one DisplayObject.",
                FVM_AVM2_MATRIX3D_OWNER_ERROR);
        }
        if (status == FVM_INVALID_ARGUMENT)
        {
            return raise_error(context, NativeArgumentError, "Invalid spatial matrix", FVM_AVM2_SPATIAL_MATRIX_ERROR);
        }
    }
    return status == FVM_OK ? fvm_stage_request_update(context) : status;
}


/* [GC:] EN/RU: See transform_spatial.hpp. / См. transform_spatial.hpp. */
FVM_Result promote_spatial_transform(FVM_Object &target)
{
    FVM_Context *context = target.owner;
    FVM_Scene3DMatrix matrix;
    FVM_Result status = fvm_scene3d_clip_get_pose(context, &target, &matrix);
    if (status == FVM_OK)
    {
        return FVM_OK;
    }
    if (status != FVM_NOT_FOUND)
    {
        return status;
    }
    /* EN: Preserve the existing local affine as a spatial pose. No world
     * transform or camera is involved; only the common C ABI commits state.
     * RU: Сохранить текущую локальную affine как пространственную позу.
     * Мировая матрица и камера не нужны; состояние публикует общий C ABI. */
    FVM_Affine affine;
    status = fvm_movieclip_get_matrix(context, &target, &affine);
    if (status == FVM_OK)
    {
        status = fvm_scene3d_from_affine(&affine, &matrix);
    }
    if (status == FVM_OK)
    {
        status = fvm_scene3d_clip_set_transform(context, &target, 0, &matrix);
    }
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeArgumentError, "Invalid spatial matrix", FVM_AVM2_SPATIAL_MATRIX_ERROR);
    }
    return status == FVM_OK ? fvm_stage_request_update(context) : status;
}


/* [GC:] EN/RU: See transform_spatial.hpp. / См. transform_spatial.hpp. */
FVM_Result call_spatial_transform(FVM_Object &source, const FVM_Value &name,
                                 size_t count, const FVM_Value *args, FVM_Value &out,
                                 unsigned int version)
{
    if (spatial_transform_arity(name, version) == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = source.owner;
    if (count != 1)
    {
        return raise_error(context, NativeArgumentError, "getRelativeMatrix3D expects one argument",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value target = args[0];
    const FVM_Result typed = coerce(context, target, DisplayObjectType);
    if (typed != FVM_OK)
    {
        return typed == FVM_ERROR ? raise_error(context, NativeTypeError, "Expected DisplayObject",
            FVM_AVM2_COERCION_ERROR) : typed;
    }
    if (target.type == FVM_VALUE_NULL)
    {
        return raise_error(context, NativeTypeError, "Error #2007: Parameter relativeTo must be non-null.", FVM_AVM2_DISPLAY_NULL_ARGUMENT);
    }
    FVM_Scene3DMatrix matrix;
    int spatial = 0;
    const FVM_Result status = fvm_scene3d_clip_relative_pose(context, &source, target.object, &matrix, &spatial);
    if (status != FVM_OK)
    {
        return status == FVM_INVALID_ARGUMENT ? raise_error(context, NativeArgumentError,
            "Invalid relative spatial transform", FVM_AVM2_SPATIAL_MATRIX_ERROR) : status;
    }
    if (!spatial)
    {
        default_value(ObjectType, out);
        return FVM_OK;
    }
    return matrix_value(context, matrix, out);
}
}
