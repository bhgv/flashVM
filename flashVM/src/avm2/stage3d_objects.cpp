/* Copyright (c) 2026 bhgv
 * [GC:] EN: Own host-admitted software Stage3D planes per presented movie. Native data
 * belongs to a managed Context3D, never to a generated code pointer.
 * RU: Владеть допущенными программными 3D-плоскостями фильма. Нативными данными
 * владеет управляемый Context3D, а не указатель сгенерированного кода.
 */
#include "stage3d_private.hpp"
#include "stage3d_requests.hpp"
#include "../capi/graphics_device_internal.h"
#include "stage.hpp"
#include "abc_ids.h"
#include "builtin_version.hpp"
#include "domain_resource.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "service_events.hpp"
#include "vector_value.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/connection/connections.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/stage.h"
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Release a CPU device once, including all its native buffers and surfaces.
 * RU: Удалить CPU-устройство ровно один раз вместе с буферами и поверхностями. */
void release_device(void *opaque)
{
    Stage3DDeviceLease *lease = static_cast<Stage3DDeviceLease *>(opaque);
    stage3d_atf_stop(*lease);
    fvm_graphics_device_destroy(lease->device);
    lease->device = 0;
    release_stage3d_lease(lease);
}


/* [GC:] EN: Get the Stage's stable plane or create, root and publish it.
 * RU: Получить постоянную плоскость Stage либо создать, удержать и опубликовать. */
FVM_Result plane_handle(FVM_Object &stage, unsigned int index, FVM_Value &out)
{
    if (FVM_Object *plane = load_object(&stage, Stage3DPlaneSlot + index))
    {
        out = object(plane);
        return FVM_OK;
    }
    const FVM_Result result = new_library_value(stage.owner, NativeStage3D, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(stage.owner, out.object);
    FVM_Object &plane = *out.object;
    PlaneRequests *queue = new (std::nothrow) PlaneRequests;
    if (!queue)
    {
        return FVM_OUT_OF_MEMORY;
    }
    queue->head = 0;
    queue->count = 0;
    plane.resource = queue;
    plane.release_resource = release_requests;
    plane.indexed[PlaneStage] = object(&stage);
    plane.indexed[PlaneContext] = object(0);
    plane.indexed[PlaneX] = number(0);
    plane.indexed[PlaneY] = number(0);
    fvm_value_boolean(&plane.indexed[PlaneVisible], true);
    plane.indexed[PlaneIndex] = number(index);
    stage.indexed[Stage3DPlaneSlot + index] = out;
    return FVM_OK;
}


/* [GC:] EN: Allocate one managed context and transfer the CPU device only
 * after all managed edges are installed. Failed creation leaves no live context.
 * RU: Выделить управляемый контекст и передать CPU-устройство после создания
 * всех управляемых связей. Отказ не оставляет живого контекста. */
FVM_Result create_context(FVM_Object &plane, Stage3DRequestKind kind)
{
    FVM_Context *context = plane.owner;
    const bool constrained = kind == RequestConstrained;
    const bool extended = kind == RequestExtended;
    const bool limited = kind == RequestStandardConstrained;
    const bool standard = limited || kind == RequestStandard;
    FVM_Object *old = load_object(&plane, PlaneContext);
    FVM_ObjectRootScope retained(context, old);
    if (constrained)
    {
        FVM_Object *stage = load_object(&plane, PlaneStage);
        for (unsigned int index = 0; index < context->stage3d_host.count; ++index)
        {
            FVM_Object *other = load_object(stage, Stage3DPlaneSlot + index);
            FVM_Object *handle = other && other != &plane ? load_object(other, PlaneContext) : 0;
            Stage3DDeviceLease *lease = handle ? context3d_live_lease(*handle) : 0;
            if (lease && lease->constrained)
            {
                return FVM_UNSUPPORTED;
            }
        }
    }
    FVM_Value value;
    FVM_Result result = new_library_value(context, NativeContext3D, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, value.object);
    value.object->indexed[ContextPlane] = object(&plane);
    value.object->indexed[ContextProfile] = number(kind);
    value.object->indexed[ContextProgram] = object(0);
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        value.object->indexed[ContextVertexFirst + slot] = object(0);
    }
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++slot)
    {
        value.object->indexed[ContextTextureFirst + slot] = object(0);
    }
    stage3d_drop_target(*value.object);
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = 0;
    result = fvm_graphics_device_config_init(&config);
    if (result == FVM_OK)
    {
        if (extended || standard)
        {
            config.byte_limit = standard ? context->stage3d_host.standard_bytes : context->stage3d_host.extended_bytes;
        }
        result = fvm_graphics_device_create_cpu(&config, &device);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    Stage3DDeviceLease *lease = new (std::nothrow) Stage3DDeviceLease;
    if (!lease)
    {
        fvm_graphics_device_destroy(device);
        return FVM_OUT_OF_MEMORY;
    }
    device->constrained_profile = constrained ? 1 : 0;
    device->standard_constrained = limited ? 1 : 0;
    lease->width = lease->height = 0;
    lease->samples = 1;
    lease->depth = lease->hidpi = lease->zoom = false;
    lease->constrained = constrained;
    lease->extended = extended;
    lease->standard = standard;
    lease->device = device;
    lease->atf = 0;
    lease->owners = 1;
    value.object->resource = lease;
    value.object->release_resource = release_device;
    plane.indexed[PlaneContext] = value;
    if (old)
    {
        context3d_dispose(*old);
    }
    return FVM_OK;
}
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
bool stage3d_class(GlobalNative id)
{
    return id == NativeStage3D || id == NativeContext3D ||
        id == NativeVertexBuffer3D || id == NativeIndexBuffer3D ||
        id == NativeTextureBase || id == NativeTexture || id == NativeCubeTexture || id == NativeRectangleTexture || id == NativeProgram3D;
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
bool stage3d_visible(FVM_Object &stage, FVM_Object *caller)
{
    FVM_Context *context = stage.owner;
    if (!caller)
    {
        return native_version_allowed(NativeStage3D, context->swf_info.version, context->avm2_api_profile);
    }
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(context->avm2_calling_movie);
    if (!movie)
    {
        movie = fvm_avm2_domain_plan(fvm_avm2_timeline_domain(caller));
    }
    return movie && native_version_allowed(NativeStage3D, movie->swf_version, movie->api_profile);
}


/* [GC:] EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_Result read_stage3ds(FVM_Object &stage, FVM_Object *caller, FVM_Value &out)
{
    FVM_Context *context = stage.owner;
    FVM_Object *document = stage_document(stage);
    if (!document)
    {
        return FVM_NOT_FOUND;
    }
    if (caller && caller != document &&
        !fvm_connections::same_origin(fvm_connections::origin(context, caller),
                                     fvm_connections::origin(context, document)))
    {
        return raise_error(context, NativeSecurityError, "Stage belongs to a different sandbox", 2121);
    }
    FVM_ObjectRootScope scene(context, &stage);
    FVM_Value list;
    const unsigned int count = context->stage3d_host.count;
    FVM_Result result = new_vector(context, VectorStage3DType, count, true, list);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, list.object);
    VectorValue *vector = vector_value(context, list);
    for (unsigned int index = 0; index < count && result == FVM_OK; ++index)
    {
        FVM_Value plane = vector->elements[index];
        result = plane_handle(stage, index, plane);
        if (result == FVM_OK)
        {
            vector->elements.set(index, plane);
        }
    }
    if (result == FVM_OK)
    {
        out = list;
    }
    return result;
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
bool stage3d_live(FVM_Object &plane)
{
    FVM_Object *stage = load_object(&plane, PlaneStage);
    const FVM_Value index = load_slot(&plane, PlaneIndex);
    return stage && stage_document(*stage) && index.type == FVM_VALUE_NUMBER &&
        index.number >= 0 && index.number < plane.owner->stage3d_host.count &&
        load_object(stage, Stage3DPlaneSlot + static_cast<unsigned int>(index.number)) == &plane;
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
void release_stage3d_lease(Stage3DDeviceLease *lease)
{
    if (--lease->owners == 0)
    {
        delete lease;
    }
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
Stage3DDeviceLease *context3d_live_lease(FVM_Object &handle)
{
    FVM_Object *plane = load_object(&handle, ContextPlane);
    return plane && stage3d_live(*plane) && load_object(plane, PlaneContext) == &handle ?
        static_cast<Stage3DDeviceLease *>(handle.resource) : 0;
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_GraphicsDevice *context3d_live(FVM_Object &handle)
{
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    return lease ? lease->device : 0;
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
void context3d_dispose(FVM_Object &handle)
{
    FVM_Object *plane = load_object(&handle, ContextPlane);
    if (plane && load_object(plane, PlaneContext) == &handle)
    {
        plane->indexed[PlaneContext] = object(0);
    }
    /* [GC:] EN: Drop the selected wrapper before destroying its device.
     * RU: Снять ссылку на выбранную обёртку до удаления устройства. */
    stage3d_atf_drop_roots(handle);
    stage3d_drop_target(handle);
    handle.indexed[ContextProgram] = object(0);
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        handle.indexed[ContextVertexFirst + slot] = object(0);
    }
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS; ++slot)
    {
        handle.indexed[ContextTextureFirst + slot] = object(0);
    }
    if (handle.resource)
    {
        release_device(handle.resource);
        handle.resource = 0;
        handle.release_resource = 0;
    }
}


/* EN: Borrow one live queued plane, without touching its pending count.
 * RU: Заимствовать живой ожидающий слой, не изменяя число запросов. */
static FVM_Object *pending_plane(FVM_Object &stage, unsigned int index)
{
    FVM_Object *plane = load_object(&stage, Stage3DPlaneSlot + index);
    return plane && stage3d_live(*plane) && requests(*plane).count > 0 ? plane : 0;
}


/* [GC:] EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_Result stage3d_render_event(FVM_Object &stage)
{
    FVM_Stage3DHostState &host = stage.owner->stage3d_host;
    unsigned int index = host.next;
    FVM_Object *plane = 0;
    for (unsigned int offset = 0; offset < host.count; ++offset)
    {
        index = (host.next + offset) % host.count;
        plane = pending_plane(stage, index);
        if (plane)
        {
            break;
        }
    }
    if (!plane)
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope retained(stage.owner, plane);
    /* EN: Consume one request before callbacks and rotate to the next slot.
     * RU: Поглотить один запрос до callback, затем перейти к следующему слою. */
    PlaneRequests &queue = requests(*plane);
    const Stage3DRequestKind kind = queue.profiles[queue.head];
    const bool constrained = kind == RequestConstrained;
    queue.head = (queue.head + 1U) % PlanePendingLimit;
    --queue.count;
    host.next = (index + 1U) % host.count;
    for (unsigned int slot = 0; slot < host.count; ++slot)
    {
        if (pending_plane(stage, slot))
        {
            const FVM_Result update = fvm_stage_request_update(stage.owner);
            if (update != FVM_OK)
            {
                return update;
            }
            break;
        }
    }
    FVM_Object *handle = load_object(plane, PlaneContext);
    Stage3DDeviceLease *lease = handle ? context3d_live_lease(*handle) : 0;
    const bool extended = kind == RequestExtended;
    const bool limited = kind == RequestStandardConstrained;
    const bool standard = limited || kind == RequestStandard;
    const unsigned long budget = standard ? host.standard_bytes : (extended ? host.extended_bytes : 0);
    /* EN: FP17 declares the name. No provider implements the required AGAL3 features.
     * RU: В FP17 имя объявлено. Провайдера с нужными возможностями AGAL3 пока нет. */
    const bool unavailable = kind == RequestHardwareMatch || kind == RequestStandardExtended ||
        ((extended || standard) && !budget);
    FVM_Result result = unavailable ? FVM_UNSUPPORTED :
        (lease && lease->constrained == constrained && lease->extended == extended &&
         lease->standard == standard && lease->device->standard_constrained == limited &&
         (!budget || lease->device->config.byte_limit == budget) ? FVM_OK : create_context(*plane, kind));
    if (result == FVM_OK)
    {
        return service_event(*plane, NativeEvent, "context3DCreate");
    }
    FVM_Value reason;
    result = fvm_value_string(&reason, kind == RequestHardwareMatch ? "No matching hardware Stage3D profile" :
        kind == RequestExtended ? "The extended Stage3D profile is unavailable" :
        kind == RequestStandardExtended ? "The standardExtended Stage3D profile is unavailable" :
        limited ? "The standardConstrained Stage3D profile is unavailable" :
        kind == RequestStandard ? "The standard Stage3D profile is unavailable" :
        "Unable to initialize the FlashVM software graphics context");
    return result == FVM_OK ? service_event(*plane, NativeErrorEvent, "error", &reason) : result;
}


/* [GC:] EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
void retire_stage3d_from(FVM_Context *context, unsigned int first)
{
    FVM_Object *stage = 0;
    if (main_stage(context, false, stage) == FVM_OK && stage)
    {
        for (unsigned int index = first; index < context->stage3d_host.count; ++index)
        {
            if (FVM_Object *plane = load_object(stage, Stage3DPlaneSlot + index))
            {
                stage3d_clear_requests(*plane);
                if (FVM_Object *handle = load_object(plane, PlaneContext))
                {
                    context3d_dispose(*handle);
                }
                stage->indexed.erase(Stage3DPlaneSlot + index);
            }
        }
    }
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
void retire_stage3d(FVM_Context *context)
{
    retire_stage3d_from(context, 0);
    context->stage3d_host.next = 0;
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_GraphicsDevice *stage3d_device(FVM_Context *context, unsigned int index)
{
    FVM_Object *stage = 0;
    if (index >= context->stage3d_host.count || main_stage(context, false, stage) != FVM_OK || !stage)
    {
        return 0;
    }
    FVM_Object *plane = load_object(stage, Stage3DPlaneSlot + index);
    FVM_Object *handle = plane ? load_object(plane, PlaneContext) : 0;
    return handle ? context3d_live(*handle) : 0;
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
bool stage3d_placement(FVM_Context *context, unsigned int index, double &x, double &y, bool &visible,
    double &width, double &height)
{
    FVM_Object *stage = 0;
    if (index >= context->stage3d_host.count || main_stage(context, false, stage) != FVM_OK || !stage)
    {
        return false;
    }
    FVM_Object *plane = load_object(stage, Stage3DPlaneSlot + index);
    if (!plane || !stage3d_live(*plane))
    {
        return false;
    }
    FVM_Object *handle = load_object(plane, PlaneContext);
    const Stage3DDeviceLease *lease = handle ? context3d_live_lease(*handle) : 0;
    if (lease && lease->width)
    {
        width = lease->width;
        height = lease->height;
    }
    x = load_slot(plane, PlaneX).number;
    y = load_slot(plane, PlaneY).number;
    visible = load_slot(plane, PlaneVisible).boolean;
    return true;
}

/* [GC:] EN: Retire a single native device after the host reports loss.
 * The current plane and context remain rooted until the lease is dropped.
 * RU: Удалить отдельное устройство после сообщения хоста о потере.
 * Плоскость и контекст удерживаются до удаления записи владения. */
FVM_Result stage3d_host_lose(FVM_Context *context, unsigned int index)
{
    if (!context || index >= context->stage3d_host.count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *stage = 0;
    FVM_Result result = main_stage(context, false, stage);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *plane = stage ? load_object(stage, Stage3DPlaneSlot + index) : 0;
    FVM_Object *handle = plane ? load_object(plane, PlaneContext) : 0;
    FVM_GraphicsDevice *device = handle ? context3d_live(*handle) : 0;
    if (!device)
    {
        return FVM_NOT_FOUND;
    }
    FVM_ObjectRootScope retained_plane(context, plane);
    FVM_ObjectRootScope retained_handle(context, handle);
    result = fvm_stage_request_update(context);
    if (result != FVM_OK)
    {
        return result;
    }
    const Stage3DDeviceLease *lease = context3d_live_lease(*handle);
    const Stage3DRequestKind kind = device->standard_constrained ? RequestStandardConstrained :
        lease->standard ? RequestStandard : lease->extended ? RequestExtended :
        (lease->constrained ? RequestConstrained : RequestBaseline);
    result = fvm_graphics_device_lose(device);
    if (result == FVM_OK)
    {
        context3d_dispose(*handle);
        /* EN: Collapse the lost generation's requests to a single recreate.
         * RU: Заменить запросы потерянного поколения одним пересозданием. */
        stage3d_clear_requests(*plane);
        PlaneRequests &queue = requests(*plane);
        queue.profiles[0] = kind;
        queue.count = 1;
    }
    return result;
}

}
