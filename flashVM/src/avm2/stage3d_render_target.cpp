/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rooted AS3 texture target selection, shared C scope and clear gate.
 * RU: Выбор удерживаемой AS3-цели, общая C-область и проверка первой очистки.
 */
#include "stage3d_private.hpp"
#include "byte_array.hpp"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/graphics_target.h"
#include "../capi/graphics_target_private.h"
#include "flashvm/graphics_multisample.h"

namespace fvm_avm2
{


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
void stage3d_drop_target(FVM_Object &handle)
{
    for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS; ++slot)
    {
        handle.indexed[ContextRenderTarget + slot] = fvm_movieclip_storage::object(0);
    }
    fvm_value_boolean(&handle.indexed[ContextTargetNeedsClear], false);
    fvm_value_boolean(&handle.indexed[ContextRelaxedTarget], false);
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
bool stage3d_target_needs_clear(FVM_Object &handle)
{
    return handle.indexed[ContextTargetNeedsClear].boolean &&
        (!handle.indexed[ContextRelaxedTarget].boolean ||
            !caller_api_at_least(handle.owner, FVM_AVM2_API_FP15));
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result call_stage3d_target(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    if (core_name(name, "setRenderToBackBuffer"))
    {
        FVM_GraphicsDevice *device = context3d_live(handle);
        const FVM_Result result = device ? fvm_graphics_device_set_render_back(device) : FVM_NOT_FOUND;
        if (result == FVM_OK)
        {
            stage3d_drop_target(handle);
        }
        return context3d_result(context, result);
    }
    /* EN: Coercion may re-enter AS3. Resolve the lease and root only after
     * all optional numeric/Boolean arguments have been converted.
     * RU: Приведение может повторно войти в AS3. Разрешить lease после
     * приведения необязательных чисел и Boolean. */
    for (size_t arg = 1; arg < values.size(); ++arg)
    {
        const FVM_Result result = coerce(context, values[arg], arg == 1 ? BooleanType : IntType);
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
    const double output = values.size() > 4 ? values[4].number : 0;
    if (output < 0 || output >= FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS ||
        (output && !stage3d_full_standard_caller(context, lease)))
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    const unsigned int slot = static_cast<unsigned int>(output);
    const bool relaxed = caller_api_at_least(context, FVM_AVM2_API_FP15);
    const bool compatible = relaxed && handle.indexed[ContextRelaxedTarget].boolean;
    const double anti_alias = values.size() > 2 ? values[2].number : 0;
    if ((anti_alias != 0 && anti_alias != 2 && anti_alias != 4 && anti_alias != 8) ||
        (values.size() > 3 && (values[3].number < 0 || values[3].number > 5)))
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    const unsigned int samples = anti_alias == 0 ? FVM_GRAPHICS_REFERENCE_SAMPLE_1 :
        static_cast<unsigned int>(anti_alias);
    const bool depth = values.size() > 1 && values[1].boolean;
    const unsigned int face = values.size() > 3 ? static_cast<unsigned int>(values[3].number) : 0U;
    FVM_GraphicsHandle token;
    FVM_Result result = stage3d_texture_handle(context, lease, values[0], token);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_GraphicsTextureLevel layout;
    layout.struct_size = sizeof(layout);
    result = fvm_graphics_texture_level(lease->device, token, face, 0, &layout);
    if (result == FVM_OK)
    {
        /* EN: D24S8 always uses four bytes, including for half-float targets.
         * RU: Для D24S8 всегда четыре байта, включая цели RGBA16F. */
        const size_t depth_bytes = depth && !slot ? static_cast<size_t>(layout.width) * layout.height * 4U : 0U;
        const size_t bytes = samples * (depth_bytes +
            (samples > FVM_GRAPHICS_REFERENCE_SAMPLE_1 ? layout.bytes : 0U));
        result = charge_byte_array(work, bytes);
    }
    if (result == FVM_OK)
    {
        result = slot ? fvm_graphics_target_attach_color(lease->device, slot, token, face, samples, depth ? 1 : 0) :
            fvm_graphics_target_select(lease->device, token, face, samples, depth ? 1 : 0, compatible ? 1 : 0);
    }
    if (result == FVM_OK)
    {
        if (!slot)
        {
            stage3d_drop_target(handle);
        }
        fvm_value_boolean(&handle.indexed[ContextRelaxedTarget], slot ? compatible : relaxed);
        handle.indexed[ContextRenderTarget + slot] = values[0];
        fvm_value_boolean(&handle.indexed[ContextTargetNeedsClear], true);
    }
    return context3d_result(context, result);
}
}
