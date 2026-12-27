/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 geometry buffers. Both execution engines marshal here, then
 * use the same validated graphics-buffer C ABI. Native leases outlive device
 * retirement but never keep a disposed GPU/CPU payload alive.
 * RU: Буферы геометрии AS3. Оба движка преобразуют аргументы здесь,
 * далее используют общий проверяемый C ABI. Нативные ссылки переживают
 * удаление устройства, но не удерживают его освобождённые данные.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "vector_value.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include <cfloat>
#include <cstring>
#include <limits>
#include <new>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: One lease owns one device-local token and an immutable owner identity.
 * RU: Одна ссылка владеет локальным токеном и неизменяемой идентичностью владельца. */
struct GeometryLease
{
    Stage3DDeviceOwner *owner; /* Retained identity / Удерживаемая идентичность. */
    FVM_GraphicsHandle token; /* Device-local token / Локальный токен устройства. */
};


/* EN: Finalize without consulting any managed object, regardless of GC order.
 * RU: Завершить без обращения к управляемым объектам, независимо от порядка GC. */
void release_lease(void *opaque)
{
    GeometryLease *lease = static_cast<GeometryLease *>(opaque);
    if (lease->owner->device)
    {
        fvm_graphics_buffer_dispose(lease->owner->device, lease->token);
    }
    release_stage3d_owner(lease->owner);
    delete lease;
}


/* EN: Map a guest range error before any write.
 * RU: Выдать ошибку диапазона гостя до записи. */
FVM_Result bad_range(FVM_Context *context)
{
    return raise_error(context, NativeRangeError, "Geometry buffer range is invalid", 0);
}


/* EN: Charge bounded native copying using the shared tick budget.
 * RU: Учесть ограниченное нативное копирование в общем бюджете шага. */
FVM_Result charge(FVM_Context *context, size_t bytes)
{
    FVM_ExecutionWorkScope work(context);
    return charge_byte_array(work, bytes);
}


/* EN: Convert a Number into canonical binary32 bits without undefined overflow.
 * Preserve signed zero; overflow maps to infinity, NaN to a quiet NaN.
 * RU: Преобразовать Number в binary32 без неопределённого переполнения.
 * Сохранить знак нуля; переполнение — бесконечность, NaN — тихий NaN. */
uint32_t float_word(double value)
{
    if (value != value)
    {
        return 0x7fc00000U;
    }
    if (value > FLT_MAX)
    {
        return 0x7f800000U;
    }
    if (value < -FLT_MAX)
    {
        return 0xff800000U;
    }
    const float narrow = static_cast<float>(value);
    uint32_t bits = 0;
    std::memcpy(&bits, &narrow, sizeof(bits));
    return bits;
}


/* EN: Pack from source element zero; start is the destination buffer index.
 * Use the low 16 bits of uint indices as specified by IndexBuffer3D.
 * RU: Упаковать от нулевого элемента источника; start — индекс назначения.
 * Использовать младшие 16 бит uint согласно IndexBuffer3D. */
FVM_Result upload_vector(FVM_Context *context, GeometryLease &lease,
    const FVM_GraphicsBufferInfo &info, const FVM_Value &source,
    size_t start, size_t count)
{
    VectorValue *vec = vector_value(context, source);
    const bool vertex = info.kind == FVM_GRAPHICS_BUFFER_VERTEX_F32;
    if (!vec || vec->type != (vertex ? VectorNumberType : VectorUIntType))
    {
        return raise_error(context, NativeTypeError, "Wrong geometry Vector specialization", 0);
    }
    const size_t words = count * info.components;
    const size_t bytes = count * info.stride;
    if (words > vec->elements.size())
    {
        return bad_range(context);
    }
    if (vertex && (sizeof(float) != sizeof(uint32_t) || !std::numeric_limits<float>::is_iec559))
    {
        return context3d_result(context, FVM_UNSUPPORTED);
    }
    FVM_Result result = charge(context, bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    Bytes packed(bytes);
    for (size_t i = 0; i < words; ++i)
    {
        const double value = vec->elements[i].number;
        const uint32_t word = vertex ? float_word(value) : static_cast<uint32_t>(value) & 0xffffU;
        write_byte_word(&packed[i * (vertex ? 4 : 2)], vertex ? 4 : 2, true, word);
    }
    return context3d_result(context, fvm_graphics_buffer_upload_elements(lease.owner->device,
        lease.token, start, count, bytes ? &packed[0] : 0, bytes));
}


/* EN: ByteArray is a raw little-endian wire image, independent of its cursor
 * or endian property. Its readable prefix and offset are checked first.
 * RU: ByteArray — сырой little-endian образ, независимо от позиции и endian.
 * Сначала проверить доступный префикс и смещение. */
FVM_Result upload_bytes(FVM_Context *context, GeometryLease &lease,
    const FVM_GraphicsBufferInfo &info, const FVM_Value &source,
    size_t offset, size_t start, size_t count)
{
    ByteArray *data = byte_array(context, source);
    if (!data)
    {
        return raise_error(context, NativeTypeError, "Expected geometry ByteArray", 0);
    }
    const size_t end = data->read_end < data->data.size() ? data->read_end : data->data.size();
    const size_t bytes = count * info.stride;
    if (offset > end || bytes > end - offset)
    {
        return bad_range(context);
    }
    FVM_Result result = charge(context, bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    return context3d_result(context, fvm_graphics_buffer_upload_elements(lease.owner->device,
        lease.token, start, count, bytes ? &data->data[offset] : 0, bytes));
}
}


/* [GC:] EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result create_stage3d_buffer(FVM_Object &handle, GlobalNative id,
                                 fvm_detail::vector<FVM_Value> &values, FVM_Value &out)
{
    FVM_Context *context = handle.owner;
    const bool vertex = id == NativeVertexBuffer3D;
    if (values.size() != (vertex ? 2U : 1U))
    {
        return raise_error(context, NativeArgumentError, "Wrong geometry argument count", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    for (size_t i = 0; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], IntType);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (values[0].number <= 0 ||
        (vertex && (values[1].number <= 0 || values[1].number > FVM_GRAPHICS_VERTEX_MAX_COMPONENTS)))
    {
        return bad_range(context);
    }
    const size_t elements = static_cast<size_t>(values[0].number);
    const unsigned int components = vertex ? static_cast<unsigned int>(values[1].number) : 1;
    const size_t stride = vertex ? components * 4U : 2U;
    if (elements > FVM_GRAPHICS_DEVICE_MAX_BYTES / stride)
    {
        return bad_range(context);
    }
    FVM_Result result = charge(context, elements * stride);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value value;
    result = new_library_value(context, id, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, value.object);
    value.object->indexed[LibraryFirst] = object(&handle);
    /* EN: Check after managed allocation/coercion, then transfer exactly once.
     * RU: Проверить после управляемых выделений/преобразований; передать один раз. */
    Stage3DDeviceOwner *owner = context3d_owner(handle);
    if (!owner || !owner->device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    GeometryLease *lease = new (std::nothrow) GeometryLease;
    if (!lease)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_graphics_buffer_create_typed(owner->device,
        vertex ? FVM_GRAPHICS_BUFFER_VERTEX_F32 : FVM_GRAPHICS_BUFFER_INDEX_U16,
        elements, components, &lease->token);
    if (result != FVM_OK)
    {
        delete lease;
        return context3d_result(context, result);
    }
    lease->owner = owner;
    ++owner->refs;
    value.object->resource = lease;
    value.object->release_resource = release_lease;
    out = value;
    return FVM_OK;
}


/* [GC:] EN/RU: See stage3d_private.hpp. / См. stage3d_private.hpp. */
FVM_Result call_stage3d_buffer(FVM_Object &buffer, GlobalNative id, const FVM_Value &name,
                               fvm_detail::vector<FVM_Value> &values)
{
    FVM_Context *context = buffer.owner;
    if (core_name(name, "dispose"))
    {
        if (buffer.resource)
        {
            release_lease(buffer.resource);
            buffer.resource = 0;
            buffer.release_resource = 0;
            buffer.indexed.erase(LibraryFirst);
        }
        return FVM_OK;
    }
    const bool from_bytes = core_name(name, "uploadFromByteArray");
    const size_t expected = from_bytes ? 4 : 3;
    if (values.size() != expected)
    {
        return raise_error(context, NativeArgumentError, "Wrong geometry upload argument count", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    for (size_t i = 1; i < values.size(); ++i)
    {
        const FVM_Result result = coerce(context, values[i], IntType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (values[i].number < 0)
        {
            return bad_range(context);
        }
    }
    GeometryLease *lease = static_cast<GeometryLease *>(buffer.resource);
    FVM_Object *handle = load_object(&buffer, LibraryFirst);
    if (!lease || !handle || !lease->owner->device || context3d_owner(*handle) != lease->owner)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    const size_t start = static_cast<size_t>(values[from_bytes ? 2 : 1].number);
    const size_t count = static_cast<size_t>(values[from_bytes ? 3 : 2].number);
    FVM_GraphicsBufferInfo info;
    info.struct_size = sizeof(info);
    FVM_Result result = fvm_graphics_buffer_info(lease->owner->device, lease->token, &info);
    if (result != FVM_OK)
    {
        return context3d_result(context, result);
    }
    const FVM_GraphicsBufferKind kind = id == NativeVertexBuffer3D ?
        FVM_GRAPHICS_BUFFER_VERTEX_F32 : FVM_GRAPHICS_BUFFER_INDEX_U16;
    if (info.kind != kind || start > info.elements || count > info.elements - start)
    {
        return bad_range(context);
    }
    return from_bytes ? upload_bytes(context, *lease, info, values[0],
        static_cast<size_t>(values[1].number), start, count) :
        upload_vector(context, *lease, info, values[0], start, count);
}
}
