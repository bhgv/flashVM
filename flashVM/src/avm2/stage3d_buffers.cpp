/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed geometry buffers over the typed native graphics ABI.
 * RU: Управляемые буферы геометрии поверх типизированного нативного ABI.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "vector_value.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/graphics_buffer.h"
#include <cstring>
#include <cmath>
#include <limits>
#include <new>

namespace fvm_avm2
{
namespace
{
const size_t VertexWordBytes = 4; /* EN: Binary32 wire size. RU: Размер binary32. */
const size_t IndexWordBytes = 2; /* EN: Unsigned index wire size. RU: Размер индекса. */
const double MaxIndex = 65535.0; /* EN: Unsigned 16-bit ceiling. RU: Верхняя граница. */


struct GeometryBuffer
{
    Stage3DDeviceLease *lease; /* Retained native lease / Удерживаемая запись. */
    FVM_GraphicsHandle handle; /* Same-device token / Токен устройства. */
};


/* EN: Dispose the buffer if its device survives, then drop the native lease.
 * No managed object may be visited here: collector sweep order is arbitrary.
 * RU: Удалить буфер, если устройство живо, затем снять нативную ссылку.
 * Не обращаться к управляемым объектам: порядок очистки произволен. */
void release_buffer(void *opaque)
{
    GeometryBuffer *buffer = static_cast<GeometryBuffer *>(opaque);
    if (buffer->lease->device)
    {
        fvm_graphics_buffer_dispose(buffer->lease->device, buffer->handle);
    }
    release_stage3d_lease(buffer->lease);
    delete buffer;
}


/* [GC:] EN: Raise guest range error before any native mutation.
 * RU: Возбудить ошибку диапазона до изменения нативного ресурса. */
FVM_Result range_error(FVM_Context *context)
{
    return raise_error(context, NativeRangeError, "Geometry buffer range is invalid", 0);
}


/* [GC:] EN: Allocate one managed handle and transfer a new typed native buffer.
 * Charge the byte count before allocation; never publish an incomplete result.
 * RU: Выделить управляемую обёртку и передать типизированный буфер.
 * Учесть байты перед выделением; не публиковать незавершённый результат. */
FVM_Result create(FVM_Object &context_handle, bool vertex, fvm_detail::vector<FVM_Value> &values,
                  FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = context_handle.owner;
    for (size_t i = 0; i < values.size(); ++i)
    {
        FVM_Result result = coerce(context, values[i], IntType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    Stage3DDeviceLease *lease = context3d_live_lease(context_handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    const double components = vertex ? values[1].number : 1;
    if (values[0].number <= 0 || components <= 0 ||
        components > FVM_GRAPHICS_VERTEX_MAX_COMPONENTS)
    {
        return range_error(context);
    }
    const size_t stride = vertex ? static_cast<size_t>(components) * VertexWordBytes : IndexWordBytes;
    const size_t count = static_cast<size_t>(values[0].number);
    if (count > FVM_GRAPHICS_DEVICE_MAX_BYTES / stride || count > byte_array_limit(context) / stride)
    {
        return range_error(context);
    }
    FVM_Result result = charge_byte_array(work, count * stride);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value value;
    result = new_library_value(context, vertex ? NativeVertexBuffer3D : NativeIndexBuffer3D, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, value.object);
    GeometryBuffer *buffer = new (std::nothrow) GeometryBuffer;
    if (!buffer)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_graphics_buffer_create_typed(lease->device,
        vertex ? FVM_GRAPHICS_BUFFER_VERTEX_F32 : FVM_GRAPHICS_BUFFER_INDEX_U16,
        count, static_cast<unsigned int>(components), &buffer->handle);
    if (result != FVM_OK)
    {
        delete buffer;
        return context3d_result(context, result);
    }
    buffer->lease = lease;
    ++lease->owners;
    value.object->resource = buffer;
    value.object->release_resource = release_buffer;
    out = value;
    return FVM_OK;
}


/* EN: Encode IEEE binary32 without host-endian assumptions. Explicitly
 * saturate magnitude outside the finite binary32 range to signed infinity.
 * RU: Кодировать IEEE binary32 независимо от порядка байтов хоста.
 * Явно преобразовать выход за конечный диапазон в бесконечность со знаком. */
void encode_float(unsigned char *destination, double value)
{
    const double maximum = std::numeric_limits<float>::max();
    const double overflow = maximum + std::ldexp(1.0, std::numeric_limits<float>::max_exponent -
        std::numeric_limits<float>::digits - 1);
    const float converted = value >= overflow ? std::numeric_limits<float>::infinity() :
        value <= -overflow ? -std::numeric_limits<float>::infinity() :
        value > maximum ? std::numeric_limits<float>::max() :
        value < -maximum ? -std::numeric_limits<float>::max() : static_cast<float>(value);
    uint32_t bits = 0;
    std::memcpy(&bits, &converted, VertexWordBytes);
    write_byte_word(destination, VertexWordBytes, true, bits);
}


/* [GC:] EN: Encode the source prefix in temporary wire order, validating all
 * indices before the provider sees any bytes. Caller roots source and handle.
 * RU: Кодировать начало источника во временный LE-буфер, проверяя все индексы
 * до передачи провайдеру. Вызывающий удерживает источник и обёртку. */
FVM_Result upload_vector(FVM_Context *context, GeometryBuffer &buffer, const FVM_Value &source,
    const FVM_GraphicsBufferInfo &info, size_t start, size_t count, FVM_ExecutionWorkScope &work)
{
    const bool vertex = info.kind == FVM_GRAPHICS_BUFFER_VERTEX_F32;
    const VectorValue *vector = vector_value(context, source);
    if (!vector || vector->type != (vertex ? VectorNumberType : VectorUIntType))
    {
        return raise_error(context, NativeTypeError, "Geometry upload requires the matching Vector type", 1034);
    }
    const size_t components = count * info.components;
    if (components > vector->elements.size())
    {
        return range_error(context);
    }
    if (vertex && (sizeof(float) != VertexWordBytes || !std::numeric_limits<float>::is_iec559))
    {
        return FVM_UNSUPPORTED;
    }
    const size_t size = count * info.stride;
    FVM_Result result = charge_byte_array(work, size);
    if (result != FVM_OK)
    {
        return result;
    }
    if (size > byte_array_limit(context))
    {
        return FVM_OUT_OF_MEMORY;
    }
    Bytes encoded(size);
    for (size_t i = 0; i < components; ++i)
    {
        const double value = vector->elements[i].number;
        if (vertex)
        {
            encode_float(&encoded[i * VertexWordBytes], value);
        }
        else
        {
            if (!(value >= 0 && value <= MaxIndex))
            {
                return range_error(context);
            }
            write_byte_word(&encoded[i * IndexWordBytes], IndexWordBytes, true, static_cast<uint32_t>(value));
        }
    }
    return context3d_result(context, fvm_graphics_buffer_upload_elements(buffer.lease->device,
        buffer.handle, start, count, size ? &encoded[0] : 0, size));
}


/* [GC:] EN: Copy raw little-endian bytes from an absolute source offset.
 * Respect the visible prefix, leaving both position and endian untouched.
 * RU: Копировать LE-байты с абсолютного смещения источника.
 * Учитывать видимую часть, не меняя position и endian. */
FVM_Result upload_bytes(FVM_Context *context, GeometryBuffer &buffer, const FVM_Value &source,
    const FVM_GraphicsBufferInfo &info, size_t offset, size_t start, size_t count, FVM_ExecutionWorkScope &work)
{
    const ByteArray *bytes = byte_array(context, source);
    if (!bytes)
    {
        return raise_error(context, NativeTypeError, "Geometry upload requires ByteArray", 1034);
    }
    const size_t end = bytes->read_end < bytes->data.size() ? bytes->read_end : bytes->data.size();
    const size_t size = count * info.stride;
    if (offset > end || size > end - offset)
    {
        return range_error(context);
    }
    const FVM_Result result = charge_byte_array(work, size);
    if (result != FVM_OK)
    {
        return result;
    }
    return context3d_result(context, fvm_graphics_buffer_upload_elements(buffer.lease->device,
        buffer.handle, start, count, size ? &bytes->data[offset] : 0, size));
}


/* [GC:] EN: Coerce numeric arguments before borrowing the resource; reentrant
 * conversion may dispose the receiver. Bounds precede allocation and copying.
 * RU: Преобразовать числа до заимствования ресурса: преобразование может
 * удалить получатель. Проверить границы до выделения и копирования. */
FVM_Result upload(FVM_Object &handle, bool bytes, fvm_detail::vector<FVM_Value> &values,
                  FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    for (size_t i = 1; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], IntType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (values[i].number < 0)
        {
            return range_error(context);
        }
    }
    GeometryBuffer *buffer = static_cast<GeometryBuffer *>(handle.resource);
    if (!buffer || !buffer->lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    FVM_GraphicsBufferInfo info;
    info.struct_size = sizeof(info);
    const FVM_Result result = fvm_graphics_buffer_info(buffer->lease->device, buffer->handle, &info);
    if (result != FVM_OK)
    {
        return context3d_result(context, result);
    }
    const size_t start = static_cast<size_t>(values[bytes ? 2 : 1].number);
    const size_t count = static_cast<size_t>(values[bytes ? 3 : 2].number);
    if (start > info.elements || count > info.elements - start)
    {
        return range_error(context);
    }
    return bytes ? upload_bytes(context, *buffer, values[0], info,
        static_cast<size_t>(values[1].number), start, count, work) :
        upload_vector(context, *buffer, values[0], info, start, count, work);
}
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
size_t stage3d_buffer_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeContext3D)
    {
        if (core_name(name, "createVertexBuffer"))
        {
            return 2;
        }
        if (core_name(name, "createIndexBuffer"))
        {
            return 1;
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


/* [GC:] EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result call_stage3d_buffer(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    if (id == NativeContext3D)
    {
        return create(handle, core_name(name, "createVertexBuffer"), values, out, work);
    }
    if (core_name(name, "dispose"))
    {
        if (handle.resource)
        {
            release_buffer(handle.resource);
            handle.resource = 0;
            handle.release_resource = 0;
        }
        return FVM_OK;
    }
    return upload(handle, core_name(name, "uploadFromByteArray"), values, work);
}
}
