/* Copyright (c) 2026 bhgv
 * [GC:] EN: Check that numeric index acceleration cannot bypass Array descriptors or replace references.
 * RU: Проверить защиту дескрипторов Array и ссылок при ускоренном доступе по числовому индексу.
 */
#include "../src/avm2/numeric_index.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/standard/base_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "flashvm/property.h"
#include <cstdio>
#include <limits>

namespace
{
using namespace fvm_avm2;
using fvm_movieclip_storage::number;
using fvm_movieclip_storage::object;


/* EN: Reject non-indices and length changes before either read or write touches the receiver.
 * RU: Отказать на неверном индексе или росте длины до чтения либо записи элемента. */
bool boundaries(FVM_Object *owner)
{
    const double invalid[] = {-1, 0.25, 3, 4294967295.0, std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()};
    if (!sequence_write(owner, -0.0, 17))
    {
        return false;
    }
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i)
    {
        if (sequence_read(owner, invalid[i]) || sequence_write(owner, invalid[i], 9))
        {
            return false;
        }
    }
    const double *zero = sequence_read(owner, 0);
    return zero && *zero == 17;
}


/* [GC:] EN: Check slot guards separately from the receiver checks made once at native entry.
 * RU: Проверить защиту ячеек отдельно от однократной проверки получателя при входе. */
bool array_guards(FVM_Context *context)
{
    FVM_Object *array = 0;
    if (fvm_array_create_like(context, 0, 3, &array, true) != FVM_OK)
    {
        return false;
    }
    FVM_ObjectRootScope root(context, array);
    const FVM_Value receiver = object(array);
    array->indexed[0] = number(0);
    array->indexed[1] = receiver;
    if (!numeric_sequence(context, receiver) || !boundaries(array) ||
        sequence_write(array, 1, 9) || array->indexed[1].object != array ||
        sequence_read(array, 2) || sequence_write(array, 2, 9) || array->indexed.size() != 2)
    {
        return false;
    }
    array->indexed[0].metatable = array;
    if (sequence_read(array, 0) || sequence_write(array, 0, 9))
    {
        return false;
    }
    array->indexed[0].metatable = 0;
    array->watchers["0"] = array;
    if (numeric_sequence(context, receiver))
    {
        return false;
    }
    array->watchers.clear();
    array->attributes["0"] = FVM_PROPERTY_READ_ONLY;
    if (numeric_sequence(context, receiver))
    {
        return false;
    }
    array->attributes.erase("0");
    array->properties["length"] = number(1);
    if (numeric_sequence(context, receiver))
    {
        return false;
    }
    array->properties.clear();
    array->metatable = array;
    return !numeric_sequence(context, receiver);
}


/* [GC:] EN: Exercise both a fixed Number vector and a reference vector.
 * RU: Проверить фиксированный Vector чисел и Vector ссылок. */
bool vector_guards(FVM_Context *context)
{
    FVM_Value vector;
    if (new_vector(context, VectorNumberType, 3, true, vector) != FVM_OK ||
        !numeric_sequence(context, vector) || !boundaries(vector.object))
    {
        return false;
    }
    return new_vector(context, VectorObjectType, 3, false, vector) == FVM_OK && !numeric_sequence(context, vector);
}
}


/* EN: Install standard Array descriptors in an isolated runtime and exercise both guards.
 * RU: Установить штатные дескрипторы Array в отдельной среде и проверить оба контейнера. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        array_guards(context) && vector_guards(context);
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    std::puts(ok ? "PASS numeric sequence guards" : "FAIL numeric sequence guards");
    return ok ? 0 : 1;
}
