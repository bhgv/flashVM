/* Copyright (c) 2026 bhgv
 * EN: Versioned Stage3D profile constants and bounds of constrained presentation.
 * RU: Константы профилей Stage3D по версиям и границы ограниченного вывода.
 */
#include "stage3d_private.hpp"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "../capi/graphics_device_internal.h"
#include "../standard/stage_avm1.hpp"

namespace fvm_avm2
{
/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
bool stage3d_standard_caller(FVM_Context *context, const Stage3DDeviceLease *lease)
{
    return lease && lease->standard && lease->device && caller_api_at_least(context,
        lease->device->standard_constrained ? FVM_AVM2_API_FP16 : FVM_AVM2_API_FP14);
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
bool stage3d_full_standard_caller(FVM_Context *context, const Stage3DDeviceLease *lease)
{
    return stage3d_standard_caller(context, lease) && !lease->device->standard_constrained;
}



/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_profile(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (!caller_api_at_least(context, FVM_AVM2_API_FP11_4))
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(name, "BASELINE"))
    {
        return fvm_value_string(&out, "baseline");
    }
    if (core_name(name, "BASELINE_CONSTRAINED"))
    {
        return fvm_value_string(&out, "baselineConstrained");
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP11_8) && core_name(name, "BASELINE_EXTENDED"))
    {
        return fvm_value_string(&out, "baselineExtended");
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP17) && core_name(name, "STANDARD_EXTENDED"))
    {
        return fvm_value_string(&out, "standardExtended");
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP16) && core_name(name, "STANDARD_CONSTRAINED"))
    {
        return fvm_value_string(&out, "standardConstrained");
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP14) && core_name(name, "STANDARD"))
    {
        return fvm_value_string(&out, "standard");
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
bool stage3d_versioned_constant_class(GlobalNative id)
{
    return id == NativeContext3DProfile || id == NativeContext3DBufferUsage || stage3d_sampler_class(id);
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_versioned_constant(FVM_Context *context, GlobalNative id,
    const FVM_Value &name, FVM_Value &out)
{
    if (id == NativeContext3DProfile)
    {
        return read_stage3d_profile(context, name, out);
    }
    if (stage3d_sampler_class(id))
    {
        return read_stage3d_sampler_constant(context, id, name, out);
    }
    if (id == NativeContext3DBufferUsage && caller_api_at_least(context, FVM_AVM2_API_FP12))
    {
        if (core_name(name, "STATIC_DRAW"))
        {
            return fvm_value_string(&out, "staticDraw");
        }
        if (core_name(name, "DYNAMIC_DRAW"))
        {
            return fvm_value_string(&out, "dynamicDraw");
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_vertex_format(const FVM_Value &name, FVM_Value &out)
{
    const char *names[] = {"FLOAT_1", "FLOAT_2", "FLOAT_3", "FLOAT_4", "BYTES_4"};
    const char *values[] = {"float1", "float2", "float3", "float4", "bytes4"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        if (core_name(name, names[i]))
        {
            return fvm_value_string(&out, values[i]);
        }
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
bool stage3d_decode_profile(FVM_Context *context, const FVM_Value &name, Stage3DRequestKind &kind)
{
    if (core_name(name, "baseline"))
    {
        kind = RequestBaseline;
        return true;
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP11_4) && core_name(name, "baselineConstrained"))
    {
        kind = RequestConstrained;
        return true;
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP11_8) && core_name(name, "baselineExtended"))
    {
        kind = RequestExtended;
        return true;
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP17) && core_name(name, "standardExtended"))
    {
        kind = RequestStandardExtended;
        return true;
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP16) && core_name(name, "standardConstrained"))
    {
        kind = RequestStandardConstrained;
        return true;
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP14) && core_name(name, "standard"))
    {
        kind = RequestStandard;
        return true;
    }
    return false;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
bool stage3d_fits(FVM_Object &plane, double x, double y, unsigned int width, unsigned int height)
{
    const double stage_width = fvm_stage_logical_extent(plane.owner, true);
    const double stage_height = fvm_stage_logical_extent(plane.owner, false);
    /* EN: Ordered comparisons also reject NaN; never cast coordinates.
     * RU: Упорядоченные сравнения отвергают NaN; не приводить координаты. */
    return x >= 0 && y >= 0 && x + width <= stage_width && y + height <= stage_height;
}
}
