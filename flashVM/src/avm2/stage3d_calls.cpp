/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert admitted Stage3D calls into the shared graphics C API.
 * No GL or platform machinery is duplicated in the interpreter/JIT.
 * RU: Преобразовать вызовы Stage3D в общий графический C API.
 * Не дублировать GL или платформенную логику в интерпретаторе/JIT.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "flashvm/graphics_target.h"
#include "flashvm/graphics_texture_half.h"
#include "../capi/graphics_device_internal.h"
#include "flashvm/graphics_multisample.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "vector_value.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../core/execution_work_scope.hpp"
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


/* [GC:] EN: Capture auto/software independently for each asynchronous request.
 * RU: Запомнить auto/software отдельно для каждого асинхронного запроса. */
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
    Stage3DRequestKind kind = RequestBaseline;
    if (values.size() == 2)
    {
        const FVM_Result result = coerce(plane.owner, values[1], StringType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!stage3d_decode_profile(plane.owner, values[1], kind))
        {
            return raise_error(plane.owner, NativeArgumentError, "Invalid Stage3D profile", 2008);
        }
    }
    const bool software = !values.empty() && core_name(values[0], "software");
    return stage3d_enqueue_request(plane, kind, software ? FVM_STAGE3D_CPU : plane.owner->stage3d_host.renderer);
}


/* [GC:] EN: Validate an exact Vector.<String> of admitted profiles before
 * enqueue. Preserve the first supported baseline choice and require hardware.
 * RU: Проверить точный Vector.<String> до очереди. Сохранить первый
 * поддерживаемый базовый профиль и потребовать аппаратный драйвер. */
FVM_Result matching(FVM_Object &plane, const FVM_Value &value, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = plane.owner;
    const VectorValue *profiles = vector_value(context, value);
    if (!profiles || profiles->type != VectorStringType)
    {
        return raise_error(context, NativeTypeError, "Expected Vector.<String> of Stage3D profiles", FVM_AVM2_COERCION_ERROR);
    }
    if (profiles->elements.empty())
    {
        return raise_error(context, NativeArgumentError, "Expected a nonempty Stage3D profile list", 2008);
    }
    Stage3DRequestKind match = RequestHardwareMatch;
    for (size_t i = 0; i < profiles->elements.size(); ++i)
    {
        Stage3DRequestKind kind = RequestBaseline;
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (!stage3d_decode_profile(context, profiles->elements[i], kind))
        {
            return raise_error(context, NativeArgumentError, "Invalid Stage3D matching profile", 2008);
        }
        if (match == RequestHardwareMatch && (kind == RequestBaseline || kind == RequestConstrained))
        {
            match = kind;
        }
        else if (match == RequestConstrained && kind == RequestBaseline)
        {
            match = RequestConstrainedThenBaseline;
        }
    }
    FVM_Object *table = 0;
    FVM_Result result = event_table(plane, false, table);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value type;
    result = fvm_value_string(&type, "context3DCreate");
    if (result != FVM_OK)
    {
        return result;
    }
    if (!has_listener(table, type, true))
    {
        return raise_error(context, NativeError, "Missing context3DCreate listener", 0);
    }
    return stage3d_enqueue_request(plane, match, context->stage3d_host.renderer, true);
}


/* [GC:] EN: Admit ordinary, 2x, 4x and 8x common CPU backbuffers, with
 * optional D24S8. Precharge every retained byte before configuration.
 * RU: Допустить обычную, 2x, 4x и 8x общую CPU backbuffer с необязательной
 * D24S8. Учесть каждый постоянный байт до настройки. */
FVM_Result configure(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work)
{
    const Type types[] = {IntType, IntType, IntType, BooleanType, BooleanType, BooleanType};
    FVM_Result result = convert(handle.owner, values, types);
    if (result != FVM_OK)
    {
        return result;
    }
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease || !lease->device)
    {
        return context3d_result(handle.owner, FVM_NOT_FOUND);
    }
    if (values[0].number <= 0 || values[1].number <= 0 ||
        values[0].number > FVM_GRAPHICS_DEVICE_MAX_DIM || values[1].number > FVM_GRAPHICS_DEVICE_MAX_DIM)
    {
        return context3d_result(handle.owner, FVM_INVALID_ARGUMENT);
    }
    if (values[2].number != 0 && values[2].number != 2 && values[2].number != 4 && values[2].number != 8)
    {
        return raise_error(handle.owner, NativeError, "Software back buffer requires antiAlias=0, 2, 4 or 8", 0);
    }
    const unsigned int samples = values[2].number == 0 ? 1U : static_cast<unsigned int>(values[2].number);
    const bool depth = values.size() == 3 || values[3].boolean;
    const unsigned int logical_width = static_cast<unsigned int>(values[0].number);
    const unsigned int logical_height = static_cast<unsigned int>(values[1].number);
    const bool hidpi = values.size() > 4 && values[4].boolean;
    const bool zoom = values.size() > 5 && values[5].boolean;
    const double density = hidpi ? handle.owner->stage3d_host.density : 1;
    const double factor = zoom ? handle.owner->stage3d_host.zoom : 1;
    unsigned int width, height;
    if (!stage3d_pixels(logical_width, density, factor, lease->max_width, width) ||
        !stage3d_pixels(logical_height, density, factor, lease->max_height, height))
    {
        return context3d_result(handle.owner, FVM_INVALID_ARGUMENT);
    }
    if (lease->constrained)
    {
        FVM_Object *plane = load_object(&handle, ContextPlane);
        if (!stage3d_fits(*plane, load_slot(plane, PlaneX).number, load_slot(plane, PlaneY).number,
            logical_width, logical_height))
        {
            return context3d_result(handle.owner, FVM_INVALID_ARGUMENT);
        }
    }
    const unsigned int bytes_per_pixel = 8U + (samples > 1U ? 4U * samples : 0U) +
        (depth ? 4U * samples : 0U);
    result = charge_byte_array(work, static_cast<size_t>(width) * height * bytes_per_pixel);
    if (result == FVM_OK)
    {
        result = fvm_graphics_device_configure_reference_multisample(lease->device, width, height, samples, depth ? 1 : 0);
        if (result == FVM_OK)
        {
            lease->width = logical_width;
            lease->height = logical_height;
            lease->samples = samples;
            lease->depth = depth;
            lease->hidpi = hidpi;
            lease->zoom = zoom;
            stage3d_drop_target(handle);
        }
    }
    return context3d_result(handle.owner, result);
}


/* [GC:] EN: Clear admitted planes independently, with common work accounting.
 * Absent optional depth/stencil preserve the historical no-op behavior.
 * RU: Независимо очистить допущенные поверхности с общим учётом работы.
 * Отсутствующие depth/stencil сохраняют исторический no-op. */
FVM_Result clear(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work)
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
    unsigned int width;
    unsigned int height;
    result = fvm_graphics_device_render_size(device, &width, &height);
    if (result != FVM_OK)
    {
        return context3d_result(handle.owner, result);
    }
    unsigned int mask = values.size() == 7 ? static_cast<unsigned int>(values[6].number) : FVM_GRAPHICS_REFERENCE_CLEAR_ALL;
    mask &= FVM_GRAPHICS_REFERENCE_CLEAR_ALL;
    if (!fvm_graphics_device_has_reference_depth(device))
    {
        mask &= FVM_GRAPHICS_REFERENCE_CLEAR_COLOR;
    }
    const size_t pixels = static_cast<size_t>(width) * height;
    const unsigned int samples = fvm_graphics_device_reference_samples(device);
    if ((device->target.half_color || device->target.aux_mask) && !stage3d_standard_caller(handle.owner, context3d_live_lease(handle)))
    {
        return context3d_result(handle.owner, FVM_UNSUPPORTED);
    }
    const unsigned int stride = device->target.half_color ? FVM_GRAPHICS_RGBA16F_BYTES : 4U;
    size_t color_bytes = pixels * stride;
    for (unsigned int i = 0; i < FVM_GRAPHICS_AGAL2_COLOR_OUTPUTS - 1U; ++i)
    {
        color_bytes += device->target.aux[i].span.bytes;
    }
    const size_t bytes = (mask & FVM_GRAPHICS_REFERENCE_CLEAR_COLOR ?
        color_bytes * (samples > 1U ? samples + 1U : 1U) : 0U) +
        (mask & (FVM_GRAPHICS_REFERENCE_CLEAR_DEPTH | FVM_GRAPHICS_REFERENCE_CLEAR_STENCIL) ?
            pixels * 4U * samples : 0U);
    result = charge_byte_array(work, bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_RasterColor color;
    color.r = values.size() > 0 ? color_byte(values[0].number) : 0;
    color.g = values.size() > 1 ? color_byte(values[1].number) : 0;
    color.b = values.size() > 2 ? color_byte(values[2].number) : 0;
    color.a = values.size() > 3 ? color_byte(values[3].number) : 255;
    const double depth = values.size() > 4 ? values[4].number : 1.0;
    const unsigned int stencil = values.size() > 5 ? static_cast<unsigned int>(values[5].number) & 255U : 0U;
    result = fvm_graphics_device_clear_reference(device, mask, color, depth, stencil);
    if (result == FVM_OK && mask)
    {
        fvm_value_boolean(&handle.indexed[ContextTargetNeedsClear], false);
    }
    return context3d_result(handle.owner, result);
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
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease)
    {
        return FVM_OK;
    }
    const int policy = lease->device->renderer.policy;
    const bool hardware = lease->hardware_only;
    const Stage3DRequestKind kind = static_cast<Stage3DRequestKind>(static_cast<int>(load_slot(&handle, ContextProfile).number));
    FVM_Object *plane = load_object(&handle, ContextPlane);
    const bool recreate = values.empty() || values[0].boolean;
    context3d_dispose(handle);
    stage3d_clear_requests(*plane);
    return recreate ? stage3d_enqueue_request(*plane, kind, policy, hardware) : fvm_stage_request_update(handle.owner);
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
    const size_t arity = stage3d_arity(id, name, handle.owner);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    const bool pipeline_call = stage3d_pipeline_arity(id, name) != FVM_AVM2_NO_METHOD;
    const bool buffer_call = stage3d_buffer_arity(id, name, handle.owner) != FVM_AVM2_NO_METHOD;
    const bool texture_call = stage3d_texture_arity(id, name, handle.owner) != FVM_AVM2_NO_METHOD;
    const bool program_call = stage3d_program_arity(id, name) != FVM_AVM2_NO_METHOD;
    if ((pipeline_call && count < stage3d_pipeline_minimum(id, name)) ||
        (buffer_call && count < stage3d_buffer_minimum(id, name)) || count > arity ||
        (program_call && count < stage3d_program_minimum(id, name)) ||
        (texture_call && count < stage3d_texture_minimum(id, name)) ||
        (id == NativeContext3D && core_name(name, "configureBackBuffer") && count < 3) ||
        (id == NativeContext3D && core_name(name, "setSamplerStateAt") && count != 4) ||
        (id == NativeContext3D && core_name(name, "drawTriangles") && count < 1) ||
        (id == NativeContext3D && core_name(name, "drawToBitmapData") && count < 1) ||
        (id == NativeStage3D && core_name(name, "requestContext3DMatchingProfiles") && count != 1))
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
        return core_name(name, "requestContext3DMatchingProfiles") ?
            matching(handle, values[0], work) : request(handle, values);
    }
    if (core_name(name, "setSamplerStateAt"))
    {
        return call_stage3d_sampler(handle, values);
    }
    if (core_name(name, "configureBackBuffer"))
    {
        return configure(handle, values, work);
    }
    if (core_name(name, "drawTriangles"))
    {
        return call_stage3d_draw(handle, values, work);
    }
    if (core_name(name, "drawToBitmapData"))
    {
        return call_stage3d_readback(handle, values[0], work);
    }
    if (core_name(name, "clear"))
    {
        return clear(handle, values, work);
    }
    if (core_name(name, "dispose"))
    {
        return dispose(handle, values);
    }
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    FVM_GraphicsDevice *device = lease ? lease->device : 0;
    if (device && lease->constrained)
    {
        FVM_GraphicsDeviceInfo info;
        info.struct_size = sizeof(info);
        const FVM_Result status = fvm_graphics_device_info(device, &info);
        if (status != FVM_OK)
        {
            return context3d_result(handle.owner, status);
        }
        FVM_Object *plane = load_object(&handle, ContextPlane);
        if (!stage3d_fits(*plane, load_slot(plane, PlaneX).number, load_slot(plane, PlaneY).number,
            lease->width ? lease->width : info.width, lease->height ? lease->height : info.height))
        {
            return context3d_result(handle.owner, FVM_INVALID_ARGUMENT);
        }
    }
    const FVM_Result result = device ? fvm_graphics_device_present(device) : FVM_NOT_FOUND;
    if (result == FVM_OK)
    {
        stage3d_drop_target(handle);
        return fvm_stage_request_update(handle.owner);
    }
    return context3d_result(handle.owner, result);
}
}
