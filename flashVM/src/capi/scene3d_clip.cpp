/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture numeric spatial poses on native clips and compose the live
 * display tree, independently of the legacy affine renderer.
 * RU: Сохранять пространственные позы нативных клипов и вычислять преобразования
 * живого дерева независимо от прежнего аффинного отрисовщика.
 */
#include "flashvm/scene3d.h"
#include "scene3d_clip_state.hpp"
#include "flashvm/movieclip.h"
#include "../avm2/matrix3d.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/movieclip_viewport.hpp"
#include <cmath>
#include <limits>
#include <new>

namespace fvm_scene3d_detail
{
const char PoseKey[] = "scene3dPose"; /* [GC:] EN: Private managed pose edge. / RU: Приватная ссылка на управляемую позу. */


/* [GC:] EN: Validate a live context-owned clip or stage and its private data object.
 * RU: Проверить живой клип или сцену контекста и внутренний объект данных. */
FVM_Result clip_state(FVM_Context *context, FVM_Object *clip, FVM_Object *&data)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !clip || clip->owner != context ||
        fvm_movieclip_storage::state(clip, data) != FVM_OK || data->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}


/* [GC:] EN: Read the private Matrix3D coefficients into caller-owned storage.
 * Missing edge is NOT_FOUND; corrupt state is INVALID_ARGUMENT.
 * RU: Прочитать закрытые коэффициенты Matrix3D в память вызывающего.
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


}

namespace
{
using namespace fvm_scene3d_detail;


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
extern "C" FVM_Result fvm_scene3d_clip_get_translation(FVM_Context *context, FVM_Object *clip,
                                                       unsigned int axis, double *out)
{
    if (!out || axis >= FVM_SCENE3D_AXIS_COUNT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Scene3DMatrix pose;
    const FVM_Result status = fvm_scene3d_clip_get_pose(context, clip, &pose);
    if (status == FVM_OK)
    {
        const unsigned int column = FVM_MATRIX3D_ORDER * FVM_MATRIX3D_COMPONENTS;
        *out = pose.values[column + axis];
    }
    else if (status == FVM_NOT_FOUND && axis == FVM_SCENE3D_AXIS_Z)
    {
        *out = 0;
        return FVM_OK;
    }
    return status;
}


namespace
{
/* [GC:] EN: Share the visual parent traversal with the camera query. Capture
 * the nearest camera from the same visited chain, not a second traversal
 * after callback-capable affine reads.
 * RU: Общий обход визуальных родителей с запросом камеры. Найти ближайшую
 * камеру в той же цепочке, а не повторным обходом после чтения affine. */
FVM_Result world_pose(FVM_Context *context, FVM_Object *clip,
                      FVM_Scene3DMatrix *out, int *has_pose, FVM_Scene3DCamera *camera, FVM_Object *root)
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
        bool spatial = false, camera_found = false, reached_root = false;
        FVM_Scene3DCamera view;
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
            if (clip == root)
            {
                /* EN: Drawing starts in the root's content coordinates; retain
                 * its scroll offset, but ignore all authored pose components.
                 * RU: Рисование начинается в координатах содержимого корня;
                 * сохранить scroll offset, но исключить заданную позу. */
                FVM_Affine shift = identity;
                double rect[4];
                if (fvm_movieclip_viewport::rectangle(*data, rect))
                {
                    shift.x0 = -rect[0];
                    shift.y0 = -rect[1];
                }
                status = fvm_scene3d_from_affine(&shift, &local);
            }
            else
            {
                status = visual_pose(context, clip, data, local, authored);
            }
            if (status == FVM_OK)
            {
                status = fvm_scene3d_compose(&local, &world, &world);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            spatial = spatial || authored;
            if (camera && !camera_found)
            {
                FVM_Scene3DProjection projection;
                double width = 0;
                status = fvm_scene3d_clip_get_projection(context, clip, &projection, &width);
                if (status == FVM_OK)
                {
                    status = fvm_scene3d_projection_to_camera(&projection, width, &view);
                    camera_found = status == FVM_OK;
                }
                else if (status == FVM_NOT_FOUND)
                {
                    status = FVM_OK;
                }
                if (status != FVM_OK)
                {
                    return status;
                }
            }
            if (clip == root)
            {
                reached_root = true;
                clip = 0;
                break;
            }
            FVM_Value parent;
            if (fvm_movieclip_storage::field(data, "parent", parent) != FVM_OK ||
                (parent.type != FVM_VALUE_NULL && (parent.type != FVM_VALUE_OBJECT || !parent.object)))
            {
                return FVM_INVALID_ARGUMENT;
            }
            clip = parent.type == FVM_VALUE_OBJECT ? parent.object : 0;
        }
        if (status != FVM_OK || clip || (root && !reached_root))
        {
            return status != FVM_OK ? status : FVM_INVALID_ARGUMENT;
        }
        if (camera && !camera_found)
        {
            status = default_camera(context, view);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        *out = world;
        *has_pose = spatial ? 1 : 0;
        if (camera)
        {
            *camera = view;
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Determine whether a camera calculation is needed without reading
 * callback-capable affine properties. This keeps the original double path
 * for an entirely flat chain and prevents double invocation of guest getters.
 * RU: Определить необходимость камеры без чтения affine с возможными callback.
 * Это сохраняет прежний double-путь для плоской цепочки и исключает повторные
 * вызовы гостевых геттеров. */
FVM_Result has_spatial_pose(FVM_Context *context, FVM_Object *clip, bool &spatial, FVM_Object *root)
{
    spatial = false;
    for (unsigned int level = 0; clip && level < FVM_MOVIECLIP_MATRIX_MAX_ANCESTORS; ++level)
    {
        FVM_Object *data = 0;
        FVM_Result status = clip_state(context, clip, data);
        if (status != FVM_OK)
        {
            return status;
        }
        if (clip == root)
        {
            return FVM_OK;
        }
        FVM_Scene3DMatrix pose;
        status = read_pose(context, data, pose);
        if (status != FVM_OK && status != FVM_NOT_FOUND)
        {
            return status;
        }
        spatial = spatial || status == FVM_OK;
        FVM_Value parent;
        if (fvm_movieclip_storage::field(data, "parent", parent) != FVM_OK ||
            (parent.type != FVM_VALUE_NULL && (parent.type != FVM_VALUE_OBJECT || !parent.object)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        clip = parent.type == FVM_VALUE_OBJECT ? parent.object : 0;
    }
    return clip || root ? FVM_INVALID_ARGUMENT : FVM_OK;
}
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_world_pose(FVM_Context *context, FVM_Object *clip,
                                                 FVM_Scene3DMatrix *out, int *has_pose)
{
    return world_pose(context, clip, out, has_pose, 0, 0);
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_projection_state(FVM_Context *context, FVM_Object *clip,
                                                        int require_pose, FVM_Scene3DMatrix *world,
                                                        FVM_Scene3DCamera *camera)
{
    FVM_Object *data = 0;
    if (!world || !camera || (require_pose != 0 && require_pose != 1) ||
        clip_state(context, clip, data) != FVM_OK || fvm_movieclip_is_class_prototype(clip))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        if (require_pose)
        {
            bool spatial = false;
            const FVM_Result status = has_spatial_pose(context, clip, spatial, 0);
            if (status != FVM_OK || !spatial)
            {
                return status == FVM_OK ? FVM_NOT_FOUND : status;
            }
        }
        int spatial = 0;
        return world_pose(context, clip, world, &spatial, camera, 0);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_subtree_projection_state(FVM_Context *context, FVM_Object *clip,
    FVM_Object *root, int require_pose, FVM_Scene3DMatrix *world, FVM_Scene3DCamera *camera)
{
    FVM_Object *data = 0;
    if (!world || !camera || (require_pose != 0 && require_pose != 1) ||
        clip_state(context, clip, data) != FVM_OK || clip_state(context, root, data) != FVM_OK ||
        fvm_movieclip_is_class_prototype(clip) || fvm_movieclip_is_class_prototype(root))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        bool spatial = false;
        const FVM_Result status = has_spatial_pose(context, clip, spatial, root);
        if (status != FVM_OK || (require_pose && !spatial))
        {
            return status == FVM_OK ? FVM_NOT_FOUND : status;
        }
        int authored = 0;
        return world_pose(context, clip, world, &authored, camera, root);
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
