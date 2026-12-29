/* Copyright (c) 2026 bhgv
 * [GC:] EN: Splice typed Vector storage and preserve removed values across AS3 coercions.
 * RU: Заменять диапазон в Vector и удерживать удалённые значения при приведениях AS3.
 */
#include "activation.hpp"
#include "vector_value.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../core/object_root_scope.hpp"
#include <algorithm>

namespace fvm_avm2
{
namespace
{


/* EN: Replace removed slots at first with inserted default values. The caller
 * has bounded and charged the new size. No guest code runs while moving the tail.
 * RU: Заменить removed ячеек с first на inserted начальных значений. Размер
 * проверен и учтён вызывающим кодом. Перенос хвоста не исполняет код скрипта. */
void open_gap(VectorValue &vector, size_t first, size_t removed, size_t inserted)
{
    fvm_detail::vector<FVM_Value> &items = vector.elements;
    const size_t length = items.size();
    const size_t tail = first + removed;
    if (inserted > removed)
    {
        items.resize(length - removed + inserted);
        if (tail < length)
        {
            std::copy_backward(items.begin() + tail, items.begin() + length, items.end());
        }
    }
    else if (inserted < removed)
    {
        if (tail < length)
        {
            std::copy(items.begin() + tail, items.end(), items.begin() + first + inserted);
        }
        items.resize(length - removed + inserted);
    }
    if (inserted)
    {
        FVM_Value initial;
        if (vector_reference_elements(vector.type))
        {
            default_value(ObjectType, initial);
        }
        else
        {
            fvm_value_number(&initial, 0);
        }
        std::fill(items.begin() + first, items.begin() + first + inserted, initial);
    }
}
}


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result VectorOperation::edit(VectorValue &vector, bool insert, size_t count,
                                 const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    if (count != (insert ? 2U : 1U))
    {
        return raise_error(script.context, NativeArgumentError, "Wrong Vector edit argument count",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(script.context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
    }
    FVM_Result status = frame_.coerce_operand(values[0], IntType, FVM_AVM2_NO_CLASS);
    if (status == FVM_OK && insert)
    {
        status = element(vector.type, values[1]);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    /* EN: Conversions may reenter, resize or freeze the vector. Recheck
     * everything afterwards. No guest calls while the gap is open.
     * RU: Приведения могут изменить длину или fixed при повторном входе.
     * Перепроверить после них. Во время сдвига гостевые вызовы запрещены. */
    if (vector.fixed)
    {
        return raise_error(script.context, NativeRangeError, "Cannot change fixed Vector length",
            FVM_AVM2_VECTOR_FIXED_ERROR);
    }
    const size_t length = vector.elements.size();
    const double index = values[0].number < 0 ? length + values[0].number : values[0].number;
    if (!insert && (index < 0 || index >= length))
    {
        return raise_error(script.context, NativeRangeError, "Vector index out of range",
            FVM_AVM2_VECTOR_INDEX_ERROR);
    }
    const size_t first = index < 0 ? 0 : index > length ? length : static_cast<size_t>(index);
    const size_t limit = byte_array_limit(script) / sizeof(FVM_Value);
    if (length > limit || (insert && length == limit))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t changed = insert && length == vector.elements.capacity() ? length + 1 :
        length - first + (insert ? 1 : 0);
    status = charge_byte_array(script, changed * sizeof(FVM_Value));
    if (status != FVM_OK)
    {
        return status;
    }
    if (insert)
    {
        open_gap(vector, first, 0, 1);
        vector.elements[first] = values[1];
        fvm_value_undefined(&out);
    }
    else
    {
        out = vector.elements[first];
        open_gap(vector, first, 1, 0);
    }
    return FVM_OK;
}


/* [GC:] EN: Use the rooted receiver vector and count arguments in args.
 * Return removed entries in a new variable-length Vector via out. Like AVM+,
 * convert inserted items after making space, propagating conversion errors.
 * RU: Использовать удерживаемый vector и count аргументов args. Вернуть
 * удалённые элементы в новом Vector переменной длины через out. Как в AVM+,
 * приводить значения после сдвига элементов и передавать ошибки приведений. */
FVM_Result VectorOperation::splice(VectorValue &vector, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    if (count < 2)
    {
        return raise_error(script.context, NativeArgumentError, "Vector.splice expects start and deleteCount",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(script.context, values);
    for (size_t i = 0; i < 2; ++i)
    {
        values[i] = args[i];
        const FVM_Result converted = frame_.coerce_operand(values[i], NumberType, FVM_AVM2_NO_CLASS);
        if (converted != FVM_OK)
        {
            return converted;
        }
    }
    /* EN: AVM+ VectorImpl.as clamps deleteCount relative to the remaining suffix.
     * RU: В VectorImpl.as AVM+ значение deleteCount отсчитывается от оставшегося хвоста. */
    const size_t length = vector.elements.size();
    const size_t first = vector_clamp(values[0].number, length);
    const size_t removed = vector_clamp(values[1].number, length - first);
    const size_t inserted = count - 2;
    const size_t limit = byte_array_limit(script) / sizeof(FVM_Value);
    if (length > limit || inserted > limit - (length - removed))
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t next = length - removed + inserted;
    const size_t changed = next > vector.elements.capacity() ? next :
        inserted == removed ? inserted : std::max(length, next) - first;
    FVM_Result status = charge_byte_array(script, removed * sizeof(FVM_Value));
    if (status == FVM_OK)
    {
        status = charge_byte_array(script, changed * sizeof(FVM_Value));
    }
    FVM_Value result;
    if (status == FVM_OK)
    {
        status = new_vector(script.context, vector.type, removed, false, result);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, result.object);
    VectorValue &deleted = *vector_value(script.context, result);
    for (size_t i = 0; i < removed; ++i)
    {
        deleted.elements[i] = vector.elements[first + i];
    }
    /* EN: AVM+ VectorClass-impl.h documents the legacy splice exception to
     * fixed-length checks. The receiver keeps its fixed flag after resizing.
     * RU: В VectorClass-impl.h AVM+ описано исключение splice из проверки
     * фиксированной длины. После изменения размера признак fixed сохраняется. */
    open_gap(vector, first, removed, inserted);
    for (size_t i = 0; i < inserted; ++i)
    {
        values[0] = args[i + 2];
        status = element(vector.type, values[0]);
        if (status != FVM_OK)
        {
            return status;
        }
        /* EN: valueOf can resize the receiver or reallocate its storage.
         * RU: valueOf может изменить длину или переместить хранилище получателя. */
        if (first + i >= vector.elements.size())
        {
            return raise_error(script.context, NativeRangeError, "Vector index out of range",
                               FVM_AVM2_VECTOR_INDEX_ERROR);
        }
        vector.elements[first + i] = values[0];
    }
    out = result;
    return FVM_OK;
}
}
