/* Copyright (c) 2026 bhgv
 * EN: Retain the ActionScript childNodes Array and synchronize it on native tree edits.
 * RU: Сохранять массив childNodes и обновлять его при правках дерева.
 */
#include "xml_internal.hpp"
#include "../base_state.hpp"

namespace fvm_xml
{
namespace
{
const char child_array_key[] = "childrenArray"; /* Private edge from node state to its exposed Array. */


/* [GC:] EN: Read the cached native view, validating its kind and owner.
 * RU: Получить сохранённый массив и проверить его тип и владельца. */
FVM_Object *cached(FVM_Object *data)
{
    FVM_Object *array = edge(data, child_array_key);
    return array && array->owner == data->owner && array->resource_kind == FVM_RESOURCE_ARRAY ? array : 0;
}
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
ChildArrayUpdate::ChildArrayUpdate(FVM_Object *data, const Slots &children) : array(cached(data))
{
    if (array)
    {
        slots = children;
    }
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
void ChildArrayUpdate::publish()
{
    if (array)
    {
        const unsigned long size = (unsigned long)slots.size();
        array->indexed.swap(slots);
        fvm_value_number(&array->resource_result, size);
    }
}


/* [GC:] EN/RU: See xml_internal.hpp. / См. xml_internal.hpp. */
FVM_Result child_array(FVM_Context *context, FVM_Object *data, FVM_Value *out)
{
    FVM_Object *array = cached(data);
    if (!array)
    {
        const FVM_Result result =
            fvm_array_create_like(context, 0, (unsigned long)data->indexed.size(), &array, true);
        if (result != FVM_OK)
        {
            return result;
        }
        array->indexed = data->indexed;
        data->properties[child_array_key] = object(array);
    }
    *out = object(array);
    return FVM_OK;
}
}
