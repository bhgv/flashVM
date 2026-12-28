/* Copyright (c) 2026 bhgv
 * [GC:] EN: FP11.5 compare-and-swap semantics for owner-local ByteArray storage.
 * Shared backing requires its own access/safepoint protocol before use here.
 * RU: Семантика compare-and-swap FP11.5 для локальной ByteArray.
 * Для общей памяти потребуется отдельный протокол доступа/точек безопасности.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_ids.h"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include <algorithm>
#include <cstring>
#include <climits>

namespace fvm_avm2
{

/* EN: Recognize exact public CAS names, independent of active profile.
 * RU: Распознать точные публичные имена CAS независимо от профиля. */
bool byte_array_atomic_member(const FVM_Value &key)
{
    return core_name(key, "atomicCompareAndSwapIntAt") || core_name(key, "atomicCompareAndSwapLength");
}


/* EN: Require FP11.5 in the current caller; report public arity or no-method marker.
 * RU: Требовать FP11.5 вызывающего; вернуть арность либо признак отсутствия. */
size_t byte_array_atomic_arity(FVM_Context *context, const FVM_Value &key)
{
    if (!context || !caller_api_at_least(context, FVM_AVM2_API_FP11_5))
    {
        return FVM_AVM2_NO_METHOD;
    }
    if (core_name(key, "atomicCompareAndSwapIntAt"))
    {
        return 3;
    }
    return core_name(key, "atomicCompareAndSwapLength") ? 2 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Coerce all signed-int args before examining storage, so guest conversion
 * cannot invalidate a previously observed pointer or length. On mismatch return prior
 * value with no mutation. The backing buffer is exclusively owned by this VM.
 * RU: Привести все int-аргументы до чтения буфера; гостевое преобразование не может
 * инвалидировать ранее прочитанный указатель или длину. При несовпадении вернуть
 * прежнее значение без изменения. Буфер принадлежит только текущей VM. */
FVM_Result ByteArrayOperation::atomic(ByteArray &bytes, const FVM_Value &key, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Context *context = script.context;
    const size_t arity = byte_array_atomic_arity(context, key);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return raise_error(context, NativeReferenceError, "ByteArray atomic member requires FP11.5", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (count != arity)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of ByteArray atomic arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    int32_t values[3];
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value coerced = args[i];
        const FVM_Result status = frame_.coerce_operand(coerced, IntType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        values[i] = static_cast<int32_t>(coerced.number);
    }
    if (arity == 3)
    {
        if (values[0] < 0 || values[0] % 4 != 0)
        {
            return raise_error(context, NativeArgumentError, "ByteArray atomic index must be nonnegative and aligned", 2004);
        }
        const size_t index = static_cast<size_t>(values[0]);
        if (bytes.data.size() < 4U || index > bytes.data.size() - 4U)
        {
            return raise_error(context, NativeRangeError, "ByteArray atomic index outside storage", FVM_AVM2_BYTES_RANGE_ERROR);
        }
        // EN: CAS uses native int32 layout, not the per-facade stream endian.
        // RU: CAS использует нативное представление int32, не endian потока.
        int32_t previous = 0;
        std::memcpy(&previous, bytes.data.begin() + index, 4);
        if (previous == values[1])
        {
            std::memcpy(bytes.data.begin() + index, &values[2], 4);
        }
        fvm_value_number(&out, static_cast<double>(previous));
        return FVM_OK;
    }
    const size_t prior = bytes.data.size();
    if (prior > static_cast<size_t>(INT32_MAX))
    {
        return raise_error(context, NativeRangeError, "ByteArray atomic length exceeds signed range", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    if (values[0] == static_cast<int32_t>(prior))
    {
        if (values[1] < 0)
        {
            return raise_error(context, NativeRangeError, "Negative ByteArray atomic length", FVM_AVM2_BYTES_RANGE_ERROR);
        }
        const size_t size = static_cast<size_t>(values[1]);
        const FVM_Result status = resize_byte_array(script, bytes, size);
        if (status != FVM_OK)
        {
            return status;
        }
        bytes.position = std::min(bytes.position, size);
    }
    fvm_value_number(&out, static_cast<double>(prior));
    return FVM_OK;
}
}
