/* Copyright (c) 2026 bhgv
 * EN: Host read-only access to the live Stage3D device outside guest execution.
 * RU: Доступ хоста к живому устройству Stage3D вне исполнения гостя.
 */
#include "flashvm/stage3d.h"
#include "../avm2/stage3d_objects.hpp"
#include "../core/runtime.hpp"

namespace
{


/* EN: Reject context lifecycle and guest-execution reentry.
 * RU: Отклонить повторный вход при исполнении гостя и смене жизненного цикла. */
bool usable(FVM_Context *context, unsigned int index)
{
    return context && !index && !context->destroying && !context->gc_collecting &&
        !context->gc_releasing && !context->swf_advancing && !context->swf_importing &&
        !context->avm2_running && !context->avm2_loading && !context->script_depth;
}
}


/* EN/RU: See flashvm/stage3d.h. / См. flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index, FVM_GraphicsDeviceInfo *out)
{
    if (!usable(context, index) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, index);
    return device ? fvm_graphics_device_info(device, out) : FVM_NOT_FOUND;
}


/* EN/RU: See flashvm/stage3d.h. / См. flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_readback(FVM_Context *context, unsigned int index, void *pixels, size_t capacity)
{
    if (!usable(context, index) || !pixels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, index);
    return device ? fvm_graphics_device_readback(device, pixels, capacity) : FVM_NOT_FOUND;
}
