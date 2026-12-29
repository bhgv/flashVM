/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 indexed color draw via the metered common C raster API.
 * RU: Индексированное AS3-рисование через общий C API с учётом работы.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "flashvm/graphics_buffer.h"
#include "flashvm/graphics_draw.h"

namespace fvm_avm2
{
namespace
{
/* EN: Charge the caller's existing execution budget without GC or reentry.
 * RU: Учесть существующий бюджет вызывающего без GC и повторного входа. */
FVM_Result charge(void *state, size_t units)
{
    FVM_ExecutionWorkScope &work = *static_cast<FVM_ExecutionWorkScope *>(state);
    while (units--)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result call_stage3d_draw(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values,
    FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    for (size_t i = 1; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], IntType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    if (lease->standard && !stage3d_standard_caller(context, lease))
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    FVM_GraphicsHandle token;
    FVM_Result result = stage3d_index_handle(context, lease, values[0], token);
    if (result != FVM_OK)
    {
        return result;
    }
    const double first = values.size() > 1 ? values[1].number : 0;
    const double triangles = values.size() > 2 ? values[2].number : -1;
    FVM_GraphicsBufferInfo info;
    info.struct_size = sizeof(info);
    result = fvm_graphics_buffer_info(lease->device, token, &info);
    if (result != FVM_OK)
    {
        return context3d_result(context, result);
    }
    if (first < 0 || first > static_cast<double>(info.elements) || triangles < -1)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    const size_t offset = static_cast<size_t>(first);
    const size_t count = triangles == -1 ? (info.elements - offset) / 3U :
        static_cast<size_t>(triangles);
    if (count && handle.indexed[ContextTargetNeedsClear].boolean)
    {
        return raise_error(context, NativeError, "Texture target requires clear before draw", 0);
    }
    return context3d_result(context, fvm_graphics_device_draw_triangles_counted(
        lease->device, token, offset, count, charge, &work));
}
}
