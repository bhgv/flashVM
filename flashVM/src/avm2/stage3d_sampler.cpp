/* Copyright (c) 2026 bhgv
 * [GC:] EN: Historical Stage3D sampler constants and dynamic state bridge.
 * RU: Исторические константы семплера Stage3D и мост изменения состояния.
 */
#include "stage3d_private.hpp"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "flashvm/graphics_program.h"

namespace fvm_avm2
{
namespace
{


/* EN: One historical string constant and its first admitted API level.
 * RU: Одна историческая константа и первый допущенный уровень API. */
struct SamplerConstant
{
    GlobalNative id; /* Owner class / Класс-владелец. */
    const char *name; /* Static property / Статическое свойство. */
    const char *value; /* Exact case-sensitive value / Точное значение. */
    FVM_AVM2ApiProfile first; /* First Player API / Первый API Player. */
};


const SamplerConstant Constants[] = {
    {NativeContext3DWrapMode, "CLAMP", "clamp", FVM_AVM2_API_FP11_6},
    {NativeContext3DWrapMode, "REPEAT", "repeat", FVM_AVM2_API_FP11_6},
    {NativeContext3DWrapMode, "CLAMP_U_REPEAT_V", "clamp_u_repeat_v", FVM_AVM2_API_FP13},
    {NativeContext3DWrapMode, "REPEAT_U_CLAMP_V", "repeat_u_clamp_v", FVM_AVM2_API_FP13},
    {NativeContext3DTextureFilter, "NEAREST", "nearest", FVM_AVM2_API_FP11_6},
    {NativeContext3DTextureFilter, "LINEAR", "linear", FVM_AVM2_API_FP11_6},
    {NativeContext3DMipFilter, "MIPNONE", "mipnone", FVM_AVM2_API_FP11_6},
    {NativeContext3DMipFilter, "MIPNEAREST", "mipnearest", FVM_AVM2_API_FP11_6},
    {NativeContext3DMipFilter, "MIPLINEAR", "miplinear", FVM_AVM2_API_FP11_6}
}; /* EN/RU: Exact public strings / Точные публичные строки. */


/* EN: Decode the admitted wrap string without mutating the device.
 * RU: Распознать допущенную строку wrap без изменения устройства. */
bool decode_wrap(FVM_Context *context, const FVM_Value &value, FVM_GraphicsSamplerState &state)
{
    if (core_name(value, "clamp"))
    {
        return true;
    }
    if (core_name(value, "repeat"))
    {
        state.address_u = state.address_v = FVM_GRAPHICS_TEXTURE_REPEAT;
        return true;
    }
    if (caller_api_at_least(context, FVM_AVM2_API_FP13))
    {
        if (core_name(value, "clamp_u_repeat_v"))
        {
            state.address_v = FVM_GRAPHICS_TEXTURE_REPEAT;
            return true;
        }
        if (core_name(value, "repeat_u_clamp_v"))
        {
            state.address_u = FVM_GRAPHICS_TEXTURE_REPEAT;
            return true;
        }
    }
    return false;
}


/* EN: Decode baseline filter and mip modes with no fallback.
 * RU: Распознать базовый фильтр и mip без неявной подстановки. */
bool decode_filter(const FVM_Value &filter, const FVM_Value &mip, FVM_GraphicsSamplerState &state)
{
    if (core_name(filter, "linear"))
    {
        state.filter = FVM_GRAPHICS_TEXTURE_LINEAR;
    }
    else if (!core_name(filter, "nearest"))
    {
        return false;
    }
    if (core_name(mip, "mipnearest"))
    {
        state.mip = FVM_GRAPHICS_MIP_NEAREST;
    }
    else if (core_name(mip, "miplinear"))
    {
        state.mip = FVM_GRAPHICS_MIP_LINEAR;
    }
    else if (!core_name(mip, "mipnone"))
    {
        return false;
    }
    return true;
}
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
bool stage3d_sampler_class(GlobalNative id)
{
    return id >= NativeContext3DWrapMode && id <= NativeContext3DMipFilter;
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_sampler_constant(FVM_Context *context, GlobalNative id,
    const FVM_Value &name, FVM_Value &out)
{
    for (size_t i = 0; i < sizeof(Constants) / sizeof(*Constants); ++i)
    {
        const SamplerConstant &entry = Constants[i];
        if (id == entry.id && core_name(name, entry.name) && caller_api_at_least(context, entry.first))
        {
            return fvm_value_string(&out, entry.value);
        }
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result call_stage3d_sampler(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    for (size_t i = 0; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], i ? StringType : IntType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_GraphicsSamplerState state;
    fvm_graphics_sampler_init(&state);
    /* [GC:] EN: Coercion may have disposed the receiver. Resolve only now.
     * RU: Преобразование могло удалить receiver; разрешить только сейчас. */
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    const bool standard = stage3d_full_standard_caller(context, lease);
    const unsigned int slots = standard ? FVM_GRAPHICS_AGAL2_TEXTURE_SLOTS : FVM_GRAPHICS_TEXTURE_SLOTS;
    if (values[0].number < 0 || values[0].number >= slots ||
        !decode_wrap(context, values[1], state) || !decode_filter(values[2], values[3], state))
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    const unsigned int slot = static_cast<unsigned int>(values[0].number);
    return context3d_result(context, standard ? fvm_graphics_program_set_sampler_state2(lease->device, slot, &state) :
        fvm_graphics_program_set_sampler_state(lease->device, slot, &state));
}
}
