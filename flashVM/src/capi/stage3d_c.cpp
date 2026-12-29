/* Copyright (c) 2026 bhgv
 * EN: Host policy and read-only access to live Stage3D devices outside guest execution.
 * RU: Политика и доступ хоста к устройствам Stage3D вне исполнения гостя.
 */
#include "flashvm/stage3d.h"
#include "../avm2/stage3d_objects.hpp"
#include "../avm2/byte_array.hpp"
#include "../core/runtime.hpp"
#include "flashvm/stage.h"

namespace
{


/* EN: Reject context lifecycle and guest-execution reentry.
 * RU: Отклонить повторный вход при исполнении гостя и смене жизненного цикла. */
bool usable(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting &&
        !context->gc_releasing && !context->swf_advancing && !context->swf_importing &&
        !context->avm2_running && !context->avm2_loading && !context->script_depth;
}
}


/* EN/RU: See flashvm/stage3d.h. / См. flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index, FVM_GraphicsDeviceInfo *out)
{
    if (!usable(context) || index >= context->stage3d_host.count || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, index);
    return device ? fvm_graphics_device_info(device, out) : FVM_NOT_FOUND;
}


/* EN/RU: See flashvm/stage3d.h. / См. flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_readback(FVM_Context *context, unsigned int index, void *pixels, size_t capacity)
{
    if (!usable(context) || index >= context->stage3d_host.count || !pixels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, index);
    return device ? fvm_graphics_device_readback(device, pixels, capacity) : FVM_NOT_FOUND;
}


/* EN/RU: See flashvm/stage3d.h. / См. flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_configure(FVM_Context *context, unsigned int count, int alpha)
{
    if (!usable(context) || count > FVM_STAGE3D_MAX_PLANES || (alpha != 0 && alpha != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Stage3DHostState &host = context->stage3d_host;
    if (count == host.count && alpha == host.alpha)
    {
        return FVM_OK;
    }
    const FVM_Result result = fvm_stage_request_update(context);
    if (result != FVM_OK)
    {
        return result;
    }
    if (count < host.count)
    {
        fvm_avm2::retire_stage3d_from(context, count);
    }
    if (host.next >= count)
    {
        host.next = 0;
    }
    host.count = count;
    host.alpha = alpha;
    return FVM_OK;
}


/* EN/RU: See flashvm/stage3d.h. / См. flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_get_config(FVM_Context *context, unsigned int *count, int *alpha)
{
    if (!usable(context) || !count || !alpha || static_cast<void *>(count) == static_cast<void *>(alpha))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *count = context->stage3d_host.count;
    *alpha = context->stage3d_host.alpha;
    return FVM_OK;
}


/* EN/RU: Contract in flashvm/stage3d.h. / Договор в flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_lose(FVM_Context *context, unsigned int index)
{
    if (!usable(context) || index >= context->stage3d_host.count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_avm2::stage3d_host_lose(context, index);
}


/* EN: Accept zero or a per-device budget inside both host caps.
 * RU: Допустить ноль или бюджет устройства в обоих пределах хоста. */
static bool reference_budget(FVM_Context *context, unsigned long bytes)
{
    return usable(context) && (!bytes || (bytes >= 96UL * 1024UL * 1024UL &&
        bytes <= FVM_GRAPHICS_DEVICE_MAX_BYTES && bytes <= fvm_avm2::byte_array_limit(context)));
}

/* EN/RU: Contract/Договор — flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_configure_extended_reference(FVM_Context *context, unsigned long byte_limit)
{
    if (!reference_budget(context, byte_limit))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->stage3d_host.extended_bytes = byte_limit;
    return FVM_OK;
}

/* EN/RU: Contract/Договор — flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_configure_standard_reference(FVM_Context *context, unsigned long byte_limit)
{
    if (!reference_budget(context, byte_limit))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->stage3d_host.standard_bytes = byte_limit;
    return FVM_OK;
}
