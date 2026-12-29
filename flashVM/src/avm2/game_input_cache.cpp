/* Copyright (c) 2026 bhgv
 * [GC:] EN: GameInputDevice cached samples, native ring to endian-aware ByteArray.
 * RU: Кэш выборок GameInputDevice: нативное кольцо в ByteArray с порядком байтов.
 */
#include "game_input_cache.hpp"
#include "game_input_objects.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "vector_value.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "abc_ids.h"
#include "game_input_ids.h"
#include "../core/game_input_registry.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/execution_work_scope.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cstring>
#include <limits>

namespace fvm_avm2
{
namespace
{
/* EN: Resolve an exact counted ID against copied device descriptors.
 * RU: Сопоставить точный ID с копиями описаний устройства. */
bool control_index(FVM_Object &device, const FVM_Value &id, unsigned int &index)
{
    if (id.type != FVM_VALUE_STRING || !id.string)
    {
        return false;
    }
    const size_t length = fvm_value_string_size(&id);
    const unsigned int count = static_cast<unsigned int>(load_slot(&device, GameDeviceCount).number);
    for (unsigned int i = 0; i < count; ++i)
    {
        FVM_Object *control = load_object(&device, GameDeviceControlFirst + i);
        const FVM_Value key = load_slot(control, GameControlId);
        if (length == fvm_value_string_size(&key) && !std::memcmp(id.string, key.string, length))
        {
            index = i;
            return true;
        }
    }
    return false;
}


/* [GC:] EN: Start a fresh ring after all coercion and validation.
 * RU: Запустить новое кольцо после преобразования и проверки. */
FVM_Result start(FVM_Object &device, const FVM_Value *args)
{
    FVM_Context *context = device.owner;
    FVM_Value samples = args[0];
    const FVM_Result converted = coerce(context, samples, IntType);
    if (converted != FVM_OK)
    {
        return converted;
    }
    if (!game_device_enabled(device))
    {
        return raise_error(context, NativeIOError, "GameInput device is disabled", 0);
    }
    if (samples.number <= 0)
    {
        return raise_error(context, NativeRangeError, "GameInput sample count out of range", FVM_AVM2_GAME_INPUT_INDEX_ERROR);
    }
    if (args[1].type == FVM_VALUE_NULL || args[1].type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeArgumentError, "GameInput control IDs required", 0);
    }
    VectorValue *controls = vector_value(context, args[1]);
    if (!controls || controls->type != VectorStringType)
    {
        return raise_error(context, NativeTypeError, "Expected Vector.<String>", FVM_AVM2_COERCION_ERROR);
    }
    const size_t width = controls->elements.size();
    if (!width || width > FVM_GAME_INPUT_MAX_CONTROLS)
    {
        return raise_error(context, NativeArgumentError, "GameInput control list size out of range", 0);
    }
    unsigned int indices[FVM_GAME_INPUT_MAX_CONTROLS];
    for (size_t i = 0; i < width; ++i)
    {
        if (!control_index(device, controls->elements[i], indices[i]))
        {
            return raise_error(context, NativeArgumentError, "Unknown GameInput control ID", 0);
        }
    }
    const FVM_Result status = fvm_game_input_cache_start(context, game_device_handle(device),
        static_cast<unsigned int>(samples.number), static_cast<unsigned int>(width), indices);
    return status == FVM_OUT_OF_MEMORY ?
        raise_error(context, NativeMemoryError, "GameInput cache exceeds memory limit", 0) : status;
}


/* EN: Encode independent first row and subsequent unchanged-value NaNs.
 * RU: Кодировать независимую первую строку и NaN неизменившихся значений. */
void encode(const FVM_GameInputCacheView &view, bool little, unsigned char *out)
{
    const double *previous = 0;
    for (unsigned int i = 0; i < view.count; ++i)
    {
        const double *row = view.values + ((view.oldest + i) % view.capacity) * view.width;
        for (unsigned int j = 0; j < view.width; ++j)
        {
            const double value = previous && row[j] == previous[j] ?
                std::numeric_limits<double>::quiet_NaN() : row[j];
            uint64_t bits = 0;
            std::memcpy(&bits, &value, sizeof(bits));
            write_byte_word(out, sizeof(bits), little, bits);
            out += sizeof(bits);
        }
        previous = row;
    }
}


/* EN: Publish complete encoded bytes under a short backing lock, preserving
 * old contents and cursor on failure. No guest calls while holding the lock.
 * RU: Опубликовать готовые байты под кратким lock, сохранив данные и курсор
 * при ошибке. Без гостевых вызовов под lock. */
FVM_Result store_rows(FVM_Context *context, ByteArray &bytes, bool append,
    const FVM_GameInputCacheView &view)
{
    if (sizeof(double) != sizeof(uint64_t) || !std::numeric_limits<double>::is_iec559)
    {
        return FVM_UNSUPPORTED;
    }
    bytes.domain_subscribed();
    ByteArrayWriteAccess access(bytes);
    const size_t prefix = append ? access.data().size() : 0;
    const size_t payload = static_cast<size_t>(view.count) * view.width * sizeof(uint64_t);
    if (append && !payload)
    {
        bytes.position = prefix;
        return FVM_OK;
    }
    const size_t limit = byte_array_limit(context);
    if (prefix > limit || payload > limit - prefix)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_ExecutionWorkScope work(context);
    Bytes replacement;
    FVM_Result status = resize_amf_bytes(work, replacement, prefix + payload, limit);
    if (status != FVM_OK)
    {
        return status;
    }
    if (prefix)
    {
        std::memcpy(replacement.begin(), access.data().begin(), prefix);
    }
    if (payload)
    {
        encode(view, bytes.little, replacement.begin() + prefix);
    }
    status = access.replace(context, replacement);
    if (status == FVM_OK)
    {
        bytes.position = prefix + payload;
    }
    return status;
}


/* [GC:] EN: Drain rows only after successful output; accept optional append.
 * RU: Извлечь строки только после успешной записи; поддержать append. */
FVM_Result get(FVM_Object &device, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = device.owner;
    if (args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(context, NativeArgumentError, "GameInput output ByteArray required", 0);
    }
    ByteArray *bytes = byte_array(context, args[0]);
    if (!bytes)
    {
        return raise_error(context, NativeTypeError, "Expected ByteArray", FVM_AVM2_COERCION_ERROR);
    }
    FVM_ObjectRootScope root(context, args[0].object);
    FVM_Value append;
    fvm_value_boolean(&append, 0);
    if (count == 2)
    {
        append = args[1];
        const FVM_Result converted = coerce(context, append, BooleanType);
        if (converted != FVM_OK)
        {
            return converted;
        }
    }
    FVM_GameInputCacheView view;
    const FVM_GameInputHandle handle = game_device_handle(device);
    if (fvm_game_input_cache_view(context, handle, view) != FVM_OK)
    {
        return raise_error(context, NativeIOError, "GameInput device is disabled", 0);
    }
    const FVM_Result status = store_rows(context, *bytes, append.boolean != 0, view);
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeRangeError, "GameInput output ByteArray range", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    if (status == FVM_OK)
    {
        fvm_game_input_cache_clear(context, handle);
        fvm_value_number(&out, view.count);
    }
    return status;
}
}


/* EN/RU: Contract/Договор — game_input_cache.hpp. */
size_t game_input_cache_arity(const FVM_Value &name)
{
    if (core_name(name, "startCachingSamples"))
    {
        return 2;
    }
    if (core_name(name, "getCachedSamples"))
    {
        return 1;
    }
    return core_name(name, "stopCachingSamples") ? 0 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: Contract/Договор — game_input_cache.hpp. */
FVM_Result call_game_input_cache(FVM_Object &device, const FVM_Value &name,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    const size_t minimum = game_input_cache_arity(name);
    if (minimum == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (count < minimum || count > (minimum == 1 ? 2 : minimum))
    {
        return raise_error(device.owner, NativeArgumentError, "GameInput cache argument count", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_ObjectRootScope root(device.owner, &device);
    if (minimum == 1)
    {
        return get(device, count, args, out);
    }
    fvm_value_undefined(&out);
    if (minimum == 2)
    {
        return start(device, args);
    }
    const FVM_Result status = fvm_game_input_cache_stop(device.owner, game_device_handle(device));
    return status == FVM_UNSUPPORTED ?
        raise_error(device.owner, NativeError, "GameInput device is disabled", 0) : status;
}
}
