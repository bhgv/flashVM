/* Copyright (c) 2026 bhgv
 * EN: Host policy and read-only access to live Stage3D devices outside guest execution.
 * RU: Политика и доступ хоста к устройствам Stage3D вне исполнения гостя.
 */
#include "flashvm/stage3d_renderer.h"
#include "graphics_device_internal.h"
#include "graphics_acceleration.h"
#include <cstring>
#include "../avm2/stage3d_private.hpp"
#include "../avm2/stage.hpp"
#include "../avm2/service_events.hpp"
#include "../avm2/loader_state.hpp"
#include "graphics_surface_pending.h"
#include <cfloat>
#include <new>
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
extern "C" FVM_Result fvm_stage3d_memory(FVM_Context *context, unsigned int index, FVM_GraphicsMemory *out)
{
    if (!usable(context) || index >= context->stage3d_host.count || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, index);
    return device ? fvm_graphics_device_memory(device, out) : FVM_NOT_FOUND;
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


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
bool fvm_avm2::stage3d_pixels(unsigned int logical, double density, double zoom,
                              unsigned int maximum, unsigned int &pixels)
{
    if (density > 1 && zoom > DBL_MAX / density)
    {
        return false;
    }
    const double factor = density * zoom;
    if (!logical || logical > maximum || !(factor > 0))
    {
        return false;
    }
    if (maximum < FVM_GRAPHICS_DEVICE_MAX_DIM && factor >= static_cast<double>(maximum) / logical)
    {
        pixels = maximum;
        return true;
    }
    if (factor >= (FVM_GRAPHICS_DEVICE_MAX_DIM + 0.5) / logical)
    {
        return false;
    }
    const unsigned int rounded = static_cast<unsigned int>(logical * factor + 0.5);
    pixels = rounded ? rounded : 1U;
    return pixels <= FVM_GRAPHICS_DEVICE_MAX_DIM;
}


namespace
{
/* EN: Reserve replacements for changed extents only. No callbacks or GC until
 * every old texture binding and every pending allocation has been resolved.
 * RU: Резервировать только изменённые размеры. До разрешения всех привязок
 * и подготовленных буферов не вызываются пользовательские функции и GC. */
FVM_Result resize_planes(FVM_Object &stage, double density, double zoom)
{
    using namespace fvm_avm2;
    FVM_PendingSurface pending[FVM_STAGE3D_MAX_PLANES];
    FVM_Object *handles[FVM_STAGE3D_MAX_PLANES];
    unsigned int count = 0;
    FVM_Result result = FVM_OK;
    for (unsigned int i = 0; i < stage.owner->stage3d_host.count; ++i)
    {
        FVM_Object *plane = load_object(&stage, Stage3DPlaneSlot + i);
        FVM_Object *handle = plane ? load_object(plane, PlaneContext) : 0;
        Stage3DDeviceLease *lease = handle ? context3d_live_lease(*handle) : 0;
        if (!lease || !lease->width || (!lease->hidpi && !lease->zoom))
        {
            continue;
        }
        const double scale = lease->hidpi ? density : 1;
        const double factor = lease->zoom ? zoom : 1;
        unsigned int width, height;
        if (!stage3d_pixels(lease->width, scale, factor, lease->max_width, width) ||
            !stage3d_pixels(lease->height, scale, factor, lease->max_height, height))
        {
            result = FVM_INVALID_ARGUMENT;
            break;
        }
        FVM_GraphicsDeviceInfo info;
        info.struct_size = sizeof(info);
        result = fvm_graphics_device_info(lease->device, &info);
        if (result != FVM_OK)
        {
            break;
        }
        if (info.width == width && info.height == height)
        {
            continue;
        }
        result = fvm_graphics_surface_prepare(lease->device, width, height,
            lease->samples, lease->depth ? 1 : 0, pending + count);
        if (result != FVM_OK)
        {
            break;
        }
        handles[count++] = handle;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        if (result == FVM_OK)
        {
            fvm_graphics_surface_commit(pending + i);
            stage3d_drop_target(*handles[i]);
        }
        else
        {
            fvm_graphics_surface_cancel(pending + i);
        }
    }
    return result;
}
}


/* [GC:] EN/RU: Contract/Договор — flashvm/stage.h. */
extern "C" FVM_Result fvm_stage_set_display_scale(FVM_Context *context, double density, double zoom)
{
    using namespace fvm_avm2;
    if (!usable(context) || !(density > 0 && density <= DBL_MAX && zoom > 0 && zoom <= DBL_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Stage3DHostState &host = context->stage3d_host;
    const bool notify = host.zoom != zoom;
    if (!notify && host.density == density)
    {
        return FVM_OK;
    }
    try
    {
        FVM_Object *stage = 0;
        FVM_Result result = context->swf_root ? main_stage(context, false, stage) : FVM_OK;
        if (result == FVM_OK && stage)
        {
            result = resize_planes(*stage, density, zoom);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        host.density = density;
        host.zoom = zoom;
        result = fvm_stage_request_update(context);
        return result == FVM_OK && notify && stage ?
            service_event(*stage, NativeEvent, "browserZoomChange") : result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: Contract/Договор — stage3d_renderer.h. */
extern "C" FVM_Result fvm_stage3d_set_renderer(FVM_Context *context, int policy)
{
    if (!usable(context) || (policy != FVM_STAGE3D_AUTO && policy != FVM_STAGE3D_CPU &&
        policy != FVM_STAGE3D_ALLOW_SOFTWARE_GL && policy != FVM_STAGE3D_GLES3))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->stage3d_host.renderer != policy)
    {
        context->stage3d_host.release_preview_rgba();
        context->stage3d_host.renderer = policy;
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — stage3d_renderer.h. */
extern "C" FVM_Result fvm_stage3d_renderer_info(FVM_Context *context, unsigned int index,
    FVM_Stage3DRendererInfo *out)
{
    if (!usable(context) || index >= context->stage3d_host.count || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GraphicsDevice *device = fvm_avm2::stage3d_device(context, index);
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    *out = device->renderer;
    return FVM_OK;
}

/* EN/RU: Contract/Договор — stage3d_renderer.h. */
extern "C" FVM_Result fvm_stage3d_probe_renderer(int policy, FVM_Stage3DRendererInfo *out)
{
    if (!out || out->struct_size != sizeof(*out) || policy < FVM_STAGE3D_AUTO || policy > FVM_STAGE3D_GLES3)
        return FVM_INVALID_ARGUMENT;
    FVM_GraphicsDevice probe;
    std::memset(&probe, 0, sizeof(probe));
    fvm_graphics_accelerate(&probe, policy);
    *out = probe.renderer;
    fvm_graphics_accelerator_drop(&probe);
    return FVM_OK;
}

/* EN/RU: Contract/Договор — stage3d_renderer.h. */
extern "C" FVM_Result fvm_stage3d_get_renderer(FVM_Context *context, int *policy)
{
    if (!usable(context) || !policy)
        return FVM_INVALID_ARGUMENT;
    *policy = context->stage3d_host.renderer;
    return FVM_OK;
}

/* EN/RU: Contract/Договор — stage3d_renderer.h. */
extern "C" FVM_Result fvm_stage3d_switch_renderer(FVM_Context *context, unsigned int index, int policy)
{
    using namespace fvm_avm2;
    if (!usable(context) || index >= context->stage3d_host.count ||
        policy < FVM_STAGE3D_AUTO || policy > FVM_STAGE3D_GLES3)
        return FVM_INVALID_ARGUMENT;
    FVM_Object *stage = 0;
    FVM_Result result = main_stage(context, false, stage);
    if (result != FVM_OK)
        return result;
    FVM_Object *plane = stage ? load_object(stage, Stage3DPlaneSlot + index) : 0;
    FVM_Object *handle = plane ? load_object(plane, PlaneContext) : 0;
    Stage3DDeviceLease *lease = handle ? context3d_live_lease(*handle) : 0;
    if (!lease)
        return FVM_NOT_FOUND;
    if ((lease->extended && policy != FVM_STAGE3D_CPU) ||
        (lease->standard && policy != FVM_STAGE3D_CPU && policy != FVM_STAGE3D_ALLOW_SOFTWARE_GL))
    {
        return FVM_UNSUPPORTED;
    }
    if (lease->hardware_only && policy != FVM_STAGE3D_GLES3)
        return FVM_UNSUPPORTED;
    return fvm_graphics_accelerator_switch(lease->device, policy);
}


/* EN/RU: Contract/Договор — stage3d_renderer.h. */
extern "C" FVM_Result fvm_stage3d_mesh_renderer_info(FVM_Context *context, FVM_Stage3DRendererInfo *out)
{
    if (!usable(context) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_GraphicsDevice *device = context->stage3d_host.mesh;
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    *out = device->renderer;
    return FVM_OK;
}
