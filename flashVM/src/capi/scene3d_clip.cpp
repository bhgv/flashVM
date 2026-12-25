/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture numeric spatial poses on native clips and compose the live
 * display tree, independently of the legacy affine renderer.
 * RU: Сохранять пространственные позы нативных клипов и вычислять преобразования
 * живого дерева независимо от прежнего аффинного отрисовщика.
 */
#include "flashvm/scene3d.h"
#include "flashvm/movieclip.h"
#include "../avm2/matrix3d.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_viewport.hpp"
#include <cmath>
#include <limits>
#include <new>

namespace
{
const char PoseKey[] = "scene3dPose"; /* [GC:] EN: Private managed snapshot edge. / RU: Приватная ссылка на управляемую копию. */


/* [GC:] EN: Validate a live context-owned clip or stage and its private data object.
 * RU: Проверить живой клип или сцену контекста и внутренний объект данных. */
FVM_Result clip_state(FVM_Context *context, FVM_Object *clip, FVM_Object *&data)
{
    if (!context || !clip || clip->owner != context ||
        fvm_movieclip_storage::state(clip, data) != FVM_OK || data->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* [GC:] EN: Read the immutable private Matrix3D snapshot into caller-owned storage.
 * Missing edge is NOT_FOUND; corrupt state is INVALID_ARGUMENT.
 * RU: Прочитать неизменяемую закрытую копию Matrix3D в память вызывающего.
 * Нет ссылки — NOT_FOUND; неверное состояние — INVALID_ARGUMENT. */
FVM_Result read_pose(FVM_Context *context, FVM_Object *data, FVM_Scene3DMatrix &out)
{
    const fvm_movieclip_storage::Properties::const_iterator field = data->properties.find(PoseKey);
    if (field == data->properties.end())
    {
        return FVM_NOT_FOUND;
    }
    const fvm_avm2::Matrix3DData *pose = fvm_avm2::matrix3d_value(context, field->second);
    if (!pose)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < FVM_SCENE3D_MATRIX_ELEMENTS; ++i)
    {
        if (!(std::fabs(pose->values[i]) <= std::numeric_limits<float>::max()))
        {
            return FVM_INVALID_ARGUMENT;
        }
        out.values[i] = pose->values[i];
    }
    return FVM_OK;
}


/* [GC:] EN: Read one visual local pose. Preserve the existing affine arithmetic for
 * non-spatial nodes, including scrollRect's content origin. With a spatial pose,
 * compose the content offset in local space so Z and W are affected as well.
 * RU: Прочитать локальную матрицу вывода. Для 2D сохранить прежнюю affine
 * арифметику, включая начало содержимого scrollRect. Для 3D добавить смещение
 * в локальной системе, чтобы оно учитывало также Z и W. */
FVM_Result visual_pose(FVM_Context *context, FVM_Object *clip, FVM_Object *data,
                       FVM_Scene3DMatrix &out, bool &authored)
{
    FVM_Result status = read_pose(context, data, out);
    if (status != FVM_OK && status != FVM_NOT_FOUND)
    {
        return status;
    }
    authored = status == FVM_OK;
    double rect[4];
    if (authored)
    {
        if (!fvm_movieclip_viewport::rectangle(*data, rect))
        {
            return FVM_OK;
        }
        const FVM_Affine shift = {1, 0, 0, 1, -rect[0], -rect[1]};
        FVM_Scene3DMatrix offset;
        status = fvm_scene3d_from_affine(&shift, &offset);
        return status == FVM_OK ? fvm_scene3d_compose(&out, &offset, &out) : status;
    }
    FVM_Affine local;
    status = fvm_movieclip_get_matrix(context, clip, &local);
    if (status != FVM_OK)
    {
        return status;
    }
    if (fvm_movieclip_viewport::rectangle(*data, rect))
    {
        local.x0 -= local.xx * rect[0] + local.xy * rect[1];
        local.y0 -= local.yx * rect[0] + local.yy * rect[1];
    }
    return fvm_scene3d_from_affine(&local, &out);
}
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_pose(FVM_Context *context, FVM_Object *clip,
                                               const FVM_Scene3DMatrix *matrix)
{
    FVM_Object *data = 0;
    if (clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        if (!matrix)
        {
            data->properties.erase(PoseKey);
            return FVM_OK;
        }
        fvm_avm2::Matrix3DData copy;
        for (unsigned int i = 0; i < FVM_SCENE3D_MATRIX_ELEMENTS; ++i)
        {
            if (!(std::fabs(matrix->values[i]) <= std::numeric_limits<float>::max()))
            {
                return FVM_INVALID_ARGUMENT;
            }
            copy.values[i] = matrix->values[i];
        }
        /* [GC:] EN: Publish only a complete managed snapshot, never the caller's
         * buffer or a mutable object handed to ActionScript.
         * RU: Публиковать только полную управляемую копию, не буфер вызывающего
         * и не изменяемый объект, переданный ActionScript. */
        FVM_Value value;
        const FVM_Result status = fvm_avm2::new_matrix3d_value(context, copy, value);
        if (status == FVM_OK)
        {
            data->properties[PoseKey] = value;
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_get_pose(FVM_Context *context, FVM_Object *clip,
                                               FVM_Scene3DMatrix *out)
{
    FVM_Object *data = 0;
    if (!out || clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Scene3DMatrix snapshot;
        const FVM_Result status = read_pose(context, data, snapshot);
        if (status == FVM_OK)
        {
            *out = snapshot;
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_world_pose(FVM_Context *context, FVM_Object *clip,
                                                 FVM_Scene3DMatrix *out, int *has_pose)
{
    if (!out || !has_pose || !clip || !context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
        FVM_Scene3DMatrix world;
        FVM_Result status = fvm_scene3d_from_affine(&identity, &world);
        bool spatial = false;
        unsigned int levels = 0;
        while (clip && status == FVM_OK && levels < FVM_MOVIECLIP_MATRIX_MAX_ANCESTORS)
        {
            ++levels;
            FVM_Object *data = 0;
            status = clip_state(context, clip, data);
            if (status != FVM_OK)
            {
                return status;
            }
            FVM_Scene3DMatrix local;
            bool authored = false;
            status = visual_pose(context, clip, data, local, authored);
            if (status == FVM_OK)
            {
                status = fvm_scene3d_compose(&local, &world, &world);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            spatial = spatial || authored;
            FVM_Value parent;
            if (fvm_movieclip_storage::field(data, "parent", parent) != FVM_OK ||
                (parent.type != FVM_VALUE_NULL && (parent.type != FVM_VALUE_OBJECT || !parent.object)))
            {
                return FVM_INVALID_ARGUMENT;
            }
            clip = parent.type == FVM_VALUE_OBJECT ? parent.object : 0;
        }
        if (status != FVM_OK || clip)
        {
            return status != FVM_OK ? status : FVM_INVALID_ARGUMENT;
        }
        *out = world;
        *has_pose = spatial ? 1 : 0;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_transform(FVM_Context *context, FVM_Object *clip,
                                                    const FVM_Affine *affine,
                                                    const FVM_Scene3DMatrix *matrix)
{
    FVM_Object *data = 0;
    if ((affine && matrix) || clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        const fvm_detail::string key(PoseKey);
        if (!matrix)
        {
            const FVM_Result status = affine ? fvm_movieclip_set_matrix(context, clip, affine) : FVM_OK;
            if (status == FVM_OK)
            {
                data->properties.erase(key);
            }
            return status;
        }
        /* EN: Prepare the unprojected XY fallback before any managed allocation.
         * RU: Подготовить непроецированную XY-матрицу до управляемого выделения. */
        const unsigned int column = FVM_MATRIX3D_ORDER;
        const FVM_Affine fallback = {matrix->values[0], matrix->values[1],
            matrix->values[column], matrix->values[column + 1],
            matrix->values[column * 3], matrix->values[column * 3 + 1]};
        const fvm_movieclip_storage::Properties::iterator old = data->properties.find(key);
        const bool existed = old != data->properties.end();
        FVM_Value previous;
        if (existed)
        {
            previous = old->second;
        }
        FVM_Result status = fvm_scene3d_clip_set_pose(context, clip, matrix);
        if (status != FVM_OK)
        {
            return status;
        }
        /* [GC:] EN: set_matrix stages both maps without callbacks and keeps the
         * new pose edge on success. On failure it leaves the live maps intact,
         * so rollback needs no allocations. The outer guard protects previous.
         * RU: set_matrix готовит обе таблицы без callback и при успехе сохраняет
         * новую ссылку. При отказе таблицы прежние, откат не требует выделения.
         * Внешний барьер удерживает previous. */
        status = fvm_movieclip_set_matrix(context, clip, &fallback);
        if (status != FVM_OK)
        {
            if (existed)
            {
                data->properties.find(key)->second = previous;
            }
            else
            {
                data->properties.erase(key);
            }
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_relative_pose(FVM_Context *context, FVM_Object *source,
                                                    FVM_Object *target, FVM_Scene3DMatrix *out,
                                                    int *source_has_pose)
{
    if (!context || !source || !target || !out || !source_has_pose ||
        source->owner != context || target->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    FVM_Scene3DMatrix source_world, target_world, relative;
    int spatial = 0, target_spatial = 0;
    FVM_Result status = fvm_scene3d_clip_world_pose(context, source, &source_world, &spatial);
    if (status == FVM_OK)
    {
        status = fvm_scene3d_clip_world_pose(context, target, &target_world, &target_spatial);
    }
    if (status == FVM_OK)
    {
        status = fvm_scene3d_relative(&source_world, &target_world, &relative);
    }
    if (status == FVM_OK)
    {
        *out = relative;
        *source_has_pose = spatial;
    }
    return status;
}
