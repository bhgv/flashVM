/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert indexed AS3 objects into a specialized Vector on the active frame.
 * RU: Преобразовать индексированные объекты AS3 в специализированный Vector в активном кадре.
 */
#include "activation.hpp"
#include "vector_value.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{


/* [GC:] EN/RU: See vector_value.hpp. / См. vector_value.hpp. */
FVM_Result VectorOperation::convert(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    const Type type = vector_type(id);
    if (count != 1)
    {
        return raise_error(script.context, NativeArgumentError, "Vector conversion expects one value",
                           FVM_AVM2_CLASS_COERCION_ARITY_ERROR);
    }
    const FVM_Value source = args[0];
    const VectorValue *original = vector_value(script.context, source);
    if (original && original->type == type)
    {
        out = source;
        return FVM_OK;
    }
    if (source.type != FVM_VALUE_OBJECT || !source.object || source.object->owner != script.context)
    {
        return raise_error(script.context, NativeTypeError, "Vector conversion requires an indexed object",
                           FVM_AVM2_COERCION_ERROR);
    }
    unsigned long length = 0;
    FVM_Result status = frame_.array_scan_length(source, length);
    if (status != FVM_OK || length > byte_array_limit(script) / sizeof(FVM_Value))
    {
        return status != FVM_OK ? status : FVM_OUT_OF_MEMORY;
    }
    status = charge_byte_array(script, length * sizeof(FVM_Value));
    FVM_Value result;
    if (status == FVM_OK)
    {
        status = new_vector(script.context, type, length, false, result);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, result.object);
    VectorValue &target = *vector_value(script.context, result);
    /* EN: Snapshot only the length. A getter or coercion can resize the source and trigger GC.
     * RU: Запомнить только длину. Геттер или приведение могут изменить источник и запустить GC. */
    fvm_detail::vector<FVM_Value> item(1);
    FVM_ValueVectorRootScope keep(script.context, item);
    for (unsigned long i = 0; i < length; ++i)
    {
        status = script.work.step();
        if (status == FVM_OK)
        {
            status = frame_.array_scan_element(source, i, item[0]);
        }
        if (status == FVM_OK)
        {
            status = element(type, item[0]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        target.elements.set(i, item[0]);
    }
    out = result;
    return FVM_OK;
}
}
