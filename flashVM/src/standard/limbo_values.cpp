/* Copyright (c) 2026 bhgv
 * EN: Build ordinary ActionScript representations of Limbo lists, tuples and ADTs.
 * RU: Создавать обычные представления списков, кортежей и ADT Limbo в ActionScript.
 */
#include "limbo_values.hpp"
#include "../core/runtime.hpp"
#include "../capi/variable_refs.hpp"
#include "../core/table_access.hpp"
#include "flashvm/execution.h"
#include "flashvm/gc_roots.h"
#include "flashvm/property.h"
#include "flashvm/table.h"
#include <cstring>
#include <new>

#define FVM_LIMBO_MAX_FIELDS 8U       /* Maximum direct fields in a source ADT. */
#define FVM_LIMBO_MAX_CASES 31U       /* Cases in one View unit after the base declaration. */
#define FVM_LIMBO_LIST_CALLBACK 169UL /* Stable native identity for cons and nil. */
#define FVM_LIMBO_TUPLE_CALLBACK 170UL /* Stable native identity for the tuple constructor. */
#define FVM_LIMBO_ADT_CALLBACK 171UL   /* Stable native identity for the ADT constructor. */
#define FVM_LIMBO_ERASE_CALLBACK 172UL /* Stable native identity for compiled member deletion. */
#define FVM_LIMBO_PICK_TUPLE_CALLBACK 173UL /* Stable native identity for inferred variant tuples. */
#define FVM_LIMBO_BINDING_CALLBACK 178UL /* Stable identity for compiled reference capture. */
#define FVM_LIMBO_TABLE_CALLBACK 174UL /* Stable native identity for Table literals. */


/* [GC:] EN: Return nil, or prepend a head to the supplied Array, nil or scalar tail.
 * RU: Вернуть nil или добавить голову к указанному Array, nil или скаляру. */
static FVM_Result list(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *)
{
    if (argc == 0)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_NULL;
        return FVM_OK;
    }
    if (argc != 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (args[1].type == FVM_VALUE_NULL)
    {
        return fvm_exec_literal_array(context, 1, args, out);
    }
    if (args[1].type != FVM_VALUE_OBJECT || args[1].object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return fvm_exec_literal_array(context, 2, args, out);
    }
    FVM_GCRootScope *roots = 0;
    FVM_Result status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value array;
    status = fvm_exec_literal_array(context, 1, args, &array);
    if (status == FVM_OK)
    {
        status = fvm_gc_roots_add(roots, &array);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_call(context, array.object, "concat", 1, args + 1, out);
    }
    fvm_gc_roots_end(roots);
    return status;
}


/* [GC:] EN: Copy exactly argc ordered values into a fresh Array.
 * RU: Скопировать ровно argc упорядоченных значений в новый Array. */
static FVM_Result tuple(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *)
{
    return fvm_exec_literal_array(context, argc, args, out);
}


/* [GC:] EN: Rebuild a value using the names array. Root each entry before
 * property reads that can enter script. Input can be a tuple or a named result.
 * RU: Собрать значение по массиву имён. Удержать каждое поле до чтения,
 * которое может вызвать AS. На входе кортеж или именованный результат. */
static FVM_Result project(FVM_Context *context, FVM_Object *keys, FVM_Object *input, FVM_Value *out)
{
    FVM_Value length;
    FVM_Result status = fvm_object_get(context, keys, "length", &length);
    if (status != FVM_OK)
    {
        return status;
    }
    if (length.type != FVM_VALUE_NUMBER || !(length.number >= 1 && length.number <= FVM_LIMBO_MAX_FIELDS) ||
        length.number != static_cast<unsigned>(length.number))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned count = static_cast<unsigned>(length.number);
    FVM_ExecutionLiteralEntry entries[FVM_LIMBO_MAX_FIELDS];
    FVM_GCRootScope *roots;
    status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        return status;
    }
    bool named = input->resource_kind != FVM_RESOURCE_ARRAY;
    for (unsigned i = 0; status == FVM_OK && i < count; ++i)
    {
        FVM_Value &key = entries[i].name;
        status = fvm_table_get_index(context, keys, i, &key);
        if (status == FVM_OK && key.type != FVM_VALUE_STRING)
        {
            status = FVM_INVALID_ARGUMENT;
        }
        if (status == FVM_OK)
        {
            status = fvm_gc_roots_add(roots, &key);
        }
        if (status == FVM_OK && named)
        {
            int own = 0;
            status = fvm_object_has_own_bytes(context, input, key.string, fvm_value_string_size(&key), &own);
            named = own != 0;
        }
    }
    for (unsigned i = 0; status == FVM_OK && i < count; ++i)
    {
        const FVM_Value &key = entries[i].name;
        status = named ? fvm_object_get_bytes(context, input, key.string, fvm_value_string_size(&key), &entries[i].value) :
            fvm_table_get_index(context, input, i, &entries[i].value);
        if (status == FVM_OK)
        {
            status = fvm_gc_roots_add(roots, &entries[i].value);
        }
    }
    if (status == FVM_OK)
    {
        status = fvm_exec_literal_object(context, count, entries, out);
    }
    fvm_gc_roots_end(roots);
    return status;
}


/* [GC:] EN: Construct an Object from two arrays or legacy alternating operands.
 * RU: Построить Object из двух массивов или прежних чередующихся операндов. */
static FVM_Result record(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *)
{
    if (argc == 2 && args[0].type == FVM_VALUE_OBJECT && args[1].type == FVM_VALUE_OBJECT &&
        args[0].object->resource_kind == FVM_RESOURCE_ARRAY)
    {
        return project(context, args[0].object, args[1].object, out);
    }
    unsigned fields = argc / 2;
    if (argc % 2 || !fields || fields > FVM_LIMBO_MAX_FIELDS)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionLiteralEntry entries[FVM_LIMBO_MAX_FIELDS];
    for (unsigned i = 0; i < fields; ++i)
    {
        entries[i].name = args[2 * i];
        entries[i].value = args[2 * i + 1];
    }
    return fvm_exec_literal_object(context, fields, entries, out);
}


/* EN: Delete the exact member selected by args[1] on args[0], returning the AVM1 result in out.
 * RU: Удалить член args[0] по точному ключу args[1] и выдать результат AVM1 в out. */
static FVM_Result erase(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *)
{
    return argc == 2 ? fvm_exec_delete_member(context, args, args + 1, out) : FVM_INVALID_ARGUMENT;
}


/* EN: Admit only the compiler's dense Array descriptors, with a bounded integral length.
 * RU: Принять только плотные описатели Array компилятора с целой длиной в пределах лимита. */
static FVM_Result descriptor_count(FVM_Context *context, const FVM_Value &descriptor,
    unsigned limit, unsigned *count)
{
    if (descriptor.type != FVM_VALUE_OBJECT || descriptor.object->resource_kind != FVM_RESOURCE_ARRAY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value length;
    FVM_Result status = fvm_object_get(context, descriptor.object, "length", &length);
    if (status == FVM_OK)
    {
        if (length.type != FVM_VALUE_NUMBER || !(length.number >= 0 && length.number <= limit) ||
            length.number != static_cast<unsigned>(length.number))
        {
            return FVM_INVALID_ARGUMENT;
        }
        *count = static_cast<unsigned>(length.number);
    }
    return status;
}

#include "limbo_table.inc"


/* EN: Find the field-name Array for the exact String tag. Leave it undefined if absent.
 * RU: Найти Array имён полей по точной строке тега. При отсутствии вернуть undefined. */
static FVM_Result variant_keys(FVM_Context *context, FVM_Value cases, const FVM_Value &tag,
    FVM_Value *out)
{
    fvm_value_undefined(out);
    size_t bytes = fvm_value_string_size(&tag);
    for (unsigned i = 0; i < FVM_LIMBO_MAX_CASES && cases.type != FVM_VALUE_NULL; ++i)
    {
        unsigned size = 0;
        FVM_Result status = descriptor_count(context, cases, 3, &size);
        if (status != FVM_OK || size != 3)
        {
            return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
        }
        FVM_Value name;
        status = fvm_table_get_index(context, cases.object, 1, &name);
        if (status != FVM_OK)
        {
            return status;
        }
        if (name.type == FVM_VALUE_STRING && fvm_value_string_size(&name) == bytes &&
            !std::memcmp(name.string, tag.string, bytes))
        {
            return fvm_table_get_index(context, cases.object, 2, out);
        }
        status = fvm_table_get_index(context, cases.object, 0, &cases);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return cases.type == FVM_VALUE_NULL ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* [GC:] EN: Read the tag once and project only the selected fields through ordinary member lookup.
 * RU: Прочитать тег один раз и выбрать поля его варианта через обычный доступ к членам. */
static FVM_Result pick_tuple(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *)
{
    if (argc != 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    if (args[0].type != FVM_VALUE_OBJECT)
    {
        return FVM_OK;
    }
    FVM_Value tag;
    const FVM_Object &object = *args[0].object;
    fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags = object.attributes.find("tag");
    const bool fixed_tag = object.resource_kind == FVM_RESOURCE_PLAIN_OBJECT &&
        flags != object.attributes.end() && (flags->second & FVM_TABLE_CONST_NAME);
    FVM_Result status = FVM_OK;
    if (fixed_tag)
    {
        fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator field = object.properties.find("tag");
        if (field == object.properties.end())
        {
            return FVM_ERROR;
        }
        tag = field->second;
    }
    else
    {
        status = fvm_object_get(context, args[0].object, "tag", &tag);
    }
    if (status != FVM_OK || tag.type != FVM_VALUE_STRING || !fvm_value_string_size(&tag))
    {
        return status;
    }
    FVM_GCRootScope *roots;
    status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_Value keys;
    status = fvm_gc_roots_add(roots, &tag);
    if (status == FVM_OK)
    {
        status = variant_keys(context, args[1], tag, &keys);
    }
    if (status == FVM_OK && keys.type != FVM_VALUE_UNDEFINED)
    {
        unsigned count = 0;
        status = fvm_gc_roots_add(roots, &keys);
        if (status == FVM_OK)
        {
            status = descriptor_count(context, keys, FVM_LIMBO_MAX_FIELDS, &count);
        }
        FVM_Value items[FVM_LIMBO_MAX_FIELDS];
        for (unsigned i = 0; status == FVM_OK && i < count; ++i)
        {
            FVM_Value key;
            status = fvm_table_get_index(context, keys.object, i, &key);
            if (status == FVM_OK)
            {
                status = key.type == FVM_VALUE_STRING ?
                    fvm_object_get_bytes(context, args[0].object, key.string, fvm_value_string_size(&key), items + i) :
                    FVM_INVALID_ARGUMENT;
            }
            if (status == FVM_OK)
            {
                status = fvm_gc_roots_add(roots, items + i);
            }
        }
        if (status == FVM_OK)
        {
            status = fvm_exec_literal_array(context, count, items, out);
        }
    }
    fvm_gc_roots_end(roots);
    return status;
}


/* EN: Frozen table of generated calls and graph identifiers.
 * RU: Неизменяемое сопоставление создаваемых вызовов и идентификаторов графа. */
struct LimboMethod
{
    const char *name;              /* Method key used by FIR lowering. */
    unsigned long id;              /* Stable serialized callback identity. */
    FVM_NativeFunction callback;   /* Native dispatch on the current owner. */
};

static const LimboMethod methods[] = { /* All utility calls installed together. */
    {"cons", FVM_LIMBO_LIST_CALLBACK, list},
    {"tuple", FVM_LIMBO_TUPLE_CALLBACK, tuple},
    {"record", FVM_LIMBO_ADT_CALLBACK, record},
    {"erase", FVM_LIMBO_ERASE_CALLBACK, erase},
    {"pickTuple", FVM_LIMBO_PICK_TUPLE_CALLBACK, pick_tuple},
    {"table", FVM_LIMBO_TABLE_CALLBACK, table_literal},
    {"captureBinding", FVM_LIMBO_BINDING_CALLBACK, fvm_capture_variable_ref}
};


/* EN: Construct an empty hybrid Table in the caller's context.
 * RU: Создать пустую гибридную таблицу в контексте вызывающего. */
FVM_Result fvm_limbo_new_table(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *,
    FVM_Value *out, void *)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *object;
    FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->object = object;
        out->type = FVM_VALUE_OBJECT;
    }
    return status;
}


/* [GC:] EN/RU: See limbo_values.hpp. / См. limbo_values.hpp. */
FVM_Result fvm_limbo_namespace(FVM_Context *context, FVM_Value *out)
{
    FVM_Object *object;
    FVM_Result status = fvm_object_create(context, &object);
    if (status != FVM_OK)
    {
        return status;
    }
    try
    {
        for (size_t i = 0; i < sizeof(methods) / sizeof(*methods); ++i)
        {
            FVM_NativeEntry entry;
            entry.callback = methods[i].callback;
            entry.collector_entry = true;
            object->methods[methods[i].name] = entry;
            object->attributes[methods[i].name] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_value_undefined(out);
    out->object = object;
    out->type = FVM_VALUE_OBJECT;
    return FVM_OK;
}


/* EN/RU: See limbo_values.hpp. / См. limbo_values.hpp. */
unsigned long fvm_limbo_callback_id(FVM_NativeFunction callback)
{
    for (size_t i = 0; i < sizeof(methods) / sizeof(*methods); ++i)
    {
        if (methods[i].callback == callback)
        {
            return methods[i].id;
        }
    }
    return 0;
}


/* EN/RU: See limbo_values.hpp. / См. limbo_values.hpp. */
FVM_NativeFunction fvm_limbo_callback(unsigned long id)
{
    for (size_t i = 0; i < sizeof(methods) / sizeof(*methods); ++i)
    {
        if (methods[i].id == id)
        {
            return methods[i].callback;
        }
    }
    return 0;
}
