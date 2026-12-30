/* Copyright (c) 2026 bhgv
 * EN: Enqueue admitted context requests without borrowing guest operands.
 * RU: Ставить запросы контекста без заимствования операндов гостя.
 */
#include "stage3d_requests.hpp"
#include "host_bindings.hpp"
#include "stage.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../capi/graphics_device_internal.h"
#include "abc_ids.h"
#include "flashvm/stage.h"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result stage3d_request(FVM_Object &plane, bool constrained)
{
    return stage3d_enqueue_request(plane, constrained ? RequestConstrained : RequestBaseline,
        plane.owner->stage3d_host.renderer);
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result stage3d_enqueue_request(FVM_Object &plane, Stage3DRequestKind kind, int policy, bool hardware)
{
    if (!stage3d_live(plane))
    {
        return raise_error(plane.owner, NativeIllegalOperationError, "Stage3D plane is retired", 2014);
    }
    PlaneRequests &queue = requests(plane);
    if (queue.count && (hardware || queue.hardware[queue.head]))
    {
        return raise_error(plane.owner, NativeArgumentError, "Stage3D profile matching request is pending", 0);
    }
    if (queue.count >= PlanePendingLimit)
    {
        return raise_error(plane.owner, NativeRangeError, "Too many pending Stage3D requests", 0);
    }
    const FVM_Result result = fvm_stage_request_update(plane.owner);
    if (result == FVM_OK)
    {
        const unsigned int next = (queue.head + queue.count) % PlanePendingLimit;
        queue.profiles[next] = kind;
        queue.renderer[next] = policy;
        queue.hardware[next] = hardware;
        ++queue.count;
    }
    return result;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
void stage3d_clear_requests(FVM_Object &plane)
{
    PlaneRequests &queue = requests(plane);
    queue.head = 0;
    queue.count = 0;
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
    const int policy = device->renderer.policy;
    const bool hardware = lease->hardware_only;
    result = fvm_graphics_device_lose(device);
    if (result == FVM_OK)
    {
        context3d_dispose(*handle);
        /* EN: Collapse the lost generation's requests to a single recreate.
         * RU: Заменить запросы потерянного поколения одним пересозданием. */
        stage3d_clear_requests(*plane);
        PlaneRequests &queue = requests(*plane);
        queue.profiles[0] = kind;
        queue.renderer[0] = policy;
        queue.hardware[0] = hardware;
        queue.count = 1;
    }
    return result;
}

}
