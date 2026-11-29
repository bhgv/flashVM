/* Copyright (c) 2026 bhgv
 * EN: Access own data on a detached graph node during shared cell operations.
 * RU: Обращаться к собственным данным узла графа при работе с общей ячейкой.
 */
#include "session_named_member_data.hpp"
#include "session_methods.h"
#include "../capi/variable_refs.hpp"
#include "../core/numeric_constants.h"
#include "../core/property_key.hpp"
#include "../core/property_lookup.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/property.h"

extern "C"
{
#include "managed_values.h"
}

namespace
{
/* EN: Recognize the single intrinsic hidden Object constructor property.
 * RU: Распознать единственное встроенное скрытое свойство конструктора Object. */
bool object_data(const FVM_Object &object)
{
    if (!object.accessors.empty())
    {
        return false;
    }
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator constructor =
        object.properties.find("__constructor__");
    if (constructor == object.properties.end())
    {
        return object.attributes.empty();
    }
    return object.attributes.size() == 1 && object.attributes.begin()->first == "__constructor__" &&
        object.attributes.begin()->second == FVM_PROPERTY_DONT_ENUM &&
        constructor->second.type == FVM_VALUE_OBJECT &&
        constructor->second.object->resource_kind == FVM_RESOURCE_OBJECT_CLASS;
}


}


/* EN: Accept ordinary own Object data and undecorated Array storage.
 * RU: Принимать обычные собственные данные Object и хранилище Array без расширений. */
bool fvm_named_plain_container(const FVM_Value &value)
{
    if (value.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    const FVM_Object *object = value.object;
    if (object->metatable || !object->methods.empty() || !object->watchers.empty())
    {
        return false;
    }
    if (object->resource_kind == FVM_RESOURCE_OBJECT)
    {
        return object_data(*object);
    }
    uint64_t length;
    if (object->resource_kind != FVM_RESOURCE_ARRAY || !object->resource_result_valid ||
        !fvm_styxrpc_number(&object->resource_result, FVM_INT32_MAX_LONG, &length) ||
        !object->properties.empty())
    {
        return false;
    }
    fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator accessor = object->accessors.find("length");
    return object->accessors.size() == 1 && accessor != object->accessors.end() &&
        fvm_base_array_length_accessor(accessor->second) && object->attributes.size() == 1 &&
        object->attributes.begin()->first == "length" && object->attributes.begin()->second == FVM_PROPERTY_BUILTIN_FLAGS;
}


/* [GC:] EN: Read one own data key into out. A hole or absent key yields undefined.
 * RU: Прочитать один собственный ключ в out. Пропуск либо отсутствие даёт undefined. */
FVM_Result fvm_named_read_member(FVM_Context *context, FVM_Object *object, const fvm_detail::string &key, FVM_Value *out)
{
    fvm_value_undefined(out);
    if (object->resource_kind == FVM_RESOURCE_ARRAY &&
        fvm_property_find(context, object->accessors, key) != object->accessors.end())
    {
        *out = object->resource_result;
        return FVM_OK;
    }
    unsigned long index;
    if (fvm_property_terminated(key) && fvm_as_index(key.c_str(), &index))
    {
        fvm_detail::map<unsigned long, FVM_Value>::const_iterator slot = object->indexed.find(index);
        if (slot != object->indexed.end())
        {
            *out = slot->second;
        }
        return FVM_OK;
    }
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator slot =
        fvm_property_find(context, object->properties, key);
    if (slot != object->properties.end() && slot->first != "__constructor__")
    {
        *out = slot->second;
    }
    return FVM_OK;
}


/* [GC:] EN: Store one borrowed value on a detached candidate without invoking
 * user getters, setters or watchers. Array writes can extend logical length.
 * RU: Записать заимствованное значение в независимого кандидата без вызова
 * сторонних геттеров, сеттеров и наблюдателей. Запись в Array может увеличить длину. */
FVM_Result fvm_named_write_member(FVM_Context *context, FVM_Object *object, const fvm_detail::string &key,
    const FVM_Value &value)
{
    if (fvm_is_variable_ref(&value) || fvm_avm1_folded_name_equal(key, "__proto__") ||
        fvm_avm1_folded_name_equal(key, "__constructor__"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        unsigned long index;
        if (!fvm_property_terminated(key) || !fvm_as_index(key.c_str(), &index) || index >= FVM_INT32_MAX_LONG)
        {
            return fvm_styxrpc_managed_fail(context, "shared Array assignment needs an index below 2147483647");
        }
        FVM_Result status = fvm_array_store_own(context, object, index, value);
        if (status == FVM_OK && object->resource_result.number < static_cast<double>(index + 1))
        {
            fvm_value_number(&object->resource_result, static_cast<double>(index + 1));
        }
        return status;
    }
    return fvm_base_store_data(context, object, key, value, false);
}
