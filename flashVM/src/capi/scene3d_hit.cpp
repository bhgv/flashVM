/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose projected painted geometry through the shared C ABI.
 * RU: Предоставить проецируемую геометрию через общий C ABI.
 */
#include "flashvm/scene3d.h"
#include "scene3d_clip_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_state.hpp"
#include <limits>
#include <new>


namespace
{


/* [GC:] EN: Validate and retain the same state for both native shape entry points.
 * RU: Проверить и удержать одно состояние для обоих нативных входов формы. */
FVM_Result hit_shape(FVM_Context *context, FVM_Object *clip, double x, double y, int *out, bool own)
{
    FVM_Object *data = 0;
    const double finite = std::numeric_limits<double>::max();
    if (!out || !(x >= -finite && x <= finite && y >= -finite && y <= finite) ||
        fvm_scene3d_detail::clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        bool inside = false;
        const FVM_Result result = own ? fvm_movieclip_own_shape_hit(context, clip, x, y, inside, true) :
            fvm_movieclip_masked_shape_hit(context, clip, x, y, inside, true);
        if (result == FVM_OK)
        {
            *out = inside ? 1 : 0;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_hit_shape(FVM_Context *context, FVM_Object *clip,
                                                  double x, double y, int *out)
{
    return hit_shape(context, clip, x, y, out, false);
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_hit_own_shape(FVM_Context *context, FVM_Object *clip,
                                                      double x, double y, int *out)
{
    return hit_shape(context, clip, x, y, out, true);
}
