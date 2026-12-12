/* Copyright (c) 2026 bhgv
 * EN: Query, copy and iterate own entries of an ActionScript hybrid Table.
 * RU: Поиск, копирование и обход собственных записей гибридного Table в ActionScript.
 */
#include "table_methods.hpp"
#include "limbo_values.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/property_key.hpp"
#include "../core/property_lookup.hpp"
#include "flashvm/execution.h"
#include "flashvm/property.h"
#include "flashvm/table.h"
#include <new>

namespace
{

#define TABLE_KEY_LIMIT 4294967295.0 /* Exclusive index limit and default end of a slice. */
#define TABLE_CALLBACK_BASE 7400UL /* First stable ID for the Table prototype on worker graphs. */

typedef fvm_detail::map<unsigned long, FVM_Value> NumericSlots;
typedef fvm_detail::map<fvm_detail::string, FVM_Value> NamedSlots;
typedef fvm_detail::map<fvm_detail::string, FVM_AccessorEntry> Accessors;


/* EN: Accept an exact nonnegative index or the exclusive range endpoint.
 * RU: Принять точный неотрицательный индекс либо исключающую границу диапазона. */
bool index_argument(const FVM_Value &value, unsigned long &index)
{
    if (value.type != FVM_VALUE_NUMBER || !(value.number >= 0 && value.number <= TABLE_KEY_LIMIT))
    {
        return false;
    }
    index = static_cast<unsigned long>(value.number);
    return value.number == static_cast<double>(index);
}


/* EN: Check one own key without resolving live bindings or consulting prototypes.
 * RU: Проверить один собственный ключ без чтения живых привязок и прототипов. */
FVM_Result contains(FVM_Context *context, FVM_Object *table, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    if (!table || table->owner != context || argc != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bool present = false;
    if (args[0].type == FVM_VALUE_STRING)
    {
        fvm_detail::string key;
        FVM_Result status = fvm_property_key(args[0].string, fvm_value_string_size(args), key);
        if (status != FVM_OK)
        {
            return status;
        }
        present = fvm_property_find(context, table->properties, key) != table->properties.end() ||
            fvm_property_find(context, table->accessors, key) != table->accessors.end();
    }
    else
    {
        unsigned long index;
        present = index_argument(args[0], index) && static_cast<double>(index) < TABLE_KEY_LIMIT &&
            table->indexed.find(index) != table->indexed.end();
    }
    fvm_value_boolean(out, present);
    return FVM_OK;
}


/* [GC:] EN: Return a fresh Array of own keys, including live slots, without reading any value.
 * RU: Вернуть новый Array собственных ключей, включая живые слоты, без чтения значений. */
FVM_Result keys(FVM_Context *context, FVM_Object *table, unsigned argc, const FVM_Value *, FVM_Value *out, void *)
{
    if (!table || table->owner != context || argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        const size_t count = table->indexed.size() + table->properties.size() + table->accessors.size();
        if (count > FVM_EXEC_MAX_LITERAL_ENTRIES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        fvm_detail::vector<FVM_Value> values;
        values.resize(count);
        size_t used = 0;
        for (NumericSlots::const_iterator it = table->indexed.begin(); it != table->indexed.end(); ++it)
        {
            fvm_value_number(&values[used++], static_cast<double>(it->first));
        }
        for (NamedSlots::const_iterator it = table->properties.begin(); it != table->properties.end(); ++it)
        {
            FVM_Result status = fvm_value_string_bytes(&values[used++], it->first.data(), it->first.size());
            if (status != FVM_OK)
            {
                return status;
            }
        }
        for (Accessors::const_iterator it = table->accessors.begin(); it != table->accessors.end(); ++it)
        {
            if (table->properties.find(it->first) == table->properties.end())
            {
                FVM_Result status = fvm_value_string_bytes(&values[used++], it->first.data(), it->first.size());
                if (status != FVM_OK)
                {
                    return status;
                }
            }
        }
        return fvm_exec_literal_array(context, static_cast<unsigned>(used), used ? values.begin() : 0, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Return a shallow Table for the half-open numeric key range. Holes and keys survive.
 * RU: Вернуть поверхностную копию полуоткрытого диапазона числовых ключей. Ключи и пропуски сохраняются. */
FVM_Result slice(FVM_Context *context, FVM_Object *table, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    unsigned long first = 0;
    unsigned long end = static_cast<unsigned long>(TABLE_KEY_LIMIT);
    if (!table || table->owner != context || argc > 2 ||
        (argc && !index_argument(args[0], first)) || (argc == 2 && !index_argument(args[1], end)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *copy = 0;
    FVM_Result status = fvm_table_new(context, &copy);
    FVM_ObjectRootScope root(context, copy);
    for (NumericSlots::const_iterator it = table->indexed.begin(); status == FVM_OK && it != table->indexed.end(); ++it)
    {
        const unsigned long index = it->first;
        if (index >= first && index < end)
        {
            FVM_Value value;
            status = fvm_table_get_index(context, table, index, &value);
            if (status == FVM_OK)
            {
                status = fvm_table_set_index(context, copy, index, &value);
            }
        }
    }
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = copy;
    }
    return status;
}


/* [GC:] EN: Read the next retained key and its current value. Skip entries deleted after creation.
 * RU: Прочитать следующий сохранённый ключ и его текущее значение, пропуская удалённые записи. */
FVM_Result next(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *, FVM_Value *out, void *owner)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *state = static_cast<FVM_Object *>(owner);
    FVM_Object *table = state->indexed[0].object;
    FVM_Object *snapshot = state->indexed[1].object;
    FVM_Value &cursor = state->indexed[2];
    unsigned long index = static_cast<unsigned long>(cursor.number);
    fvm_value_undefined(out);
    while (index < snapshot->indexed.size())
    {
        FVM_Value pair[2];
        FVM_Result status = fvm_table_get_index(context, snapshot, index, &pair[0]);
        FVM_Value present;
        if (status == FVM_OK)
        {
            status = contains(context, table, 1, pair, &present, 0);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (present.boolean)
        {
            status = pair[0].type == FVM_VALUE_NUMBER ?
                fvm_table_get_index(context, table, static_cast<unsigned long>(pair[0].number), &pair[1]) :
                fvm_object_get_bytes(context, table, pair[0].string, fvm_value_string_size(pair), &pair[1]);
            if (status == FVM_OK)
            {
                status = fvm_exec_literal_array(context, 2, pair, out);
            }
            if (status == FVM_OK)
            {
                fvm_value_number(&cursor, static_cast<double>(index + 1));
            }
            return status;
        }
        ++index;
    }
    fvm_value_number(&cursor, static_cast<double>(index));
    return FVM_OK;
}


/* [GC:] EN: Return a local iterator retaining its table, key snapshot and cursor behind next().
 * RU: Вернуть локальный итератор, удерживающий Table, снимок ключей и курсор за next(). */
FVM_Result iterator(FVM_Context *context, FVM_Object *table, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *)
{
    FVM_Value snapshot;
    FVM_Result status = keys(context, table, argc, args, &snapshot, 0);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_keys(context, snapshot.object);
    FVM_Object *state = 0;
    status = fvm_object_create(context, &state);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_state(context, state);
    FVM_Object *handle = 0;
    status = fvm_object_create(context, &handle);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_handle(context, handle);
    try
    {
        FVM_Value source;
        fvm_value_undefined(&source);
        source.type = FVM_VALUE_OBJECT;
        source.object = table;
        state->indexed[0] = source;
        state->indexed[1] = snapshot;
        fvm_value_number(&state->indexed[2], 0);
        status = fvm_object_define_method_rooted(context, handle, "next", next, state, state);
        if (status == FVM_OK)
        {
            fvm_value_undefined(out);
            out->type = FVM_VALUE_OBJECT;
            out->object = handle;
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: Keep this order for graph IDs / Порядок задаёт ID графа. */
const struct TableMethod
{
    const char *name;             /* AS property on Table.prototype. */
    FVM_NativeFunction callback;  /* Implementation in the current owner. */
} methods[] = {{"isKey", contains}, {"keys", keys}, {"slice", slice}, {"iterator", iterator}};
}


/* EN/RU: See table_methods.hpp / См. table_methods.hpp. */
bool fvm_table_iterator(const FVM_Object *object)
{
    if (!object || object->resource_kind != FVM_RESOURCE_PLAIN_OBJECT)
    {
        return false;
    }
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator method = object->methods.find("next");
    return method != object->methods.end() && method->second.callback == next;
}


/* EN/RU: See table_methods.hpp / См. table_methods.hpp. */
FVM_Result fvm_table_class(FVM_Context *context, FVM_Object *function_prototype, FVM_Value *out)
{
    FVM_Object *value = 0;
    FVM_Result status = fvm_object_create(context, &value);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_class(context, value);
    FVM_Object *prototype = 0;
    status = fvm_object_create(context, &prototype);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope keep_prototype(context, prototype);
    try
    {
        for (size_t i = 0; i < sizeof(methods) / sizeof(*methods); ++i)
        {
            FVM_NativeEntry entry;
            entry.callback = methods[i].callback;
            prototype->methods[methods[i].name] = entry;
            prototype->attributes[methods[i].name] = FVM_PROPERTY_BUILTIN_FLAGS;
        }
        FVM_Value proto;
        fvm_value_undefined(&proto);
        proto.type = FVM_VALUE_OBJECT;
        proto.object = prototype;
        value->properties["prototype"] = proto;
        value->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        value->prototype = function_prototype;
        value->constructable.callback = fvm_limbo_new_table;
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = value;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See table_methods.hpp / См. table_methods.hpp. */
FVM_Result fvm_table_new(FVM_Context *context, FVM_Object **out)
{
    FVM_Result status = fvm_object_create(context, out);
    if (status == FVM_OK)
    {
        const NamedSlots::const_iterator table = context->global->properties.find("Table");
        if (table != context->global->properties.end() && table->second.type == FVM_VALUE_OBJECT &&
            table->second.object)
        {
            const FVM_Object &klass = *table->second.object;
            const NamedSlots::const_iterator prototype = klass.properties.find("prototype");
            if (prototype != klass.properties.end() && prototype->second.type == FVM_VALUE_OBJECT)
            {
                (*out)->prototype = prototype->second.object;
            }
        }
    }
    return status;
}


/* EN/RU: See table_methods.hpp / См. table_methods.hpp. */
bool fvm_table_prototype(const FVM_Object *object)
{
    const size_t count = sizeof(methods) / sizeof(*methods);
    if (!object || object->resource_kind != FVM_RESOURCE_PLAIN_OBJECT || object->methods.size() != count)
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator match =
            object->methods.find(methods[i].name);
        if (match == object->methods.end() || match->second.callback != methods[i].callback ||
            match->second.userdata || match->second.root)
        {
            return false;
        }
    }
    return true;
}


/* EN/RU: See table_methods.hpp / См. table_methods.hpp. */
unsigned long fvm_table_callback_id(FVM_NativeFunction callback)
{
    for (unsigned long i = 0; i < sizeof(methods) / sizeof(*methods); ++i)
    {
        if (methods[i].callback == callback)
        {
            return TABLE_CALLBACK_BASE + i;
        }
    }
    return 0;
}


/* EN/RU: See table_methods.hpp / См. table_methods.hpp. */
FVM_NativeFunction fvm_table_callback(unsigned long id)
{
    if (id < TABLE_CALLBACK_BASE || id - TABLE_CALLBACK_BASE >= sizeof(methods) / sizeof(*methods))
    {
        return 0;
    }
    return methods[id - TABLE_CALLBACK_BASE].callback;
}
