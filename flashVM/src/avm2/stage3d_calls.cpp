/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert admitted Stage3D calls into the shared graphics C API.
 * No GL or platform machinery is duplicated in the interpreter/JIT.
 * RU: Преобразовать вызовы Stage3D в общий графический C API.
 * Не дублировать GL или платформенную логику в интерпретаторе/JIT.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/stage.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Convert a Number to a clamped, rounded RGBA8 color component.
 * NaN becomes zero before integer conversion.
 * RU: Преобразовать Number в ограниченную округлённую компоненту RGBA8.
 * NaN становится нулём до целочисленного преобразования. */
unsigned char color_byte(double value)
{
    return !(value > 0) ? 0 : value >= 1 ? 255 : static_cast<unsigned char>(value * 255.0 + 0.5);
}


/* [GC:] EN: Coerce each rooted argument to the declared type in source order.
 * RU: Привести каждый удерживаемый аргумент к объявленному типу по порядку. */
FVM_Result convert(FVM_Context *context, fvm_detail::vector<FVM_Value> &values, const Type *types)
{
    for (size_t i = 0; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], types[i]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Accept only historical auto/software on the software provider.
 * RU: Принять только исторические auto/software на программном провайдере. */
FVM_Result request(FVM_Object &plane, fvm_detail::vector<FVM_Value> &values)
{
    if (!values.empty())
    {
        const FVM_Result result = coerce(plane.owner, values[0], StringType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!core_name(values[0], "auto") && !core_name(values[0], "software"))
        {
            return raise_error(plane.owner, NativeArgumentError, "Invalid Stage3D render mode", 2008);
        }
    }
    return stage3d_request(plane);
}


/* [GC:] EN: Configure an actual RGBA8 back/front pair. Depth, stencil and
 * multisampling are unavailable and explicitly rejected, not silently ignored.
 * RU: Настроить реальные поверхности RGBA8. Глубина, stencil и multisampling
 * недоступны и явно отклоняются, а не игнорируются. */
FVM_Result configure(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    const Type types[] = {IntType, IntType, IntType, BooleanType};
    FVM_Result result = convert(handle.owner, values, types);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    if (!device)
    {
        return context3d_result(handle.owner, FVM_NOT_FOUND);
    }
    if (values[0].number <= 0 || values[1].number <= 0 ||
        values[0].number > FVM_GRAPHICS_DEVICE_MAX_DIM || values[1].number > FVM_GRAPHICS_DEVICE_MAX_DIM)
    {
        return context3d_result(handle.owner, FVM_INVALID_ARGUMENT);
    }
    if (values[2].number != 0 || values.size() == 3 || values[3].boolean)
    {
        return raise_error(handle.owner, NativeError, "Software back buffer requires antiAlias=0 and enableDepthAndStencil=false", 0);
    }
    result = fvm_graphics_device_configure(device, static_cast<unsigned int>(values[0].number),
                                           static_cast<unsigned int>(values[1].number));
    return context3d_result(handle.owner, result);
}


/* [GC:] EN: Clear the supported color plane; a configured depth/stencil plane
 * does not yet exist. Requests for only absent buffers are harmless no-ops.
 * RU: Очистить поддержанную цветовую плоскость. Плоскостей глубины/stencil
 * пока нет. Запросы только к отсутствующим буферам ничего не меняют. */
FVM_Result clear(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    const Type types[] = {NumberType, NumberType, NumberType, NumberType, NumberType, UIntType, UIntType};
    FVM_Result result = convert(handle.owner, values, types);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    if (!device)
    {
        return context3d_result(handle.owner, FVM_NOT_FOUND);
    }
    const unsigned long mask = values.size() == 7 ? static_cast<unsigned long>(values[6].number) : 0xffffffffUL;
    if (!(mask & 1UL))
    {
        FVM_GraphicsDeviceInfo info;
        info.struct_size = sizeof(info);
        result = fvm_graphics_device_info(device, &info);
        return context3d_result(handle.owner, result == FVM_OK && !info.width ? FVM_INVALID_ARGUMENT : result);
    }
    FVM_RasterColor color;
    color.r = values.size() > 0 ? color_byte(values[0].number) : 0;
    color.g = values.size() > 1 ? color_byte(values[1].number) : 0;
    color.b = values.size() > 2 ? color_byte(values[2].number) : 0;
    color.a = values.size() > 3 ? color_byte(values[3].number) : 255;
    return context3d_result(handle.owner, fvm_graphics_device_clear(device, color));
}


/* [GC:] EN: Destroy the current context and optionally queue its replacement.
 * Old Context3D objects stay disposed even after the next device is created.
 * RU: Удалить текущий контекст и при необходимости запланировать замену.
 * Старые Context3D остаются удалёнными даже после создания нового устройства. */
FVM_Result dispose(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    if (!values.empty())
    {
        const FVM_Result result = coerce(handle.owner, values[0], BooleanType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (!context3d_live(handle))
    {
        return FVM_OK;
    }
    FVM_Object *plane = load_object(&handle, ContextPlane);
    const bool recreate = values.empty() || values[0].boolean;
    context3d_dispose(handle);
    plane->indexed[PlanePending] = number(0);
    return recreate ? stage3d_request(*plane) : fvm_stage_request_update(handle.owner);
}
}


/* [GC:] EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result context3d_result(FVM_Context *context, FVM_Result result)
{
    if (result == FVM_NOT_FOUND)
    {
        return raise_error(context, NativeError, "Context3D is disposed or unavailable", 0);
    }
    if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
    {
        return raise_error(context, NativeArgumentError, "Invalid or unsupported graphics device operation", 2004);
    }
    return result;
}


/* [GC:] EN/RU: See stage3d_objects.hpp. / См. stage3d_objects.hpp. */
FVM_Result call_stage3d(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
                        size_t count, const FVM_Value *args, FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    const size_t arity = stage3d_arity(id, name);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    const bool pipeline_call = stage3d_pipeline_arity(id, name) != FVM_AVM2_NO_METHOD;
    const bool buffer_call = stage3d_buffer_arity(id, name) != FVM_AVM2_NO_METHOD;
    const bool texture_call = stage3d_texture_arity(id, name) != FVM_AVM2_NO_METHOD;
    const bool program_call = stage3d_program_arity(id, name) != FVM_AVM2_NO_METHOD;
    if ((pipeline_call && count != arity) ||
        (buffer_call && count < stage3d_buffer_minimum(id, name)) || count > arity ||
        (program_call && count < stage3d_program_minimum(id, name)) ||
        (texture_call && count < stage3d_texture_minimum(id, name)) ||
        (id == NativeContext3D && core_name(name, "configureBackBuffer") && count < 3) ||
        (id == NativeContext3D && core_name(name, "drawTriangles") && count < 1))
    {
        return raise_error(handle.owner, NativeArgumentError, "Wrong Stage3D argument count", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_ObjectRootScope root(handle.owner, &handle);
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope retained(handle.owner, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
    }
    fvm_value_undefined(&out);
    if (pipeline_call)
    {
        return call_stage3d_pipeline(handle, name, values);
    }
    if (buffer_call)
    {
        return call_stage3d_buffer(handle, id, name, values, out, work);
    }
    if (texture_call)
    {
        return call_stage3d_texture(handle, id, name, values, out, work);
    }
    if (program_call)
    {
        return call_stage3d_program(handle, id, name, values, out, work);
    }
    if (id == NativeStage3D)
    {
        return request(handle, values);
    }
    if (core_name(name, "configureBackBuffer"))
    {
        return configure(handle, values);
    }
    if (core_name(name, "drawTriangles"))
    {
        return call_stage3d_draw(handle, values, work);
    }
    if (core_name(name, "clear"))
    {
        return clear(handle, values);
    }
    if (core_name(name, "dispose"))
    {
        return dispose(handle, values);
    }
    FVM_GraphicsDevice *device = context3d_live(handle);
    const FVM_Result result = device ? fvm_graphics_device_present(device) : FVM_NOT_FOUND;
    return result == FVM_OK ? fvm_stage_request_update(handle.owner) : context3d_result(handle.owner, result);
}
}
