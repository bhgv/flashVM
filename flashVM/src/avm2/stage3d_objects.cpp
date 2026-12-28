/* Copyright (c) 2026 bhgv
 * [GC:] EN: Own one software Stage3D plane per presented movie. Native data
 * belongs to a managed Context3D, never to a generated code pointer.
 * RU: Владеть одной программной 3D-плоскостью на фильм. Нативными данными
 * владеет управляемый Context3D, а не указатель сгенерированного кода.
 */
#include "stage3d_private.hpp"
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
    fvm_graphics_device_destroy(lease->device);
    lease->device = 0;
    release_stage3d_lease(lease);
}


/* [GC:] EN: Get the Stage's stable plane or create, root and publish it.
 * RU: Получить постоянную плоскость Stage либо создать, удержать и опубликовать. */
FVM_Result plane_handle(FVM_Object &stage, FVM_Value &out)
{
    if (FVM_Object *plane = load_object(&stage, Stage3DPlaneSlot))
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
    plane.indexed[PlaneStage] = object(&stage);
    plane.indexed[PlaneContext] = object(0);
    plane.indexed[PlanePending] = number(0);
    plane.indexed[PlaneX] = number(0);
    plane.indexed[PlaneY] = number(0);
    fvm_value_boolean(&plane.indexed[PlaneVisible], true);
    stage.indexed[Stage3DPlaneSlot] = out;
    return FVM_OK;
}


/* [GC:] EN: Allocate one managed context and transfer the CPU device only
 * after all managed edges are installed. Failed creation leaves no live context.
 * RU: Выделить управляемый контекст и передать CPU-устройство после создания
 * всех управляемых связей. Отказ не оставляет живого контекста. */
FVM_Result create_context(FVM_Object &plane)
{
    FVM_Context *context = plane.owner;
    FVM_Value value;
    FVM_Result result = new_library_value(context, NativeContext3D, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, value.object);
    value.object->indexed[ContextPlane] = object(&plane);
    value.object->indexed[ContextProgram] = object(0);
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        value.object->indexed[ContextVertexFirst + slot] = object(0);
    }
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_TEXTURE_SLOTS; ++slot)
    {
        value.object->indexed[ContextTextureFirst + slot] = object(0);
    }
    stage3d_drop_target(*value.object);
    FVM_GraphicsDeviceConfig config;
    FVM_GraphicsDevice *device = 0;
    result = fvm_graphics_device_config_init(&config);
    if (result == FVM_OK)
    {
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
    lease->device = device;
    lease->owners = 1;
    value.object->resource = lease;
    value.object->release_resource = release_device;
    plane.indexed[PlaneContext] = value;
    return FVM_OK;
}
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
bool stage3d_class(GlobalNative id)
{
    return id == NativeStage3D || id == NativeContext3D ||
        id == NativeVertexBuffer3D || id == NativeIndexBuffer3D ||
        id == NativeTextureBase || id == NativeTexture || id == NativeCubeTexture || id == NativeProgram3D;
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
    FVM_Result result = new_vector(context, VectorStage3DType, 1, true, list);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(context, list.object);
    VectorValue *vector = vector_value(context, list);
    result = plane_handle(stage, vector->elements[0]);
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
    return stage && stage_document(*stage) && load_object(stage, Stage3DPlaneSlot) == &plane;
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
    stage3d_drop_target(handle);
    handle.indexed[ContextProgram] = object(0);
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
    {
        handle.indexed[ContextVertexFirst + slot] = object(0);
    }
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_TEXTURE_SLOTS; ++slot)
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


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result stage3d_request(FVM_Object &plane)
{
    if (!stage3d_live(plane))
    {
        return raise_error(plane.owner, NativeIllegalOperationError, "Stage3D plane is retired", 2014);
    }
    const FVM_Value pending = load_slot(&plane, PlanePending);
    if (pending.number >= PlanePendingLimit)
    {
        return raise_error(plane.owner, NativeRangeError, "Too many pending Stage3D requests", 0);
    }
    const FVM_Result result = fvm_stage_request_update(plane.owner);
    if (result == FVM_OK)
    {
        plane.indexed[PlanePending] = number(pending.number + 1);
    }
    return result;
}


/* [GC:] EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_Result stage3d_render_event(FVM_Object &stage)
{
    FVM_Object *plane = load_object(&stage, Stage3DPlaneSlot);
    if (!plane || !stage3d_live(*plane) || load_slot(plane, PlanePending).number == 0)
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope retained(stage.owner, plane);
    /* EN: Consume exactly one request before callbacks and schedule the next
     * boundary when more remain. RU: Поглотить ровно один запрос до callback
     * и запланировать следующую границу при наличии остальных. */
    const double remaining = load_slot(plane, PlanePending).number - 1;
    plane->indexed[PlanePending] = number(remaining);
    if (remaining > 0)
    {
        const FVM_Result update = fvm_stage_request_update(stage.owner);
        if (update != FVM_OK)
        {
            return update;
        }
    }
    FVM_Result result = load_object(plane, PlaneContext) ? FVM_OK : create_context(*plane);
    if (result == FVM_OK)
    {
        return service_event(*plane, NativeEvent, "context3DCreate");
    }
    FVM_Value reason;
    result = fvm_value_string(&reason, "Unable to initialize the FlashVM software graphics context");
    return result == FVM_OK ? service_event(*plane, NativeErrorEvent, "error", &reason) : result;
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
void retire_stage3d(FVM_Context *context)
{
    FVM_Object *stage = 0;
    if (main_stage(context, false, stage) == FVM_OK && stage)
    {
        if (FVM_Object *plane = load_object(stage, Stage3DPlaneSlot))
        {
            plane->indexed[PlanePending] = number(0);
            if (FVM_Object *handle = load_object(plane, PlaneContext))
            {
                context3d_dispose(*handle);
            }
            stage->indexed.erase(Stage3DPlaneSlot);
        }
    }
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_GraphicsDevice *stage3d_device(FVM_Context *context, unsigned int index)
{
    FVM_Object *stage = 0;
    if (index || main_stage(context, false, stage) != FVM_OK || !stage)
    {
        return 0;
    }
    FVM_Object *plane = load_object(stage, Stage3DPlaneSlot);
    FVM_Object *handle = plane ? load_object(plane, PlaneContext) : 0;
    return handle ? context3d_live(*handle) : 0;
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
bool stage3d_placement(FVM_Context *context, double &x, double &y, bool &visible)
{
    FVM_Object *stage = 0;
    if (main_stage(context, false, stage) != FVM_OK || !stage)
    {
        return false;
    }
    FVM_Object *plane = load_object(stage, Stage3DPlaneSlot);
    if (!plane || !stage3d_live(*plane))
    {
        return false;
    }
    x = load_slot(plane, PlaneX).number;
    y = load_slot(plane, PlaneY).number;
    visible = load_slot(plane, PlaneVisible).boolean;
    return true;
}
}
