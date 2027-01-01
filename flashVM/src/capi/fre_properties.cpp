/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read and replace existing public data on ordinary AVM2 Object
 * instances inside FRE, without running a getter, setter or script watcher.
 * RU: Читать и заменять собственные открытые данные обычного Object AVM2
 * из FRE, не запуская геттер, сеттер или скриптовый watcher.
 */
#include "fre_collections.hpp"
#include "fre_bitmap_members.hpp"
#include "fre_byte_properties.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/property_lookup.hpp"
#include "../standard/base_state.hpp"
#include "flashvm/fre.h"
#include "flashvm/property.h"
#include "flashvm/utf8.h"

namespace fvm_fre
{


/* [GC:] EN/RU: Contract in fre_frame.hpp / Договор в fre_frame.hpp. */
bool plain_argument(FVM_Context *owner, const FVM_Value &value)
{
    if (!owner || value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != owner)
    {
        return false;
    }
    const FVM_Object &object = *value.object;
    return owner->object_builtin_prototype && object.prototype == owner->object_builtin_prototype &&
        object.resource_kind == FVM_RESOURCE_OBJECT && !object.resource && !object.release_resource &&
        !object.metatable && !object.callable.callback && !object.callable.cfunction &&
        !object.invocable.callback && !object.constructable.callback && !object.script_body.callback &&
        object.methods.empty() && object.metamethods.empty();
}
}

namespace
{
using fvm_fre::Frame;


/* EN: Borrow one existing data location. Numeric and named locations
 * remain distinct; resolve rejects an alternating descriptor.
 * RU: Заимствовать существующую ячейку. Индексная и именная ячейки
 * различаются; resolve отвергает альтернативный дескриптор. */
struct Property
{
    FVM_Object *object; /* Borrowed frame-owned object / Объект кадра. */
    FVM_Value scalar; /* Native bitmap property / Встроенное свойство bitmap. */
    fvm_avm2::ByteArray *bytes; /* Trusted byte storage, or null / Буфер либо null. */
    fvm_detail::string key; /* Bounded UTF-8 canonical name / Ограниченное имя UTF-8. */
    unsigned long index; /* Parsed numeric key / Числовой ключ. */
    bool indexed; /* Numeric storage / Индексное хранилище. */
    const FVM_Value *value; /* Borrowed data before any mutation / Данные до записи. */


    /* EN: Initialize an unpublished selection. RU: Начать выбор ячейки. */
    Property() : object(0), bytes(0), index(0), indexed(false), value(0)
    {
    }
};


/* [GC:] EN: Validate callback, token and exact own data name. An unsupported
 * descriptor cannot be bypassed; inherited and absent data are never created.
 * RU: Проверить вызов, токен и точное имя своих данных. Нельзя обойти
 * неподдерживаемый дескриптор; унаследованные и отсутствующие данные не создаются. */
FREResult resolve(FREObject token, const uint8_t *name, bool write, Property &out)
{
    Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    if (frame->acquired)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!name)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = frame->find(token);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    out.bytes = fvm_avm2::byte_array(frame->owner, *entry);
    const bool bitmap = fvm_fre::bitmap_argument(frame->owner, *entry);
    const unsigned coordinates = fvm_fre::geometry_fields(frame->owner, *entry);
    if (!out.bytes && !bitmap && !coordinates && !fvm_fre::plain_argument(frame->owner, *entry))
    {
        return FRE_TYPE_MISMATCH;
    }
    size_t length = 0;
    while (length <= FVM_FRE_NAME_LIMIT && name[length])
    {
        ++length;
    }
    const char *bytes = reinterpret_cast<const char *>(name);
    if (length > FVM_FRE_NAME_LIMIT || (length && name[0] < 32U) ||
        fvm_utf8_validate(bytes, length, 0) != FVM_UTF8_OK)
    {
        return FRE_INVALID_ARGUMENT;
    }
    out.key = fvm_detail::string(bytes, length);
    if (out.key == "__proto__")
    {
        return FRE_NO_SUCH_NAME;
    }
    if (out.bytes)
    {
        return fvm_fre::byte_property(*out.bytes, out.key.c_str(), write);
    }
    if (bitmap)
    {
        out.value = &out.scalar;
        return fvm_fre::bitmap_property(*entry,out.key.c_str(),write,out.scalar);
    }
    if (coordinates)
    {
        unsigned index = 0;
        while (index < coordinates && out.key != fvm_fre::coordinate_name(index))
        {
            ++index;
        }
        if (index == coordinates || entry->object->methods.find(out.key) != entry->object->methods.end())
        {
            return FRE_NO_SUCH_NAME;
        }
    }
    out.object = entry->object;
    FVM_Object &object = *out.object;
    if (object.accessors.get_entry(out.key) || object.watchers.get_entry(out.key))
    {
        return FRE_ILLEGAL_STATE;
    }
    const unsigned int flags = object.attributes.get_entry(out.key) ?
        object.attributes.get_entry(out.key)->second : 0U;
    if (flags & ~FVM_PROPERTY_VALID_FLAGS)
    {
        return FRE_ILLEGAL_STATE;
    }
    out.indexed = fvm_as_index(out.key.c_str(), &out.index);
    if (out.indexed && object.properties.get(out.key))
    {
        return FRE_ILLEGAL_STATE;
    }
    out.value = out.indexed ? object.indexed.get(out.index) : object.properties.get(out.key);
    if (!out.value)
    {
        return FRE_NO_SUCH_NAME;
    }
    if (coordinates && !fvm_fre::coordinate_value(*out.value))
    {
        return FRE_TYPE_MISMATCH;
    }
    return write && (flags & FVM_PROPERTY_READ_ONLY) ? FRE_READ_ONLY : FRE_OK;
}
}


/* [GC:] EN/RU: Contract in fre_values.h / Договор в fre_values.h. */
extern "C" FREResult FREGetObjectProperty(FREObject token, const uint8_t *name,
    FREObject *value, FREObject *thrownException)
{
    (void)thrownException;
    try
    {
        Property property;
        const FREResult status = resolve(token, name, false, property);
        if (status != FRE_OK)
        {
            return status;
        }
        if (!value)
        {
            return FRE_INVALID_ARGUMENT;
        }
        if (property.bytes)
        {
            return fvm_fre::read_byte_property(*fvm_fre::current, *property.bytes, property.key.c_str(), value);
        }
        return property.value->type == FVM_VALUE_UNDEFINED ?
            fvm_fre_collections::missing(value) : fvm_fre::current->store(*property.value, value, true);
    }
    catch (...)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
}


/* [GC:] EN/RU: Contract in fre_values.h / Договор в fre_values.h. */
extern "C" FREResult FRESetObjectProperty(FREObject token, const uint8_t *name,
    FREObject value, FREObject *thrownException)
{
    (void)thrownException;
    try
    {
        Property property;
        const FREResult status = resolve(token, name, true, property);
        if (status != FRE_OK)
        {
            return status;
        }
        Frame &frame = *fvm_fre::current;
        const FVM_Value *entry = frame.find(value);
        if (!entry)
        {
            return FRE_INVALID_OBJECT;
        }
        if (property.bytes)
        {
            return fvm_fre::write_byte_property(frame, *property.bytes, property.key.c_str(), *entry);
        }
        if ((property.object->resource_kind == FVM_RESOURCE_POINT ||
             property.object->resource_kind == FVM_RESOURCE_RECTANGLE) && !fvm_fre::coordinate_value(*entry))
        {
            return FRE_TYPE_MISMATCH;
        }
        FVM_Value stored = *entry;
        const size_t cost = stored.type == FVM_VALUE_STRING ? stored.string_size + 1U : 0U;
        FVM_ExecutionWorkScope work(frame.owner);
        if (work.step() != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        const FREResult retained = fvm_fre_collections::retain_value(frame, stored, cost);
        if (retained != FRE_OK)
        {
            return retained;
        }
        if (property.indexed)
        {
            property.object->indexed.set(property.index, stored);
        }
        else
        {
            property.object->properties.set(property.key, stored);
        }
        frame.available -= cost;
        return FRE_OK;
    }
    catch (...)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
}
