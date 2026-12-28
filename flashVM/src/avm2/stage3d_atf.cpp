/* Copyright (c) 2026 bhgv
 * [GC:] EN: Versioned ATF admission and upload from rooted guest ByteArray.
 * RU: Версионный допуск и загрузка ATF из удерживаемого гостевого ByteArray.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "caller_api_level.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "host_bindings.hpp"
#include "../core/runtime.hpp"
#include "flashvm/graphics_atf.h"
#include "../capi/graphics_atf_wire.h"
#include <algorithm>

namespace fvm_avm2
{


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result stage3d_upload_atf(FVM_Object &wrapper, FVM_Object &owner,
    Stage3DDeviceLease &lease, FVM_GraphicsHandle texture, const FVM_Value &source,
    size_t offset, bool async, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = owner.owner;
    FVM_GraphicsDevice *device = lease.device;
    if (stage3d_atf_pending(lease, texture))
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    const ByteArray *bytes = byte_array(context, source);
    if (!bytes)
    {
        return raise_error(context, NativeTypeError, "ATF upload requires ByteArray", 1034);
    }
    const size_t cap = byte_array_limit(context);
    Bytes snapshot;
    FVM_GraphicsAtfInfo info;
    info.struct_size = sizeof(info);
    FVM_Result captured = FVM_OK;
    bool bad_offset;
    {
        ByteArrayReadAccess access(*bytes);
        const Bytes &data = access.data();
        const size_t end = std::min(bytes->read_end, data.size());
        bad_offset = offset >= end;
        if (!bad_offset)
        {
            /* EN: Allow only v2 at FP11.8/SWF21 or later in the current
             * guest subset. The native parser additionally accepts v3, which
             * must stay behind the future SWF29 gate. Check under the same
             * read lock used to inspect and snapshot the declared prefix.
             * RU: В текущем гостевом подмножестве допустить v2 с FP11.8/SWF21.
             * Нативный парсер принимает также v3, который остаётся за будущим
             * допуском SWF29. Проверка под тем же lock, что разбор и снимок. */
            if (end - offset > FVM_ATF_MARKER_OFFSET &&
                data[offset + FVM_ATF_MARKER_OFFSET] == FVM_GRAPHICS_ATF_VERSION_MARKER &&
                (!caller_api_at_least(context, FVM_AVM2_API_FP11_8) ||
                    end - offset <= FVM_ATF_VERSION_OFFSET ||
                    data[offset + FVM_ATF_VERSION_OFFSET] != FVM_ATF_VERSION_2))
            {
                captured = FVM_UNSUPPORTED;
            }
            else
            {
                captured = fvm_graphics_atf_probe(data.begin() + offset, end - offset, &info);
                if (captured == FVM_OK)
                {
                    captured = snapshot_byte_range(access, work, offset, info.encoded_bytes, cap, snapshot);
                }
            }
        }
    }
    if (bad_offset)
    {
        return raise_error(context, NativeRangeError, "ATF offset is invalid", 0);
    }
    if (captured != FVM_OK)
    {
        return context3d_result(context, captured);
    }
    FVM_GraphicsTextureEncoding encoding;
    FVM_Result result = fvm_graphics_texture_encoding(device, texture, &encoding);
    if (result != FVM_OK)
    {
        return context3d_result(context, result);
    }
    const bool alpha = encoding == FVM_GRAPHICS_TEXTURE_DXT5;
    if ((alpha && !caller_api_at_least(context, FVM_AVM2_API_FP11_4)) ||
        (!alpha && encoding != FVM_GRAPHICS_TEXTURE_DXT1))
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    if (info.format != (alpha ? FVM_GRAPHICS_ATF_RAW_DXT5 : FVM_GRAPHICS_ATF_RAW_DXT1))
    {
        return context3d_result(context, FVM_UNSUPPORTED);
    }
    FVM_GraphicsTextureInfo layout;
    layout.struct_size = sizeof(layout);
    result = fvm_graphics_texture_info(device, texture, &layout);
    if (result != FVM_OK || layout.width != info.width || layout.height != info.height ||
        layout.faces != info.faces || layout.levels < info.levels)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    if (layout.bytes > cap)
    {
        return FVM_OUT_OF_MEMORY;
    }
    /* EN: Bound encoded traversal, expansion and full staging copy before
     * decode. No position/endian mutation and no callback into guest code.
     * RU: Учесть вход, разворачивание и полную копию до decode. position
     * и endian неизменны, callback гостя нет. */
    result = charge_byte_array(work, layout.bytes);
    if (result == FVM_OK)
    {
        result = charge_byte_array(work, layout.bytes);
    }
    if (result == FVM_OK)
    {
        result = async ? stage3d_atf_enqueue(wrapper, owner, lease, texture,
            snapshot.begin(), snapshot.size(), cap) :
            fvm_graphics_texture_upload_atf(device, texture, snapshot.begin(), snapshot.size(), cap);
    }
    return context3d_result(context, result);
}
}
