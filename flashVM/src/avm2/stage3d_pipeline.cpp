/* Copyright (c) 2026 bhgv
 * [GC:] EN: Rooted argument conversions for the shared C pipeline edits.
 * RU: Приведение удерживаемых аргументов общих изменений pipeline C.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../standard/geometry_support.hpp"

namespace fvm_avm2
{
namespace
{
const char *const FaceNames[] = {"NONE", "FRONT", "BACK", "FRONT_AND_BACK"};
const char *const FaceValues[] = {"none", "front", "back", "frontAndBack"};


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


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
size_t stage3d_pipeline_arity(GlobalNative id, const FVM_Value &name)
{
    if (id != NativeContext3D)
    {
        return FVM_AVM2_NO_METHOD;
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


/* [GC:] EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result call_stage3d_pipeline(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values)
{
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
