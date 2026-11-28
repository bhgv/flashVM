/* Copyright (c) 2026 bhgv
 * EN: Access fixed own Array and Object ref slots, and commit checked copies without AS callbacks.
 * RU: Доступ к фиксированным слотам Array и Object и запись без колбэков AS.
 */
#include "managed_refs.h"
#include "hybrid.h"
#include "flashvm/property.h"
#include "../standard/base_state.hpp"
#include "../core/property_lookup.hpp"
#include <cstring>
#include <new>


/* EN: Find a bounded raw extent of an owner-local Array without invoking script.
 * RU: Найти ограниченную длину Array владельца без вызова сценария. */
static unsigned array_size(FVM_Context *context, FVM_Object *object, unsigned limit)
{
    if (context && !context->destroying && !context->gc_releasing && object &&
        object->owner == context && object->resource_kind == FVM_RESOURCE_ARRAY &&
        object->resource_result_valid && object->resource_result.type == FVM_VALUE_NUMBER &&
        object->resource_result.number == object->indexed.size() && object->indexed.size() <= limit &&
        object->watchers.empty() && object->accessors.size() <= 1 &&
        (object->accessors.empty() || fvm_base_array_length_accessor(object->accessors.begin()->second)))
    {
        return static_cast<unsigned>(object->indexed.size());
    }
    return 0;
}


/* EN: Read count raw slots into values, rejecting a hole or an out-of-range index.
 * RU: Прочитать count слотов в values, отклоняя пропуск или индекс вне диапазона. */
static bool copy_slots(FVM_Object *object, unsigned count, FVM_Value *values)
{
    for (unsigned i = 0; i < count; ++i)
    {
        fvm_detail::map<unsigned long, FVM_Value>::iterator slot = object->indexed.find(i);
        if (slot == object->indexed.end())
        {
            return false;
        }
        values[i] = slot->second;
    }
    return true;
}


/* [GC:] EN/RU: See managed_refs.h. / См. managed_refs.h. */
int fvm_styxrpc_ref_snapshot(FVM_Context *context, FVM_Object *object, unsigned count, FVM_Value *values)
{
    return values && count && count <= FVM_STYXRPC_REF_FIELDS && array_size(context, object, count) == count &&
        copy_slots(object, count, values);
}


/* [GC:] EN/RU: See managed_refs.h. / См. managed_refs.h. */
unsigned fvm_styxrpc_array_snapshot(FVM_Context *context, FVM_Object *object, unsigned limit, FVM_Value *values)
{
    const unsigned count = array_size(context, object, limit);
    return values && count && copy_slots(object, count, values) ? count : 0;
}


/* EN: Select direct stored slots of an ordinary Object. Reject callbacks,
 * ambiguous legacy spellings and virtual prototype access.
 * RU: Выбрать собственные слоты обычного Object. Отклонить колбэки,
 * неоднозначные имена старых SWF и виртуальный доступ к прототипу. */
static bool named_slots(FVM_Context *context, FVM_Object *object, const char *const *names,
    unsigned count, unsigned changed, FVM_Value **slots)
{
    if (!context || context->destroying || context->gc_releasing || !object ||
        object->owner != context ||
        (object->resource_kind != FVM_RESOURCE_OBJECT && object->resource_kind != FVM_RESOURCE_PLAIN_OBJECT) ||
        object->metatable || !object->watchers.empty() || !object->accessors.empty() ||
        !count || count > FVM_STYXRPC_REF_FIELDS)
    {
        return false;
    }
    for (unsigned i = 0; i < count; ++i)
    {
        const fvm_detail::string key(names[i]);
        fvm_detail::map<fvm_detail::string, FVM_Value>::iterator slot =
            fvm_property_find(context, object->properties, key);
        if (slot == object->properties.end() || key == "__proto__" ||
            !fvm_property_available(context, object, key))
        {
            return false;
        }
        slots[i] = &slot->second;
        for (unsigned prior = 0; prior < i; ++prior)
        {
            if (slots[i] == slots[prior])
            {
                return false;
            }
        }
        if (changed & (1U << i))
        {
            unsigned flags;
            if (fvm_object_property_flags(context, object, names[i], &flags) != FVM_OK ||
                (flags & FVM_PROPERTY_READ_ONLY))
            {
                return false;
            }
        }
    }
    return true;
}


/* [GC:] EN/RU: See managed_refs.h. / См. managed_refs.h. */
int fvm_styxrpc_named_snapshot(FVM_Context *context, FVM_Object *object, const char *const *names,
    unsigned count, FVM_Value *values)
{
    try
    {
        FVM_Value *slots[FVM_STYXRPC_REF_FIELDS];
        if (!named_slots(context, object, names, count, 0, slots))
        {
            return 0;
        }
        for (unsigned i = 0; i < count; ++i)
        {
            values[i] = *slots[i];
        }
        return 1;
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
}


/* [GC:] EN/RU: See managed_refs.h. / См. managed_refs.h. */
int fvm_styxrpc_named_record(FVM_Context *context, FVM_GCRootScope *roots, const char *const *names,
    unsigned count, const FVM_Value *values, FVM_Value *result)
{
    try
    {
        FVM_Object *object;
        if (fvm_object_create(context, &object) != FVM_OK)
        {
            return 0;
        }
        fvm_value_undefined(result);
        result->type = FVM_VALUE_OBJECT;
        result->object = object;
        if (fvm_gc_roots_add(roots, result) != FVM_OK)
        {
            return 0;
        }
        object->resource_kind = FVM_RESOURCE_OBJECT;
        object->prototype = context->object_builtin_prototype;
        for (unsigned i = 0; i < count; ++i)
        {
            const fvm_detail::string key(names[i]);
            if (key == "__proto__" ||
                fvm_property_find(context, object->properties, key) != object->properties.end())
            {
                return 0;
            }
            object->properties[key] = values[i];
        }
        return 1;
    }
    catch (const std::bad_alloc &)
    {
        return 0;
    }
}


/* EN: Compare the exact local slot value without allocation or invoking a getter.
 * RU: Сравнить точное значение слота без выделения памяти или вызова геттера. */
static bool unchanged(const FVM_Value &left, const FVM_Value &right)
{
    return left.type == right.type && left.metatable == right.metatable &&
        (left.type != FVM_VALUE_NUMBER || !std::memcmp(&left.number, &right.number, sizeof(left.number))) &&
        (left.type != FVM_VALUE_BOOLEAN || left.boolean == right.boolean) &&
        (left.type != FVM_VALUE_OBJECT || left.object == right.object) &&
        (left.type != FVM_VALUE_STRING || (left.string == right.string && left.string_size == right.string_size));
}


/* [GC:] EN: Recheck named destinations before collecting write pointers.
 * RU: Сверить именованные назначения перед сбором адресов записи. */
static bool prepare_named(FVM_Context *context, FVM_StyxRef &ref, FVM_Value **targets)
{
    try
    {
        FVM_Value *slots[FVM_STYXRPC_REF_FIELDS];
        if (!named_slots(context, ref.object, ref.names, ref.count, ref.changed, slots))
        {
            return false;
        }
        for (unsigned i = 0; i < ref.count; ++i)
        {
            if (!unchanged(*slots[i], ref.original[i]))
            {
                return false;
            }
            if (ref.changed & (1U << i))
            {
                targets[i] = slots[i];
            }
        }
        return true;
    }
    catch (const std::bad_alloc &)
    {
        return false;
    }
}


/* [GC:] EN: Validate every slot before returning the addresses of existing map entries.
 * RU: Сверить все слоты до выдачи адресов существующих элементов таблицы. */
static bool prepare(FVM_Context *context, FVM_StyxRef &ref, FVM_Value **targets)
{
    if (ref.names[0])
    {
        return prepare_named(context, ref, targets);
    }
    if (!ref.count || array_size(context, ref.object, ref.count) != ref.count)
    {
        return false;
    }
    for (unsigned i = 0; i < ref.count; ++i)
    {
        fvm_detail::map<unsigned long, FVM_Value>::iterator slot = ref.object->indexed.find(i);
        if (slot == ref.object->indexed.end() || !unchanged(slot->second, ref.original[i]))
        {
            return false;
        }
        if (ref.changed & (1U << i))
        {
            char key[] = "0";
            key[0] = static_cast<char>('0' + i);
            unsigned flags = 0;
            if (fvm_object_property_flags(context, ref.object, key, &flags) != FVM_OK ||
                (flags & FVM_PROPERTY_READ_ONLY))
            {
                return false;
            }
            targets[i] = &slot->second;
        }
    }
    return true;
}


/* [GC:] EN/RU: See managed_refs.h. / См. managed_refs.h. */
int fvm_styxrpc_refs_commit(FVM_Context *context, FVM_StyxRefs *refs)
{
    FVM_Value *targets[STYXRPC_GRAPH_KEY_LIMIT][FVM_STYXRPC_REF_FIELDS] = {{0}};
    for (unsigned i = 0; i < refs->count; ++i)
    {
        FVM_StyxRef &ref = refs->definitions[i];
        if (ref.type[0] == 'h')
        {
            if (ref.table_stage && !fvm_styxrpc_hybrid_lookup(context, ref.object))
            {
                return 0;
            }
        }
        else if ((ref.changed || (refs->graph && i < refs->originals)) && !prepare(context, ref, targets[i]))
        {
            return 0;
        }
    }
    for (unsigned i = 0; i < refs->count; ++i)
    {
        FVM_StyxRef &ref = refs->definitions[i];
        if (ref.table_stage)
        {
            fvm_styxrpc_hybrid_swap(ref.object, &ref.table_stage);
        }
        for (unsigned field = 0; field < ref.count; ++field)
        {
            if (targets[i][field])
            {
                *targets[i][field] = ref.updated[field];
            }
        }
    }
    return 1;
}
