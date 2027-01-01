/* Copyright (c) 2026 bhgv
 * [GC:] EN: Stage3D instance fields and fixed method metadata. The two
 * execution engines use these same managed values and native operations.
 * RU: Поля экземпляров Stage3D и метаданные методов. Оба движка
 * используют одни управляемые значения и нативные операции.
 */
#include "stage3d_private.hpp"
#include "../capi/graphics_device_internal.h"
#include "caller_api_level.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/stage.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Return the mutable plane slot, or zero for other properties.
 * RU: Вернуть изменяемое поле плоскости либо ноль для остальных свойств. */
unsigned long mutable_slot(const FVM_Value &name)
{
    if (core_name(name, "x"))
    {
        return PlaneX;
    }
    if (core_name(name, "y"))
    {
        return PlaneY;
    }
    return core_name(name, "visible") ? PlaneVisible : 0;
}


/* EN: Match both per-context limits. The caller checks the declaring API.
 * RU: Распознать оба предела контекста. Профиль проверяет вызывающий код. */
bool maximum_side(const FVM_Value &name)
{
    return core_name(name, "maxBackBufferWidth") || core_name(name, "maxBackBufferHeight");
}


/* [GC:] EN: Convert the supplied int before borrowing the current device. Keep
 * the existing surface until the next configure or display-scale change.
 * RU: Привести значение к int до получения текущего устройства. Текущий буфер
 * сохраняется до следующей настройки или смены масштаба экрана. */
FVM_Result set_maximum(FVM_Object &handle, const FVM_Value &value, bool horizontal)
{
    FVM_Context *context = handle.owner;
    FVM_ObjectRootScope retained(context, value.type == FVM_VALUE_OBJECT ? value.object : 0);
    FVM_Value converted = value;
    FVM_Result result = coerce(context, converted, IntType);
    if (result != FVM_OK)
    {
        return result;
    }
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    const unsigned int configured = horizontal ? lease->width : lease->height;
    if (converted.number < (configured ? configured : 32U) || converted.number > FVM_GRAPHICS_DEVICE_MAX_DIM)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    unsigned int &limit = horizontal ? lease->max_width : lease->max_height;
    limit = static_cast<unsigned int>(converted.number);
    return FVM_OK;
}


/* EN: Match an admitted property; methods are handled separately.
 * RU: Сопоставить допущенное свойство; методы обрабатываются отдельно. */
bool property(GlobalNative id, const FVM_Value &name, FVM_Context *context)
{
    return id == NativeStage3D ? mutable_slot(name) != 0 || core_name(name, "context3D") :
        id == NativeContext3D && (core_name(name, "driverInfo") ||
            (caller_api_at_least(context, FVM_AVM2_API_FP21) && core_name(name, "totalGPUMemory")) ||
            (caller_api_at_least(context, FVM_AVM2_API_FP15) &&
                (core_name(name, "backBufferWidth") || core_name(name, "backBufferHeight") || maximum_side(name))) ||
            (caller_api_at_least(context, FVM_AVM2_API_FP12) && core_name(name, "profile")));
}
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
size_t stage3d_arity(GlobalNative id, const FVM_Value &name, FVM_Context *context)
{
    if (id == NativeStage3D && core_name(name, "requestContext3D"))
    {
        return caller_api_at_least(context, FVM_AVM2_API_FP11_4) ? 2 : 1;
    }
    if (id == NativeStage3D && core_name(name, "requestContext3DMatchingProfiles"))
    {
        return caller_api_at_least(context, FVM_AVM2_API_FP12) ? 1 : FVM_AVM2_NO_METHOD;
    }
    if (id == NativeContext3D)
    {
        if (core_name(name, "setSamplerStateAt"))
        {
            return caller_api_at_least(context, FVM_AVM2_API_FP11_6) ? 4 : FVM_AVM2_NO_METHOD;
        }
        if (core_name(name, "configureBackBuffer"))
        {
            return caller_api_at_least(context, FVM_AVM2_API_FP15) ? 6 :
                caller_api_at_least(context, FVM_AVM2_API_FP11_4) ? 5 : 4;
        }
        if (core_name(name, "drawTriangles"))
        {
            return 3;
        }
        if (core_name(name, "drawToBitmapData"))
        {
            return 1;
        }
        if (core_name(name, "clear"))
        {
            return 7;
        }
        if (core_name(name, "present"))
        {
            return 0;
        }
        if (core_name(name, "dispose"))
        {
            return 1;
        }
    }
    const size_t pipeline = stage3d_pipeline_arity(id, name);
    if (pipeline != FVM_AVM2_NO_METHOD)
    {
        return pipeline;
    }
    const size_t buffers = stage3d_buffer_arity(id, name, context);
    if (buffers != FVM_AVM2_NO_METHOD)
    {
        return buffers;
    }
    const size_t textures = stage3d_texture_arity(id, name, context);
    return textures != FVM_AVM2_NO_METHOD ? textures : stage3d_program_arity(id, name);
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
bool stage3d_member(GlobalNative id, const FVM_Value &name, FVM_Context *context)
{
    return property(id, name, context) || stage3d_arity(id, name, context) != FVM_AVM2_NO_METHOD;
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_Result read_stage3d(FVM_Object &handle, GlobalNative id, const FVM_Value &name, FVM_Value &out)
{
    if (!property(id, name, handle.owner))
    {
        return FVM_NOT_FOUND;
    }
    if (id == NativeContext3D)
    {
        if (maximum_side(name))
        {
            Stage3DDeviceLease *lease = context3d_live_lease(handle);
            if (!lease || !lease->device)
            {
                return context3d_result(handle.owner, FVM_NOT_FOUND);
            }
            out = number(core_name(name, "maxBackBufferWidth") ? lease->max_width : lease->max_height);
            return FVM_OK;
        }
        if (core_name(name, "totalGPUMemory"))
        {
            /* EN: CPU Stage3D has no GPU allocation. Keep host payload accounting separate.
             * RU: У программного Stage3D нет видеопамяти. Расход памяти хоста учитывается отдельно. */
            if (!context3d_live(handle))
            {
                return context3d_result(handle.owner, FVM_NOT_FOUND);
            }
            out = number(0);
            return FVM_OK;
        }
        if (core_name(name, "backBufferWidth") || core_name(name, "backBufferHeight"))
        {
            FVM_GraphicsDevice *device = context3d_live(handle);
            FVM_GraphicsDeviceInfo info;
            info.struct_size = sizeof(info);
            const FVM_Result status = device ? fvm_graphics_device_info(device, &info) : FVM_NOT_FOUND;
            if (status != FVM_OK)
            {
                return context3d_result(handle.owner, status);
            }
            out = number(core_name(name, "backBufferWidth") ? info.width : info.height);
            return FVM_OK;
        }
        if (core_name(name, "profile"))
        {
            const FVM_Value selected = load_slot(&handle, ContextProfile);
            if (selected.type != FVM_VALUE_NUMBER ||
                (selected.number != RequestBaseline && selected.number != RequestConstrained &&
                 selected.number != RequestExtended && selected.number != RequestStandard &&
                 selected.number != RequestStandardConstrained))
            {
                return FVM_NOT_FOUND;
            }
            return fvm_value_string(&out, selected.number == RequestStandardConstrained ? "standardConstrained" :
                selected.number == RequestStandard ? "standard" :
                selected.number == RequestExtended ? "baselineExtended" :
                (selected.number == RequestConstrained ? "baselineConstrained" : "baseline"));
        }
        const FVM_GraphicsDevice *device = context3d_live(handle);
        if (!device || !device->renderer.gles)
        {
            return fvm_value_string(&out, device ? "Software (FlashVM CPU RGBA8)" : "Disposed");
        }
        return fvm_value_string(&out, device->renderer.hardware ?
            "OpenGL ES 3 (FlashVM hybrid)" : "Software (FlashVM GLES 3 diagnostic)");
    }
    const unsigned long slot = mutable_slot(name);
    if (!slot)
    {
        out = object(stage3d_live(handle) ? load_object(&handle, PlaneContext) : 0);
        return FVM_OK;
    }
    out = load_slot(&handle, slot);
    return FVM_OK;
}


/* [GC:] EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_Result write_stage3d(FVM_Object &handle, GlobalNative id, const FVM_Value &name, const FVM_Value &value)
{
    if (id == NativeContext3D && maximum_side(name))
    {
        if (!caller_api_at_least(handle.owner, FVM_AVM2_API_FP15))
        {
            return raise_error(handle.owner, NativeReferenceError, "Back buffer limit requires FP15",
                FVM_AVM2_SEALED_WRITE_ERROR);
        }
        return set_maximum(handle, value, core_name(name, "maxBackBufferWidth"));
    }
    if (!stage3d_member(id, name, handle.owner))
    {
        return FVM_NOT_FOUND;
    }
    const unsigned long slot = id == NativeStage3D ? mutable_slot(name) : 0;
    FVM_Context *context = handle.owner;
    if (!slot)
    {
        return raise_error(context, NativeReferenceError, "Stage3D member is read-only", FVM_AVM2_READ_ONLY_ERROR);
    }
    FVM_Value converted = value;
    FVM_ObjectRootScope retained(context, value.type == FVM_VALUE_OBJECT ? value.object : 0);
    FVM_Result result = coerce(context, converted, slot == PlaneVisible ? BooleanType : NumberType);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!stage3d_live(handle))
    {
        return raise_error(context, NativeIllegalOperationError, "Stage3D plane is retired", 2014);
    }
    FVM_Object *current = load_object(&handle, PlaneContext);
    Stage3DDeviceLease *lease = current ? context3d_live_lease(*current) : 0;
    if (lease && lease->constrained && slot != PlaneVisible)
    {
        FVM_GraphicsDeviceInfo info;
        info.struct_size = sizeof(info);
        result = fvm_graphics_device_info(lease->device, &info);
        if (result != FVM_OK)
        {
            return context3d_result(context, result);
        }
        const double x = slot == PlaneX ? converted.number : load_slot(&handle, PlaneX).number;
        const double y = slot == PlaneY ? converted.number : load_slot(&handle, PlaneY).number;
        if (info.width && info.height && !stage3d_fits(handle, x, y,
            lease->width ? lease->width : info.width, lease->height ? lease->height : info.height))
        {
            return context3d_result(context, FVM_INVALID_ARGUMENT);
        }
    }
    result = fvm_stage_request_update(context);
    if (result == FVM_OK)
    {
        handle.indexed[slot] = converted;
    }
    return result;
}


/* EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_Result read_stage3d_mode(const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "AUTO"))
    {
        return fvm_value_string(&out, "auto");
    }
    if (core_name(name, "SOFTWARE"))
    {
        return fvm_value_string(&out, "software");
    }
    return FVM_NOT_FOUND;
}
}
