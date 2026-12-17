/* Copyright (c) 2026 bhgv
 * [GC:] EN: Apply AS3 pixelDissolve defaults and error handling to the shared raster.
 * RU: Применять параметры и ошибки AS3 pixelDissolve на общем растре.
 */
#include "bitmap.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "../standard/bitmap_dissolve.hpp"
#include "../standard/bitmap_state.hpp"

namespace fvm_avm2
{


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result dissolve_bitmap(FVM_Object &target, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    if (count > 4 && args[4].number < 0)
    {
        return raise_error(context, NativeTypeError, "pixelDissolve needs a nonnegative pixel count",
            FVM_AVM2_COERCION_ERROR);
    }
    const FVM_Result result = fvm_bitmap_pixel_dissolve_avm2(context, &target,
        static_cast<unsigned>(count), args, &out);
    return result == FVM_OK ? fvm_bitmap_publish_write(target) : result;
}
}
