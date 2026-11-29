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
#include "../core/table_access.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/property.h"
#include "flashvm/standard.h"
#include <cstdlib>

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


/* EN/RU: See session_named_member_data.hpp. / См. session_named_member_data.hpp. */
bool fvm_named_member_key(const FVM_Value &value, FVM_NamedMemberKey &key)
{
    if (value.type == FVM_VALUE_STRING)
    {
        key.kind = STYXRPC_CELL_PATH_NAME;
        key.index = 0;
        key.name = fvm_detail::string(value.string, fvm_value_string_size(&value));
        return true;
    }
    uint64_t index;
    if (!fvm_styxrpc_number(&value, STYXRPC_CELL_PATH_INDEX_MAX, &index))
    {
        return false;
    }
    key.kind = STYXRPC_CELL_PATH_INDEX;
    key.index = static_cast<uint32_t>(index);
    key.name = fvm_detail::string();
    return true;
}


/* EN/RU: See session_named_member_data.hpp. / См. session_named_member_data.hpp. */
FVM_NamedMemberKey fvm_named_member_ref_key(const FVM_Object &ref)
{
    FVM_NamedMemberKey key;
    const unsigned long *index = fvm_variable_ref_index(&ref);
    if (index)
    {
        key.kind = STYXRPC_CELL_PATH_INDEX;
        key.index = static_cast<uint32_t>(*index);
    }
    else
    {
        key.kind = STYXRPC_CELL_PATH_NAME;
        key.name = ref.resource_path;
    }
    return key;
}


/* EN/RU: See session_named_member_data.hpp. / См. session_named_member_data.hpp. */
StyxRpcCellPathKey fvm_named_member_wire_key(const FVM_NamedMemberKey &key)
{
    const StyxRpcCellPathKey wire = {key.kind, key.index,
        {reinterpret_cast<const unsigned char *>(key.name.data()), key.name.size()}};
    return wire;
}


/* EN: Accept ordinary own Object, Array and hybrid table data.
 * RU: Принимать обычные собственные данные Object, Array и гибридной таблицы. */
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
    if (object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT)
    {
        if (!object->accessors.empty())
        {
            return false;
        }
        for (fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator it = object->attributes.begin();
             it != object->attributes.end(); ++it)
        {
            if (it->second & ~FVM_TABLE_ACCESS_FLAGS)
            {
                return false;
            }
        }
        return true;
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


/* EN: Resolve an explicit index or an ordinary canonical decimal property.
 * RU: Разрешить явный индекс или обычное каноническое десятичное имя. */
static bool member_index(const FVM_Object &object, const FVM_NamedMemberKey &key, unsigned long &index)
{
    if (key.kind == STYXRPC_CELL_PATH_INDEX)
    {
        index = key.index;
        return true;
    }
    if (key.kind == STYXRPC_CELL_PATH_NAME && object.resource_kind == FVM_RESOURCE_PLAIN_OBJECT)
    {
        return false;
    }
    return fvm_property_terminated(key.name) && fvm_as_index(key.name.c_str(), &index);
}


/* [GC:] EN: See session_named_member_data.hpp. / RU: См. session_named_member_data.hpp. */
FVM_Result fvm_named_read_member(FVM_Context *context, FVM_Object *object, const FVM_NamedMemberKey &key, FVM_Value *out)
{
    fvm_value_undefined(out);
    unsigned long index;
    if (member_index(*object, key, index))
    {
        fvm_detail::map<unsigned long, FVM_Value>::const_iterator slot = object->indexed.find(index);
        if (slot != object->indexed.end())
        {
            *out = slot->second;
        }
        return FVM_OK;
    }
    const bool legacy = key.kind == STYXRPC_CELL_PATH_LEGACY;
    if (object->resource_kind == FVM_RESOURCE_ARRAY &&
        (key.name == "length" || (legacy &&
            fvm_property_find(context, object->accessors, key.name) != object->accessors.end())))
    {
        *out = object->resource_result;
        return FVM_OK;
    }
    const bool hybrid = object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT;
    fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator slot =
        legacy && !hybrid ? fvm_property_find(context, object->properties, key.name) :
            object->properties.find(key.name);
    if (slot != object->properties.end() && (hybrid || slot->first != "__constructor__"))
    {
        *out = slot->second;
    }
    return FVM_OK;
}


/* [GC:] EN: Write the exact own slot of a detached node, keeping VM-owned text.
 * RU: Записать точную собственную запись отделённого узла, сохранив строку во владении VM. */
static FVM_Result write_slot(FVM_Context *context, FVM_Object *object, const FVM_NamedMemberKey &key,
    bool numeric, unsigned long index, const FVM_Value &value)
{
    FVM_Value stored = value;
    FVM_Result status = fvm_validate_value(context, &value);
    if (status != FVM_OK)
    {
        return status;
    }
    if (value.type == FVM_VALUE_STRING)
    {
        status = fvm_value_to_string(context, &value, &stored);
        if (status != FVM_OK)
        {
            return status;
        }
        stored.metatable = value.metatable;
    }
    if (numeric)
    {
        object->indexed[index] = stored;
    }
    else
    {
        object->properties[key.name] = stored;
    }
    return FVM_OK;
}


/* EN: Resize a detached own-data Array. Remove existing tail entries only.
 * RU: Изменить длину отделённого Array. Удалить только существующие записи хвоста. */
static FVM_Result resize_array(FVM_Context *context, FVM_Object &object, const FVM_Value &value)
{
    uint64_t length;
    if (!fvm_styxrpc_number(&value, FVM_INT32_MAX_LONG, &length))
    {
        return fvm_styxrpc_managed_fail(context, "shared Array length must be a nonnegative Int32");
    }
    typedef fvm_detail::map<unsigned long, FVM_Value> Entries;
    for (Entries::iterator it = object.indexed.begin(); it != object.indexed.end();)
    {
        const unsigned long index = it->first;
        ++it;
        if (index >= length)
        {
            object.indexed.erase(index);
        }
    }
    fvm_value_number(&object.resource_result, static_cast<double>(length));
    return FVM_OK;
}


/* [GC:] EN: See session_named_member_data.hpp. / RU: См. session_named_member_data.hpp. */
FVM_Result fvm_named_write_member(FVM_Context *context, FVM_Object *object, const FVM_NamedMemberKey &key,
    const FVM_Value &value)
{
    if (fvm_is_variable_ref(&value))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long index = 0;
    bool numeric = member_index(*object, key, index);
    if (object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT)
    {
        if (numeric ? fvm_table_locked_index(*object, index) : fvm_table_locked_name(NULL, *object, key.name))
        {
            return fvm_styxrpc_managed_fail(context, "shared Table slot is read-only");
        }
        return write_slot(context, object, key, numeric, index, value);
    }
    bool reserved = key.kind == STYXRPC_CELL_PATH_LEGACY ?
        fvm_avm1_folded_name_equal(key.name, "__proto__") || fvm_avm1_folded_name_equal(key.name, "__constructor__") :
        key.name == "__proto__" || key.name == "__constructor__";
    if (reserved)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        if (!numeric && key.name == "length")
        {
            return resize_array(context, *object, value);
        }
        if (!numeric || index >= FVM_INT32_MAX_LONG)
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
    return key.kind == STYXRPC_CELL_PATH_LEGACY ? fvm_base_store_data(context, object, key.name, value, false) :
        write_slot(context, object, key, numeric, index, value);
}


/* EN/RU: See session_named_member_data.hpp. / См. session_named_member_data.hpp. */
bool fvm_named_delete_member(FVM_Object &object, const FVM_NamedMemberKey &key)
{
    unsigned long index;
    if (member_index(object, key, index))
    {
        return !fvm_table_locked_index(object, index) && object.indexed.erase(index);
    }
    if (fvm_table_locked_name(NULL, object, key.name))
    {
        return false;
    }
    if (object.resource_kind != FVM_RESOURCE_PLAIN_OBJECT &&
        (key.name == "__proto__" || key.name == "__constructor__" ||
            (object.resource_kind == FVM_RESOURCE_ARRAY && key.name == "length")))
    {
        return false;
    }
    return object.properties.erase(key.name);
}


/* EN/RU: See session_named_member_data.hpp. / См. session_named_member_data.hpp. */
FVM_Result fvm_named_path_frame(const void *token, const StyxRpcCellPathKey *keys, size_t count,
    unsigned char **frame, size_t *size)
{
    size_t total;
    if (!styxrpc_named_cell_path_write(token, keys, count, NULL, 0, &total))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *bytes = static_cast<unsigned char *>(malloc(total));
    if (!bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!styxrpc_named_cell_path_write(token, keys, count, bytes, total, size))
    {
        free(bytes);
        return FVM_INVALID_ARGUMENT;
    }
    *frame = bytes;
    return FVM_OK;
}
