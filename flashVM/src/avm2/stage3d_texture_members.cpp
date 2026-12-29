/* Copyright (c) 2026 bhgv
 * EN: Fixed texture method metadata and historical baseline format constants.
 * RU: Метаданные методов текстур и исторические константы базового профиля.
 */
#include "stage3d_private.hpp"
#include "caller_api_level.hpp"
#include "abc_ids.h"
#include "core_members.hpp"

namespace fvm_avm2
{

/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_texture_format(FVM_Context *context, const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "BGRA"))
    {
        return fvm_value_string(&out, "bgra");
    }
    if (core_name(name, "COMPRESSED"))
    {
        return fvm_value_string(&out, "compressed");
    }
    if (core_name(name, "RGBA_HALF_FLOAT") && caller_api_at_least(context, FVM_AVM2_API_FP14))
    {
        return fvm_value_string(&out, "rgbaHalfFloat");
    }
    if (core_name(name, "COMPRESSED_ALPHA") && caller_api_at_least(context, FVM_AVM2_API_FP11_4))
    {
        return fvm_value_string(&out, "compressedAlpha");
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
size_t stage3d_texture_arity(GlobalNative id, const FVM_Value &name, FVM_Context *context)
{
    if (id == NativeContext3D)
    {
        if (core_name(name, "setTextureAt"))
        {
            return 2;
        }
        if (core_name(name, "setRenderToTexture"))
        {
            return caller_api_at_least(context, FVM_AVM2_API_FP14) ? 5 : 4;
        }
        if (core_name(name, "setRenderToBackBuffer"))
        {
            return 0;
        }
        if (core_name(name, "createTexture"))
        {
            return caller_api_at_least(context, FVM_AVM2_API_FP11_3) ? 5 : 4;
        }
        if (core_name(name, "createRectangleTexture"))
        {
            return caller_api_at_least(context, FVM_AVM2_API_FP11_8) ? 4 : FVM_AVM2_NO_METHOD;
        }
        if (core_name(name, "createCubeTexture"))
        {
            return caller_api_at_least(context, FVM_AVM2_API_FP11_3) ? 4 : 3;
        }
    }
    if (id == NativeRectangleTexture)
    {
        if (!caller_api_at_least(context, FVM_AVM2_API_FP11_8))
        {
            return FVM_AVM2_NO_METHOD;
        }
        if (core_name(name, "dispose"))
        {
            return 0;
        }
        if (core_name(name, "uploadFromBitmapData"))
        {
            return 1;
        }
        return core_name(name, "uploadFromByteArray") ? 2 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeTexture || id == NativeCubeTexture || id == NativeTextureBase)
    {
        if (core_name(name, "dispose"))
        {
            return 0;
        }
        if (id != NativeTextureBase)
        {
            if (core_name(name, "uploadCompressedTextureFromByteArray"))
            {
                return 3;
            }
            if (core_name(name, "uploadFromBitmapData"))
            {
                return id == NativeCubeTexture ? 3 : 2;
            }
            if (core_name(name, "uploadFromByteArray"))
            {
                return id == NativeCubeTexture ? 4 : 3;
            }
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
size_t stage3d_texture_minimum(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeContext3D && core_name(name, "setRenderToTexture"))
    {
        return 1;
    }
    if (id == NativeRectangleTexture)
    {
        return core_name(name, "dispose") ? 0 : core_name(name, "uploadFromBitmapData") ? 1 : 2;
    }
    if (id == NativeContext3D && core_name(name, "createRectangleTexture"))
    {
        return 4;
    }
    const size_t maximum = stage3d_texture_arity(id, name);
    return maximum == FVM_AVM2_NO_METHOD || id == NativeContext3D || maximum == 0 ?
        maximum : maximum - 1U;
}


}
