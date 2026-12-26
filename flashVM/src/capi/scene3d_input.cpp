/* Copyright (c) 2026 bhgv
 * [GC:] EN: Map actual Stage pointer pixels through the shared scene projection.
 * RU: Отобразить реальные пиксели указателя сцены через общую проекцию.
 */
#include "flashvm/scene3d.h"
#include "scene3d_clip_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_state.hpp"
#include <limits>
#include <new>

namespace
{


/* EN: Check finite numeric output without C99 isfinite.
 * RU: Проверить конечность результата без C99 isfinite. */
bool finite_value(double value)
{
    const double limit = std::numeric_limits<double>::max();
    return value >= -limit && value <= limit;
}
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_stage_to_local(FVM_Context *context, FVM_Object *clip,
                                                       double x, double y, double *out_x, double *out_y)
{
    FVM_Object *data = 0;
    if (!out_x || !out_y || out_x == out_y || !finite_value(x) || !finite_value(y) ||
        fvm_scene3d_detail::clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Scene3DMatrix world3d;
        FVM_Scene3DCamera camera;
        FVM_Result result = fvm_scene3d_clip_projection_state(context, clip, 1, &world3d, &camera);
        double lx, ly;
        if (result == FVM_OK)
        {
            result = fvm_scene3d_unproject(&world3d, &camera, x, y, &lx, &ly);
            if (result == FVM_INVALID_ARGUMENT)
            {
                return FVM_NOT_FOUND;
            }
        }
        else if (result == FVM_NOT_FOUND)
        {
            /* EN: Keep the original binary64 order for flat input coordinates
             * (including AVM2 movies which cannot author spatial poses).
             * RU: Сохранить исходный порядок binary64 для плоского ввода
             * (в том числе AVM2-фильмов без возможности задавать позу). */
            FVM_Affine world;
            result = fvm_movieclip_world_matrix(context, clip, world);
            if (result != FVM_OK)
            {
                return result;
            }
            const double determinant = world.xx * world.yy - world.xy * world.yx;
            if (!determinant || !finite_value(determinant))
            {
                return FVM_NOT_FOUND;
            }
            const double relative_x = x - world.x0;
            const double relative_y = y - world.y0;
            lx = (world.yy * relative_x - world.xy * relative_y) / determinant;
            ly = (world.xx * relative_y - world.yx * relative_x) / determinant;
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!finite_value(lx) || !finite_value(ly))
        {
            return FVM_NOT_FOUND;
        }
        *out_x = lx;
        *out_y = ly;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
