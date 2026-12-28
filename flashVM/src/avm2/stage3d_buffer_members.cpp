/* Copyright (c) 2026 bhgv
 * EN: Version-specific geometry method argument counts.
 * RU: Число аргументов методов геометрии по версии вызывающего.
 */
#include "stage3d_private.hpp"
#include "caller_api_level.hpp"
#include "abc_ids.h"
#include "core_members.hpp"

namespace fvm_avm2
{

/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
size_t stage3d_buffer_arity(GlobalNative id, const FVM_Value &name, FVM_Context *context)
{
    if (id == NativeContext3D)
    {
        if (core_name(name, "setVertexBufferAt"))
        {
            return 4;
        }
        if (core_name(name, "createVertexBuffer"))
        {
            return caller_api_at_least(context, FVM_AVM2_API_FP12) ? 3U : 2U;
        }
        if (core_name(name, "createIndexBuffer"))
        {
            return caller_api_at_least(context, FVM_AVM2_API_FP12) ? 2U : 1U;
        }
    }
    if (id == NativeVertexBuffer3D || id == NativeIndexBuffer3D)
    {
        if (core_name(name, "uploadFromVector"))
        {
            return 3;
        }
        if (core_name(name, "uploadFromByteArray"))
        {
            return 4;
        }
        if (core_name(name, "dispose"))
        {
            return 0;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
size_t stage3d_buffer_minimum(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeContext3D)
    {
        if (core_name(name, "setVertexBufferAt") || core_name(name, "createVertexBuffer"))
        {
            return 2U;
        }
        if (core_name(name, "createIndexBuffer"))
        {
            return 1U;
        }
    }
    return stage3d_buffer_arity(id, name, 0);
}


}
