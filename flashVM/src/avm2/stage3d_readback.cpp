/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 BitmapData readback from the current reference render target.
 * RU: Чтение активной эталонной поверхности Stage3D в BitmapData.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../standard/bitmap_state.hpp"
#include "flashvm/graphics_target.h"

namespace fvm_avm2
{


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result call_stage3d_readback(FVM_Object &handle, const FVM_Value &value,
    FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    FVM_GraphicsDevice *device = context3d_live(handle);
    if (!device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    FVM_BitmapState *bitmap = value.type == FVM_VALUE_OBJECT && value.object &&
        value.object->owner == context ? fvm_bitmap_pixels(value.object) : 0;
    if (!bitmap)
    {
        return raise_error(context, NativeTypeError, "drawToBitmapData requires BitmapData", 1034);
    }
    if (bitmap->disposed || bitmap->deferred || !bitmap->width || !bitmap->height ||
        bitmap->pixels.size() != static_cast<size_t>(bitmap->width) * bitmap->height * 4U)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    if (handle.indexed[ContextTargetNeedsClear].boolean)
    {
        return raise_error(context, NativeError, "Texture target requires clear before readback", 0);
    }
    unsigned int width;
    unsigned int height;
    FVM_Result result = fvm_graphics_device_render_size(device, &width, &height);
    if (result == FVM_OK)
    {
        result = charge_byte_array(work, static_cast<size_t>(width) * height * 4U);
    }
    if (result == FVM_OK)
    {
        result = charge_byte_array(work, bitmap->pixels.size());
    }
    if (result == FVM_OK)
    {
        result = fvm_graphics_device_copy_render_target(device, &bitmap->pixels[0],
            bitmap->width, bitmap->height, static_cast<size_t>(bitmap->width) * 4U,
            bitmap->pixels.size(), bitmap->transparent ? 0 : 1);
    }
    if (result != FVM_OK)
    {
        return context3d_result(context, result);
    }
    return fvm_bitmap_publish_write(*value.object);
}
}
