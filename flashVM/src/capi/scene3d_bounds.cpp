/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose projected clip bounds through the common C ABI.
 * RU: Предоставить границы проекций клипов через общий C ABI.
 */
#include "flashvm/scene3d.h"
#include "scene3d_clip_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_state.hpp"
#include <new>


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_stage_bounds(FVM_Context *context, FVM_Object *clip, int stroke,
                                                    FVM_PathBounds *out, int *has_geometry)
{
    FVM_Object *data = 0;
    if (!out || !has_geometry || (stroke != 0 && stroke != 1) ||
        fvm_scene3d_detail::clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_PathBounds box = {0, 0, 0, 0};
        bool any = false;
        const FVM_Result result = fvm_movieclip_projected_stage_bounds(context, clip, stroke != 0, box, any);
        if (result == FVM_OK)
        {
            *out = box;
            *has_geometry = any ? 1 : 0;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
