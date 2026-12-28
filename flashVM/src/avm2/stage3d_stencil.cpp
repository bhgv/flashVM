/* Copyright (c) 2026 bhgv
 * [GC:] EN: Historical Context3D stencil operations and rooted coercions.
 * RU: Исторические операции stencil Context3D и удерживаемые приведения.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "flashvm/graphics_stencil.h"

namespace fvm_avm2
{
namespace
{
const char *const StencilNames[] = {"KEEP", "ZERO", "SET", "INVERT", "INCREMENT_SATURATE",
    "DECREMENT_SATURATE", "INCREMENT_WRAP", "DECREMENT_WRAP"}; /* Constant names / Имена. */
const char *const StencilValues[] = {"keep", "zero", "set", "invert", "incrementSaturate",
    "decrementSaturate", "incrementWrap", "decrementWrap"}; /* Exact values / Значения. */


/* EN: Find an exact already-coerced action string, or negative.
 * RU: Найти точную приведённую строку операции либо отрицательное. */
int action_selector(const FVM_Value &value)
{
    for (size_t i = 0; i < sizeof(StencilValues) / sizeof(*StencilValues); ++i)
    {
        if (core_name(value, StencilValues[i]))
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}


/* [GC:] EN: Coerce explicit string arguments in order, use defaults for
 * omitted arguments; borrow the device only after all conversions/validation.
 * RU: Привести явные строки по порядку, подставить пропущенные defaults;
 * заимствовать устройство только после всех приведений и проверок. */
FVM_Result actions(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    int selectors[] = {FVM_GRAPHICS_CULL_FRONT_AND_BACK, FVM_GRAPHICS_COMPARE_ALWAYS,
        FVM_GRAPHICS_STENCIL_KEEP, FVM_GRAPHICS_STENCIL_KEEP, FVM_GRAPHICS_STENCIL_KEEP};
    for (size_t i = 0; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], StringType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    for (size_t i = 0; i < values.size(); ++i)
    {
        selectors[i] = i == 0 ? stage3d_face_selector(values[i]) :
            i == 1 ? stage3d_compare_selector(values[i]) : action_selector(values[i]);
        if (selectors[i] < 0)
        {
            return raise_error(context, NativeArgumentError, "Invalid stencil selector", 2008);
        }
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    return context3d_result(context, device ? fvm_graphics_device_set_stencil_actions(device,
        static_cast<FVM_GraphicsCull>(selectors[0]), static_cast<FVM_GraphicsCompare>(selectors[1]),
        static_cast<FVM_GraphicsStencilAction>(selectors[2]), static_cast<FVM_GraphicsStencilAction>(selectors[3]),
        static_cast<FVM_GraphicsStencilAction>(selectors[4])) : FVM_NOT_FOUND);
}


/* [GC:] EN: Coerce uint reference and optional masks before borrowing device.
 * RU: Привести uint reference и необязательные маски до заимствования. */
FVM_Result reference(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    unsigned int args[] = {0, FVM_GRAPHICS_STENCIL_MASK, FVM_GRAPHICS_STENCIL_MASK};
    for (size_t i = 0; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], UIntType);
        if (result != FVM_OK)
        {
            return result;
        }
        args[i] = static_cast<unsigned int>(values[i].number) & FVM_GRAPHICS_STENCIL_MASK;
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    return context3d_result(context, device ? fvm_graphics_device_set_stencil_reference(device,
        args[0], args[1], args[2]) : FVM_NOT_FOUND);
}
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_stencil_action(const FVM_Value &name, FVM_Value &out)
{
    for (size_t i = 0; i < sizeof(StencilNames) / sizeof(*StencilNames); ++i)
    {
        if (core_name(name, StencilNames[i]))
        {
            return fvm_value_string(&out, StencilValues[i]);
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result call_stage3d_stencil(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values)
{
    return core_name(name, "setStencilActions") ? actions(handle, values) : reference(handle, values);
}
}
