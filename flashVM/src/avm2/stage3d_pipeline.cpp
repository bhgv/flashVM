/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rooted argument conversions for the shared C pipeline edits.
 * RU: Приведение удерживаемых аргументов общих изменений pipeline C.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "flashvm/graphics_depth.h"
#include "flashvm/graphics_stencil.h"
#include "../standard/geometry_support.hpp"

namespace fvm_avm2
{
namespace
{
const char *const FaceNames[] = {"NONE", "FRONT", "BACK", "FRONT_AND_BACK"};
const char *const FaceValues[] = {"none", "front", "back", "frontAndBack"};


const char *const CompareNames[] = {"NEVER", "LESS", "EQUAL", "LESS_EQUAL",
    "GREATER", "NOT_EQUAL", "GREATER_EQUAL", "ALWAYS"};
const char *const CompareValues[] = {"never", "less", "equal", "lessEqual",
    "greater", "notEqual", "greaterEqual", "always"};


const char *const StencilNames[] = {"KEEP", "ZERO", "SET", "INVERT", "INCREMENT_SATURATE",
    "DECREMENT_SATURATE", "INCREMENT_WRAP", "DECREMENT_WRAP"};
const char *const StencilValues[] = {"keep", "zero", "set", "invert", "incrementSaturate",
    "decrementSaturate", "incrementWrap", "decrementWrap"};


/* [GC:] EN: Rooted arguments are coerced before borrowing the context device.
 * Omitted arguments use the historical Stage3D defaults.
 * RU: Удерживаемые аргументы приводятся до заимствования устройства.
 * Пропущенные аргументы используют исторические defaults Stage3D. */
FVM_Result set_stencil_actions(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    unsigned int selectors[] = {FVM_GRAPHICS_CULL_FRONT_AND_BACK, FVM_GRAPHICS_COMPARE_ALWAYS,
        FVM_GRAPHICS_STENCIL_KEEP, FVM_GRAPHICS_STENCIL_KEEP, FVM_GRAPHICS_STENCIL_KEEP};
    for (size_t i = 0; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], StringType);
        if (result != FVM_OK)
        {
            return result;
        }
        const char *const *names = i == 0 ? FaceValues : i == 1 ? CompareValues : StencilValues;
        const size_t count = i == 0 ? sizeof(FaceValues) / sizeof(*FaceValues) :
            i == 1 ? sizeof(CompareValues) / sizeof(*CompareValues) : sizeof(StencilValues) / sizeof(*StencilValues);
        size_t n = 0;
        while (n < count && !core_name(values[i], names[n]))
        {
            ++n;
        }
        if (n == count || (i == 0 && n == FVM_GRAPHICS_CULL_NONE))
        {
            return raise_error(context, NativeArgumentError, "Invalid stencil selector", 2008);
        }
        selectors[i] = static_cast<unsigned int>(n);
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    return context3d_result(context, device ? fvm_graphics_device_set_stencil_actions(device,
        static_cast<FVM_GraphicsCull>(selectors[0]), static_cast<FVM_GraphicsCompare>(selectors[1]),
        static_cast<FVM_GraphicsStencilAction>(selectors[2]), static_cast<FVM_GraphicsStencilAction>(selectors[3]),
        static_cast<FVM_GraphicsStencilAction>(selectors[4])) : FVM_NOT_FOUND);
}


/* [GC:] EN: Guest uint arguments select the low eight bits; native API is strict.
 * RU: Аргументы uint гостя выбирают младшие восемь бит; C API строгий. */
FVM_Result set_stencil_reference(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    unsigned int args[] = {0, 255, 255};
    for (size_t i = 0; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], UIntType);
        if (result != FVM_OK)
        {
            return result;
        }
        args[i] = static_cast<unsigned int>(values[i].number) & 255U;
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    return context3d_result(context, device ? fvm_graphics_device_set_stencil_reference(
        device, args[0], args[1], args[2]) : FVM_NOT_FOUND);
}


const char *const BlendNames[FVM_GRAPHICS_FACTOR_COUNT] = {"ZERO", "ONE", "SOURCE_COLOR",
    "ONE_MINUS_SOURCE_COLOR", "SOURCE_ALPHA", "ONE_MINUS_SOURCE_ALPHA", "DESTINATION_COLOR",
    "ONE_MINUS_DESTINATION_COLOR", "DESTINATION_ALPHA", "ONE_MINUS_DESTINATION_ALPHA"};
const char *const BlendValues[FVM_GRAPHICS_FACTOR_COUNT] = {"zero", "one", "sourceColor",
    "oneMinusSourceColor", "sourceAlpha", "oneMinusSourceAlpha", "destinationColor",
    "oneMinusDestinationColor", "destinationAlpha", "oneMinusDestinationAlpha"};


/* [GC:] EN: Coerce both rooted arguments before borrowing a live device.
 * RU: Привести оба удерживаемых аргумента до заимствования устройства. */
FVM_Result set_blend(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    unsigned int factors[2];
    for (unsigned int arg = 0; arg < 2; ++arg)
    {
        const FVM_Result result = coerce(context, values[arg], StringType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    for (unsigned int arg = 0; arg < 2; ++arg)
    {
        unsigned int i = 0;
        for (; i < FVM_GRAPHICS_FACTOR_COUNT && !core_name(values[arg], BlendValues[i]); ++i)
        {
        }
        if (i == FVM_GRAPHICS_FACTOR_COUNT)
        {
            return raise_error(context, NativeArgumentError, "Invalid Context3DBlendFactor", 2008);
        }
        factors[arg] = i;
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    return context3d_result(context, device ? fvm_graphics_device_set_blend_factors(device,
        static_cast<FVM_GraphicsBlendFactor>(factors[0]),
        static_cast<FVM_GraphicsBlendFactor>(factors[1])) : FVM_NOT_FOUND);
}


/* [GC:] EN: Convert depth mask and compare before borrowing a live device.
 * RU: Привести маску и сравнение до заимствования живого устройства. */
FVM_Result set_depth(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    FVM_Result result = coerce(context, values[0], BooleanType);
    if (result == FVM_OK)
    {
        result = coerce(context, values[1], StringType);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    for (unsigned int i = 0; i < sizeof(CompareValues) / sizeof(*CompareValues); ++i)
    {
        if (core_name(values[1], CompareValues[i]))
        {
            FVM_GraphicsDevice *device = context3d_live(handle);
            return context3d_result(context, device ? fvm_graphics_device_set_depth_state(device, 1,
                values[0].boolean ? 1 : 0, static_cast<FVM_GraphicsCompare>(i)) : FVM_NOT_FOUND);
        }
    }
    return raise_error(context, NativeArgumentError, "Invalid Context3DCompareMode", 2008);
}


/* [GC:] EN: Coerce before borrowing the device; assign only through C API.
 * RU: Привести до заимствования устройства; присваивать только C API. */
FVM_Result set_culling(FVM_Object &handle, FVM_Value &value)
{
    FVM_Context *context = handle.owner;
    FVM_Result result = coerce(context, value, StringType);
    if (result != FVM_OK)
    {
        return result;
    }
    for (unsigned int i = 0; i < sizeof(FaceValues) / sizeof(*FaceValues); ++i)
    {
        if (core_name(value, FaceValues[i]))
        {
            FVM_GraphicsDevice *device = context3d_live(handle);
            return context3d_result(context, device ?
                fvm_graphics_device_set_culling(device, static_cast<FVM_GraphicsCull>(i)) : FVM_NOT_FOUND);
        }
    }
    return raise_error(context, NativeArgumentError, "Invalid Context3DTriangleFace", 2008);
}


/* [GC:] EN: Copy boolean RGBA channels then publish one common state edit.
 * RU: Скопировать булевы RGBA и опубликовать одно общее изменение состояния. */
FVM_Result set_color_mask(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    unsigned int mask = 0;
    for (size_t i = 0; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], BooleanType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (values[i].boolean)
        {
            mask |= 1U << i;
        }
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    return context3d_result(context, device ? fvm_graphics_device_set_color_mask(device, mask) : FVM_NOT_FOUND);
}


/* [GC:] EN: Snapshot Rectangle fields before borrowing any native resource.
 * RU: Скопировать поля Rectangle до заимствования нативного ресурса. */
FVM_Result set_scissor(FVM_Object &handle, FVM_Value &value)
{
    FVM_Context *context = handle.owner;
    FVM_Result result = coerce(context, value, RectangleType);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool enabled = value.type == FVM_VALUE_OBJECT;
    double rect[4] = {0, 0, 0, 0};
    if (enabled)
    {
        const char *const fields[] = {"x", "y", "width", "height"};
        result = fvm_geometry_detail::numbers(context, value.object, fields, 4, rect);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    return context3d_result(context, device ? fvm_graphics_device_set_scissor_rect(
        device, enabled ? 1 : 0, rect[0], rect[1], rect[2], rect[3]) : FVM_NOT_FOUND);
}
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_depth_constant(GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeContext3DCompareMode)
    {
        for (size_t i = 0; i < sizeof(CompareNames) / sizeof(*CompareNames); ++i)
        {
            if (core_name(name, CompareNames[i]))
            {
                return fvm_value_string(&out, CompareValues[i]);
            }
        }
    }
    else if (id == NativeContext3DStencilAction)
    {
        for (size_t i = 0; i < sizeof(StencilNames) / sizeof(*StencilNames); ++i)
        {
            if (core_name(name, StencilNames[i]))
            {
                return fvm_value_string(&out, StencilValues[i]);
            }
        }
    }
    else
    {
        const char *const names[] = {"COLOR", "DEPTH", "STENCIL", "ALL"};
        const unsigned int masks[] = {1U, 2U, 4U, 7U};
        for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
        {
            if (core_name(name, names[i]))
            {
                fvm_value_number(&out, masks[i]);
                return FVM_OK;
            }
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_triangle_face(const FVM_Value &name, FVM_Value &out)
{
    for (size_t i = 0; i < sizeof(FaceNames) / sizeof(*FaceNames); ++i)
    {
        if (core_name(name, FaceNames[i]))
        {
            return fvm_value_string(&out, FaceValues[i]);
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_blend_factor(const FVM_Value &name, FVM_Value &out)
{
    for (size_t i = 0; i < FVM_GRAPHICS_FACTOR_COUNT; ++i)
    {
        if (core_name(name, BlendNames[i]))
        {
            return fvm_value_string(&out, BlendValues[i]);
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
size_t stage3d_pipeline_arity(GlobalNative id, const FVM_Value &name)
{
    if (id != NativeContext3D)
    {
        return FVM_AVM2_NO_METHOD;
    }
    if (core_name(name, "setStencilActions"))
    {
        return 5;
    }
    if (core_name(name, "setStencilReferenceValue"))
    {
        return 3;
    }
    if (core_name(name, "setDepthTest") || core_name(name, "setBlendFactors"))
    {
        return 2;
    }
    if (core_name(name, "setColorMask"))
    {
        return 4;
    }
    if (core_name(name, "setCulling") || core_name(name, "setScissorRectangle"))
    {
        return 1;
    }
    return FVM_AVM2_NO_METHOD;
}


/* EN/RU: Minimum arity for optional stencil arguments / минимальная арность. */
size_t stage3d_pipeline_minimum(GlobalNative id, const FVM_Value &name)
{
    return id == NativeContext3D && core_name(name, "setStencilActions") ? 0U :
        id == NativeContext3D && core_name(name, "setStencilReferenceValue") ? 1U :
        stage3d_pipeline_arity(id, name);
}


/* [GC:] EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result call_stage3d_pipeline(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values)
{
    if (core_name(name, "setStencilActions"))
    {
        return set_stencil_actions(handle, values);
    }
    if (core_name(name, "setStencilReferenceValue"))
    {
        return set_stencil_reference(handle, values);
    }
    if (core_name(name, "setBlendFactors"))
    {
        return set_blend(handle, values);
    }
    if (core_name(name, "setDepthTest"))
    {
        return set_depth(handle, values);
    }
    if (core_name(name, "setCulling"))
    {
        return set_culling(handle, values[0]);
    }
    if (core_name(name, "setColorMask"))
    {
        return set_color_mask(handle, values);
    }
    return set_scissor(handle, values[0]);
}
}
