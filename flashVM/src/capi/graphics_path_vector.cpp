/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shared native transactional append for live GraphicsPath vectors.
 * RU: Общий нативный транзакционный append для живых векторов GraphicsPath.
 */
#include "flashvm/graphics_path.h"
#include "flashvm/swf.h"
#include "../avm2/vector_value.hpp"
#include "../avm2/byte_array.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/numeric_constants.h"
#include <algorithm>
#include <new>

namespace
{
using namespace fvm_avm2;

/* EN: Borrow an exact typed vector without getters or coercion.
 * RU: Заимствовать вектор точного типа без геттеров и приведения. */
VectorValue *typed_vector(FVM_Context *context, FVM_Object *object, Type expected)
{
    FVM_Value value;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = object;
    VectorValue *vector = vector_value(context, value);
    return vector && vector->type == expected ? vector : 0;
}


/* EN: Bound both vector size and actual growth by the native memory limit.
 * RU: Ограничить размер и фактический рост вектора нативным лимитом памяти. */
size_t limit(FVM_Context *context, size_t bound)
{
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    const unsigned long bytes = std::min(configured ? configured :
        static_cast<unsigned long>(FVM_SWF_DEFAULT_LIMIT), FVM_UINT32_MASK);
    return std::min(bound, static_cast<size_t>(bytes / sizeof(FVM_Value)));
}


/* EN: Geometric growth avoids reallocation for every path command.
 * RU: Геометрический рост исключает перевыделение на каждую команду пути. */
size_t target_capacity(const VectorValue &vector, size_t length, size_t bound)
{
    const size_t capacity = vector.elements.capacity();
    if (length <= capacity)
    {
        return capacity;
    }
    const size_t growth = std::min(bound - capacity, std::max(capacity / 2, static_cast<size_t>(8)));
    return std::max(length, capacity + growth);
}


/* EN: Charge the same bytes as Vector resize on allocation or append.
 * RU: Списать те же байты, что resize Vector при выделении или добавлении. */
size_t charge_size(const VectorValue &vector, size_t length)
{
    return (length > vector.elements.capacity() ? length : length - vector.elements.size()) *
        sizeof(FVM_Value);
}
}


/* [GC:] EN/RU: See graphics_path.h. / См. graphics_path.h. */
extern "C" FVM_Result fvm_graphics_path_vector_append(FVM_Context *context,
    FVM_Object *commands, FVM_Object *data, long selector, const double *coordinates,
    size_t coordinate_count, unsigned int swf_version)
try
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    VectorValue *command_vector = typed_vector(context, commands, VectorIntType);
    VectorValue *data_vector = typed_vector(context, data, VectorNumberType);
    if (!command_vector || !data_vector || command_vector->fixed ||
        (coordinate_count && data_vector->fixed))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result valid = fvm_graphics_path_validate_command(selector, coordinates, coordinate_count, swf_version);
    if (valid != FVM_OK)
    {
        return valid;
    }
    const size_t command_limit = limit(context, FVM_GRAPHICS_PATH_MAX_COMMANDS);
    const size_t data_limit = limit(context, FVM_GRAPHICS_PATH_MAX_COORDINATES);
    if (command_vector->elements.size() >= command_limit ||
        data_vector->elements.size() > data_limit ||
        coordinate_count > data_limit - data_vector->elements.size())
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t new_commands = command_vector->elements.size() + 1;
    const size_t new_data = data_vector->elements.size() + coordinate_count;

    /* EN: Copy at most six operands before allocating (including ignored wide fields).
     * RU: Копировать не более шести операндов до выделения (включая игнорируемые wide). */
    FVM_Value copied[6], command;
    for (size_t i = 0; i < coordinate_count; ++i)
    {
        fvm_value_number(copied + i, coordinates[i]);
    }
    fvm_value_number(&command, static_cast<double>(selector));

    /* EN: Join active execution work; reserve both buffers before publication.
     * RU: Использовать активный бюджет; зарезервировать оба буфера до публикации. */
    FVM_ExecutionWorkScope work(context);
    FVM_Result result = charge_byte_array(work, charge_size(*command_vector, new_commands));
    if (result == FVM_OK)
    {
        result = charge_byte_array(work, charge_size(*data_vector, new_data));
    }
    if (result != FVM_OK)
    {
        return result;
    }
    command_vector->elements.reserve(target_capacity(*command_vector, new_commands, command_limit));
    data_vector->elements.reserve(target_capacity(*data_vector, new_data, data_limit));

    /* EN: No allocations remain; numeric values are trivially copied.
     * RU: Выделений больше нет; численные значения просто копируются. */
    command_vector->elements.push_back(command);
    for (size_t i = 0; i < coordinate_count; ++i)
    {
        data_vector->elements.push_back(copied[i]);
    }
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
