/* Copyright (c) 2027 bhgv
 * [GC:] EN: Private numeric Matrix storage for owner-local FRE calls.
 * RU: Закрытые числовые слоты Matrix для локальных вызовов FRE.
 */
#ifndef FVM_FRE_MATRIX_HPP
#define FVM_FRE_MATRIX_HPP
#include "fre_collections.hpp"
#include "../avm2/matrix.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/property.h"

namespace fvm_fre
{
enum { MatrixSlots = 6 }; /* AS3 affine fields / Аффинные поля AS3. */


/* [GC:] EN: Check all six slots and shadows before updating the selected
 * fields. Accessor, watcher and method substitution never dispatch script.
 * RU: Проверить слоты и затенение до изменения выбранных полей. Подмена
 * аксессора, наблюдателя или метода не вызывает скрипт. */
inline FREResult matrix_fields(const FVM_Object &matrix, unsigned writes)
{
    for (unsigned i = 0; i < MatrixSlots; ++i)
    {
        const char *name = fvm_avm2::matrix_field_name(i);
        const FVM_Value *value = matrix.indexed.get(i);
        const unsigned flags = matrix.attributes.get_entry(name) ? matrix.attributes.get_entry(name)->second : 0U;
        if (matrix.properties.get(name) || matrix.accessors.get_entry(name) || matrix.watchers.get_entry(name) ||
            matrix.methods.find(name) != matrix.methods.end() || (flags & ~FVM_PROPERTY_VALID_FLAGS))
        {
            return FRE_ILLEGAL_STATE;
        }
        if (!value || value->metatable || !coordinate_value(*value))
        {
            return FRE_TYPE_MISMATCH;
        }
        if ((writes & (1U << i)) && (flags & FVM_PROPERTY_READ_ONLY))
        {
            return FRE_READ_ONLY;
        }
    }
    return FRE_OK;
}


/* [GC:] EN: Read count checked numbers into an array of at least count cells.
 * RU: Прочитать count проверенных чисел в массив минимум из count ячеек. */
inline FREResult matrix_numbers(Frame &frame, unsigned count, FREObject args[], double *values)
{
    for (unsigned i = 0; i < count; ++i)
    {
        const FVM_Value *arg = frame.find(args[i]);
        if (!arg || arg->metatable || !coordinate_value(*arg))
        {
            return arg ? FRE_TYPE_MISMATCH : FRE_INVALID_OBJECT;
        }
        values[i] = arg->number;
    }
    return FRE_OK;
}


/* [GC:] EN: Reserve coefficient, token and root cells before creating a
 * typed object. Keep a transient root until the frame owns the result.
 * RU: Зарезервировать коэффициенты, токен и корень до создания объекта.
 * Держать временный корень, пока результат не перейдёт в кадр. */
inline FREResult store_matrix(Frame &frame, FVM_ExecutionWorkScope &work, const FVM_Affine &values, FREObject *out)
{
    if (frame.available < (MatrixSlots+2U)*sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    FVM_Value value;
    FVM_Result status = work.step(MatrixSlots);
    if (status == FVM_OK)
    {
        status = fvm_avm2::new_matrix_value(frame.owner,values,value);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner,value.object);
    const FREResult stored = frame.store(value,out,true);
    if (stored == FRE_OK)
    {
        frame.available -= MatrixSlots*sizeof(FVM_Value);
    }
    return stored;
}
}
#endif
