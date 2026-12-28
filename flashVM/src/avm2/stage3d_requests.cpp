/* Copyright (c) 2026 bhgv
 * EN: Enqueue admitted context requests without borrowing guest operands.
 * RU: Ставить запросы контекста без заимствования операндов гостя.
 */
#include "stage3d_requests.hpp"
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "flashvm/stage.h"

namespace fvm_avm2
{

/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result stage3d_request(FVM_Object &plane, bool constrained)
{
    return stage3d_enqueue_request(plane, constrained ? RequestConstrained : RequestBaseline);
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result stage3d_enqueue_request(FVM_Object &plane, Stage3DRequestKind kind)
{
    if (!stage3d_live(plane))
    {
        return raise_error(plane.owner, NativeIllegalOperationError, "Stage3D plane is retired", 2014);
    }
    PlaneRequests &queue = requests(plane);
    if (queue.count && (kind == RequestHardwareMatch || queue.profiles[queue.head] == RequestHardwareMatch))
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
        queue.profiles[(queue.head + queue.count) % PlanePendingLimit] = kind;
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


}
