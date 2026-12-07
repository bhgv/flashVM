/* Copyright (c) 2026 bhgv
 * EN: Initialize own Table entries, then publish their access policy.
 * RU: Инициализировать собственные слоты Table, затем опубликовать их правила доступа.
 */
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/property_key.hpp"
#include "flashvm/standard.h"
#include "table_methods.hpp"


/* [GC:] EN: Store one literal entry at its exact key before the new Table escapes.
 * RU: Записать один элемент литерала по точному ключу до выдачи нового Table. */
static FVM_Result table_entry(FVM_Context *context, FVM_Object &table, const FVM_Value *part, bool fixed)
{
    if (part[0].type != FVM_VALUE_BOOLEAN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool constant = part[0].boolean != 0;
    const FVM_Value &value = part[2];
    const bool live = fvm_is_variable_ref(&value);
    if (live && (constant || fixed))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (part[1].type == FVM_VALUE_STRING)
    {
        fvm_detail::string name;
        FVM_Result status = fvm_property_key(part[1].string, fvm_value_string_size(part + 1), name);
        if (status != FVM_OK)
        {
            return status;
        }
        if (table.properties.find(name) != table.properties.end() || table.accessors.find(name) != table.accessors.end())
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (live)
        {
            return fvm_bind_variable_ref(context, &table, name.data(), name.size(), &value);
        }
        FVM_Value stored = value;
        if (value.type == FVM_VALUE_STRING)
        {
            status = fvm_value_to_string(context, &value, &stored);
            if (status != FVM_OK)
            {
                return status;
            }
            stored.metatable = value.metatable;
        }
        table.properties[name] = stored;
        if (constant)
        {
            table.attributes[name] |= FVM_TABLE_CONST_NAME;
        }
        return FVM_OK;
    }
    if (part[1].type != FVM_VALUE_NUMBER || !(part[1].number >= 0 && part[1].number <= 4294967294.0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned long index = static_cast<unsigned long>(part[1].number);
    if (part[1].number != static_cast<double>(index) || table.indexed.find(index) != table.indexed.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = fvm_table_set_index(context, &table, index, &value);
    if (status == FVM_OK && constant)
    {
        char name[12];
        std::sprintf(name, "%lu", index);
        table.attributes[name] |= FVM_TABLE_CONST_INDEX;
    }
    return status;
}


/* [GC:] EN: Materialize the compiler's ordered key/value descriptors in one new Table.
 * RU: Собрать новый Table из упорядоченных описателей ключей и значений компилятора. */
static FVM_Result table_literal(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *)
{
    if (argc != 2 || args[0].type != FVM_VALUE_BOOLEAN)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned count = 0;
    FVM_Result status = descriptor_count(context, args[1], FVM_LIMBO_MAX_FIELDS, &count);
    FVM_Object *object = NULL;
    if (status == FVM_OK)
    {
        status = fvm_table_new(context, &object);
    }
    FVM_ObjectRootScope root(context, object);
    for (unsigned i = 0; status == FVM_OK && i < count; ++i)
    {
        FVM_Value entry;
        status = fvm_table_get_index(context, args[1].object, i, &entry);
        unsigned size = 0;
        if (status == FVM_OK)
        {
            status = descriptor_count(context, entry, 3, &size);
        }
        if (status == FVM_OK && size != 3)
        {
            status = FVM_INVALID_ARGUMENT;
        }
        FVM_Value part[3];
        for (unsigned j = 0; status == FVM_OK && j < 3; ++j)
        {
            status = fvm_table_get_index(context, entry.object, j, part + j);
        }
        if (status == FVM_OK)
        {
            status = table_entry(context, *object, part, args[0].boolean != 0);
        }
    }
    if (status == FVM_OK)
    {
        if (args[0].boolean)
        {
            object->attributes[""] |= FVM_TABLE_READONLY;
        }
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
    return status;
}
