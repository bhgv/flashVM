/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed geometry buffers over the typed native graphics ABI.
 * RU: Управляемые буферы геометрии поверх типизированного нативного ABI.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "../gc/common/weak_object.hpp"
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
    FVM_WeakObjectRef context; /* [GC:] Explicit-dispose observer / Наблюдатель для dispose. */


    /* [GC:] EN: Observe the rooted creator; token installed after allocation.
     * RU: Наблюдать удерживаемого создателя; токен устанавливается после выделения. */
    explicit GeometryBuffer(FVM_Object &owner) : lease(0), handle(), context(owner)
    {
    }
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
    GeometryBuffer *buffer = new (std::nothrow) GeometryBuffer(context_handle);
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
    const size_t size = count * info.stride;
    Bytes snapshot;
    const FVM_Result result = snapshot_visible_byte_range(*bytes, work, offset, size, byte_array_limit(context), snapshot);
    if (result == FVM_INVALID_ARGUMENT)
    {
        return range_error(context);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    return context3d_result(context, fvm_graphics_buffer_upload_elements(buffer.lease->device,
        buffer.handle, start, count, size ? snapshot.begin() : 0, size));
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

/* EN: One string-to-format mapping, NONE means not recognized.
 * RU: Единое отображение строки в формат; NONE — не распознан. */
FVM_GraphicsVertexFormat vertex_format(const FVM_Value &value)
{
    if (core_name(value, "float1"))
    {
        return FVM_GRAPHICS_VERTEX_FLOAT_1;
    }
    if (core_name(value, "float2"))
    {
        return FVM_GRAPHICS_VERTEX_FLOAT_2;
    }
    if (core_name(value, "float3"))
    {
        return FVM_GRAPHICS_VERTEX_FLOAT_3;
    }
    if (core_name(value, "float4"))
    {
        return FVM_GRAPHICS_VERTEX_FLOAT_4;
    }
    return core_name(value, "bytes4") ? FVM_GRAPHICS_VERTEX_BYTES_4 : FVM_GRAPHICS_VERTEX_NONE;
}


/* [GC:] EN: Coerce numeric and optional string arguments before borrowing
 * native state; publish the strong preallocated slot only on native success.
 * RU: Привести числа и необязательную строку до заимствования нативного
 * состояния; заменить сильный зарезервированный слот только при успехе. */
FVM_Result select_vertex(FVM_Object &handle, fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = handle.owner;
    FVM_Result result = coerce(context, values[0], IntType);
    if (result == FVM_OK && values.size() > 2)
    {
        result = coerce(context, values[2], IntType);
    }
    if (result == FVM_OK && values.size() > 3)
    {
        result = coerce(context, values[3], StringType);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    if (!lease || !lease->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    if (values[0].number < 0 || values[0].number >= FVM_GRAPHICS_AGAL_ATTRIBUTES)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    const unsigned int slot = static_cast<unsigned int>(values[0].number);
    FVM_Value &value = values[1];
    if (value.type == FVM_VALUE_UNDEFINED)
    {
        value = fvm_movieclip_storage::object(0);
    }
    FVM_GraphicsHandle token = {0, 0};
    unsigned int offset = 0;
    FVM_GraphicsVertexFormat format = FVM_GRAPHICS_VERTEX_NONE;
    if (value.type != FVM_VALUE_NULL)
    {
        if (library_value_id(context, value) != NativeVertexBuffer3D)
        {
            return raise_error(context, NativeTypeError, "setVertexBufferAt requires VertexBuffer3D", 1034);
        }
        const GeometryBuffer *buffer = static_cast<const GeometryBuffer *>(value.object->resource);
        if (!buffer || buffer->lease != lease || (values.size() > 2 && values[2].number < 0))
        {
            return context3d_result(context, FVM_INVALID_ARGUMENT);
        }
        token = buffer->handle;
        offset = values.size() > 2 ? static_cast<unsigned int>(values[2].number) : 0U;
        format = values.size() > 3 ? vertex_format(values[3]) : FVM_GRAPHICS_VERTEX_FLOAT_4;
    }
    result = fvm_graphics_vertex_bind(lease->device, slot, token, offset, format);
    if (result == FVM_OK)
    {
        handle.indexed[ContextVertexFirst + slot] = value;
    }
    return context3d_result(context, result);
}


/* [GC:] EN: Clear exactly the managed slots holding this wrapper. The weak
 * owner is rooted during detachment; finalizer release never visits the owner.
 * RU: Очистить только слоты этой обёртки. Слабый владелец удерживается при
 * отсоединении; финализатор не обращается к владельцу. */
void dispose_buffer(FVM_Object &handle)
{
    GeometryBuffer *buffer = static_cast<GeometryBuffer *>(handle.resource);
    if (!buffer)
    {
        return;
    }
    FVM_Object *owner = buffer->context.get();
    if (owner)
    {
        FVM_ObjectRootScope root(handle.owner, owner);
        for (unsigned int slot = 0; slot < FVM_GRAPHICS_AGAL_ATTRIBUTES; ++slot)
        {
            if (load_object(owner, ContextVertexFirst + slot) == &handle)
            {
                owner->indexed[ContextVertexFirst + slot] = fvm_movieclip_storage::object(0);
            }
        }
    }
    release_buffer(buffer);
    handle.resource = 0;
    handle.release_resource = 0;
}
}


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result stage3d_index_handle(FVM_Context *context, Stage3DDeviceLease *lease,
    const FVM_Value &value, FVM_GraphicsHandle &out)
{
    if (library_value_id(context, value) != NativeIndexBuffer3D)
    {
        return raise_error(context, NativeTypeError, "drawTriangles requires IndexBuffer3D", 1034);
    }
    const GeometryBuffer *buffer = static_cast<const GeometryBuffer *>(value.object->resource);
    if (!buffer || buffer->lease != lease)
    {
        return context3d_result(context, FVM_INVALID_ARGUMENT);
    }
    out = buffer->handle;
    return FVM_OK;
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


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
size_t stage3d_buffer_arity(GlobalNative id, const FVM_Value &name)
{
    if (id == NativeContext3D)
    {
        if (core_name(name, "setVertexBufferAt"))
        {
            return 4;
        }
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


/* EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
size_t stage3d_buffer_minimum(GlobalNative id, const FVM_Value &name)
{
    return id == NativeContext3D && core_name(name, "setVertexBufferAt") ?
        2U : stage3d_buffer_arity(id, name);
}


/* [GC:] EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result call_stage3d_buffer(FVM_Object &handle, GlobalNative id, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    if (id == NativeContext3D)
    {
        return core_name(name, "setVertexBufferAt") ? select_vertex(handle, values) :
            create(handle, core_name(name, "createVertexBuffer"), values, out, work);
    }
    if (core_name(name, "dispose"))
    {
        dispose_buffer(handle);
        return FVM_OK;
    }
    return upload(handle, core_name(name, "uploadFromByteArray"), values, work);
}
}
