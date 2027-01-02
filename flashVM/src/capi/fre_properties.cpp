/* Copyright (c) 2026 bhgv
 * [GC:] EN: Build new records and replace existing public data on ordinary AVM2 Object
 * instances inside FRE, without running a getter, setter or script watcher.
 * RU: Создавать записи и заменять открытые данные обычного Object AVM2
 * из FRE, не запуская геттер, сеттер или скриптовый watcher.
 */
#include "fre_collections.hpp"
#include "fre_error.inc"
#include "fre_matrix.hpp"
#include "fre_date.hpp"
#include "fre_bitmap_members.hpp"
#include "fre_geometry_access.hpp"
#include "../standard/geometry_state.hpp"
#include <cmath>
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


/* EN: Select a data location or fresh slot. Numeric and named locations
 * remain distinct; resolve rejects an alternating descriptor.
 * RU: Выбрать имеющуюся или новую ячейку. Индексная и именная ячейки
 * различаются; resolve отвергает альтернативный дескриптор. */
struct Property
{
    FVM_Object *object; /* Borrowed frame-owned object / Объект кадра. */
    FVM_Value scalar; /* Built-in scalar / Встроенное числовое или логическое поле. */
    unsigned derived; /* Geometry accessor ID / Номер свойства геометрии. */
    const FVM_Value *region; /* Bitmap for a fresh rect / Растр для нового rect. */
    FVM_NativeFunction color; /* Trusted private channel / Встроенная функция канала. */
    fvm_avm2::ByteArray *bytes; /* Trusted byte storage, or null / Буфер либо null. */
    fvm_detail::string key; /* Bounded UTF-8 canonical name / Ограниченное имя UTF-8. */
    unsigned long index; /* Parsed numeric key / Числовой ключ. */
    size_t creation; /* New cell and key budget / Бюджет новой ячейки и имени. */
    bool indexed; /* Numeric storage / Индексное хранилище. */
    const FVM_Value *value; /* Borrowed data before any mutation / Данные до записи. */


    /* EN: Initialize an unpublished selection. RU: Начать выбор ячейки. */
    Property() : object(0), derived(0), region(0), color(0), bytes(0), index(0), creation(0), indexed(false), value(0)
    {
    }
};


/* [GC:] EN: Map AS3 color to the native rgb accessor. Check both the
 * visible name and its storage alias before accepting the callback pair.
 * RU: Поле AS3 color соответствует встроенному rgb. До выбора пары
 * функций проверить видимое имя и его внутреннее соответствие. */
FREResult color_property(Frame &frame, FVM_Object &object, bool write, Property &out)
{
    static const char *const fields[] = {"redMultiplier","greenMultiplier","blueMultiplier",
        "alphaMultiplier","redOffset","greenOffset","blueOffset","alphaOffset","color"};
    unsigned i = 0;
    while (i < 9 && out.key != fields[i])
    {
        ++i;
    }
    if (i == 9)
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_Object *base = fvm_fre::color_prototype(frame, object, fields[i]);
    const char *native = i == 8 ? "rgb" : fields[i];
    if (!base || base->methods.find(fields[i]) != base->methods.end() ||
        (i == 8 && (base->accessors.get_entry("color") ||
            !fvm_fre::color_prototype(frame, object, native) ||
            base->methods.find(native) != base->methods.end())) || !base->accessors.get_entry(native))
    {
        return FRE_NO_SUCH_NAME;
    }
    const FVM_AccessorEntry &pair = base->accessors.get_entry(native)->second;
    if (pair.userdata || pair.root ||
        pair.getter != fvm_color_transform_callback_from_id(i == 8 ? 1303U : 1310U+i) ||
        pair.setter != fvm_color_transform_callback_from_id(i == 8 ? 1304U : 1320U+i))
    {
        return FRE_NO_SUCH_NAME;
    }
    if (write && ((base->attributes.get_entry(native) &&
                   (base->attributes.get_entry(native)->second & FVM_PROPERTY_READ_ONLY)) ||
                  (object.attributes.get_entry(out.key) &&
                   (object.attributes.get_entry(out.key)->second & FVM_PROPERTY_READ_ONLY))))
    {
        return FRE_READ_ONLY;
    }
    out.color = write ? pair.setter : pair.getter;
    out.object = &object;
    return FRE_OK;
}


/* [GC:] EN: Use only verified native accessors on the rooted receiver.
 * No object coercion. Charge work before touching the private channels.
 * RU: Запустить только проверенную встроенную функцию на удерживаемом
 * объекте. До изменения учесть работу. Не преобразовывать объекты. */
FREResult access_color(Frame &frame, Property &property, const FVM_Value *input)
{
    if (input && (input->metatable || !fvm_fre::coordinate_value(*input)))
    {
        return FRE_TYPE_MISMATCH;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    const FVM_Result result = property.color(frame.owner, property.object,
        input ? 1U : 0U, input, &property.scalar, 0);
    return fvm_fre_collections::result(result);
}


#include "fre_geometry_properties.inc"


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
    const bool color = fvm_fre::color_argument(frame->owner, *entry);
    const bool matrix = fvm_fre::matrix_argument(frame->owner,*entry);
    const bool vector = fvm_avm2::vector_value(frame->owner,*entry) != 0;
    const bool spatial = fvm_fre::spatial_argument(frame->owner,*entry);
    const bool date = fvm_fre::date_argument(frame->owner,*entry);
    const bool error = fvm_fre::error_argument(frame->owner,*entry);
    const bool instance = fvm_fre::instance_argument(frame->owner,*entry);
    if (!instance && !error && !vector && !spatial && !date && !matrix && !out.bytes && !bitmap && !coordinates && !color && !fvm_fre::plain_argument(frame->owner, *entry))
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
    if (instance)
    {
        out.object = entry->object;
        return FRE_OK;
    }
    if (error)
    {
        out.object = entry->object;
        return fvm_fre::error_property(*out.object,out.key,write,out.value);
    }
    if (vector)
    {
        const FVM_Object &object = *entry->object;
        if (out.key != "fixed" && out.key != "length")
        {
            return FRE_NO_SUCH_NAME;
        }
        if (entry->metatable || object.metatable || object.properties.get(out.key) ||
            object.watchers.get_entry(out.key) || object.accessors.get_entry(out.key) ||
            object.attributes.get_entry(out.key) || object.methods.find(out.key) != object.methods.end())
        {
            return FRE_ILLEGAL_STATE;
        }
        out.object = entry->object;
        return FRE_OK;
    }
    if (date || spatial)
    {
        out.object = entry->object;
        return FRE_OK;
    }
    if (matrix)
    {
        while (out.index < fvm_fre::MatrixSlots && out.key != fvm_avm2::matrix_field_name(out.index))
        {
            ++out.index;
        }
        if (out.index == fvm_fre::MatrixSlots)
        {
            return FRE_NO_SUCH_NAME;
        }
        out.object = entry->object;
        out.indexed = true;
        out.value = out.object->indexed.get(out.index);
        return fvm_fre::matrix_fields(*out.object,write ? 1U << out.index : 0U);
    }
    if (out.bytes)
    {
        return fvm_fre::byte_property(*out.bytes, out.key.c_str(), write);
    }
    if (bitmap)
    {
        if (out.key == "rect")
        {
            out.region = entry;
            return write ? fvm_fre::bitmap_rect(*frame,*entry,0) : FRE_OK;
        }
        out.value = &out.scalar;
        return fvm_fre::bitmap_property(*entry,out.key.c_str(),write,out.scalar);
    }
    if (color)
    {
        out.value = &out.scalar;
        return color_property(*frame, *entry->object, write, out);
    }
    if (coordinates)
    {
        unsigned index = 0;
        while (index < coordinates && out.key != fvm_fre::coordinate_name(index))
        {
            ++index;
        }
        if (index == coordinates)
        {
            return derived_property(*frame,*entry->object,coordinates==4,write,out);
        }
        if (entry->object->methods.find(out.key) != entry->object->methods.end())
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
        /* [GC:] EN: Only records allocated in this frame can acquire slots.
         * Aliases share the same rooted identity. Never change the shape
         * of an input object, a native geometry value or a prototype.
         * RU: Добавлять поля только записям, созданным в текущем кадре.
         * Ссылки разделяют удерживаемый объект. Не менять набор полей
         * входного объекта, геометрии и прототипа. */
        if (!write || coordinates || flags || out.key == "constructor" ||
            !frame->fresh_objects.get_entry(reinterpret_cast<uintptr_t>(&object)))
        {
            return FRE_NO_SUCH_NAME;
        }
        const FVM_Object *base = object.prototype;
        if (!base || base->properties.get(out.key) || base->accessors.get_entry(out.key) ||
            base->watchers.get_entry(out.key) || base->methods.find(out.key) != base->methods.end() ||
            base->attributes.get_entry(out.key) || (out.indexed && base->indexed.get(out.index)))
        {
            return FRE_NO_SUCH_NAME;
        }
        out.creation = sizeof(FVM_Value) + (out.indexed ? 0U : length + 1U);
        return FRE_OK;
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
        if (property.object && property.object->resource_kind == FVM_RESOURCE_AVM2_INSTANCE)
        {
            return fvm_fre::guest_property(token,property.key.c_str(),0,value,thrownException);
        }
        if (property.object && property.object->resource_kind == FVM_RESOURCE_AVM2_VECTOR)
        {
            const fvm_avm2::VectorValue &vector = *static_cast<fvm_avm2::VectorValue *>(property.object->resource);
            FVM_Value result;
            if (property.key == "fixed")
            {
                fvm_value_boolean(&result,vector.fixed);
            }
            else
            {
                fvm_value_number(&result,static_cast<double>(vector.elements.size()));
            }
            return fvm_fre::current->store(result,value);
        }
        if (property.object && (property.object->resource_kind == FVM_RESOURCE_AVM2_VECTOR3D ||
            property.object->resource_kind == FVM_RESOURCE_AVM2_MATRIX3D))
        {
            return fvm_fre::spatial_member(*fvm_fre::current,*property.object,property.key.c_str(),true,0,0,value);
        }
        if (property.object && property.object->resource_kind == FVM_RESOURCE_DATE)
        {
            return fvm_fre::date_member(*fvm_fre::current,*property.object,property.key.c_str(),true,0,0,value);
        }
        if (property.region)
        {
            return fvm_fre::bitmap_rect(*fvm_fre::current,*property.region,value);
        }
        if (property.derived)
        {
            return access_derived(*fvm_fre::current,property,0,value);
        }
        if (property.bytes)
        {
            return fvm_fre::read_byte_property(*fvm_fre::current, *property.bytes, property.key.c_str(), value);
        }
        if (property.color)
        {
            const FREResult read = access_color(*fvm_fre::current, property, 0);
            if (read != FRE_OK)
            {
                return read;
            }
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
        if (property.object && property.object->resource_kind == FVM_RESOURCE_AVM2_INSTANCE)
        {
            return fvm_fre::guest_property(token,property.key.c_str(),&value,0,thrownException);
        }
        if (property.object && property.object->resource_kind == FVM_RESOURCE_AVM2_VECTOR)
        {
            if (property.key == "fixed")
            {
                if (entry->metatable || entry->type != FVM_VALUE_BOOLEAN)
                {
                    return FRE_TYPE_MISMATCH;
                }
                static_cast<fvm_avm2::VectorValue *>(property.object->resource)->fixed = entry->boolean != 0;
                return FRE_OK;
            }
            uint32_t length = 0;
            const FREResult checked = fvm_fre_collections::vector_length(*entry,length);
            return checked == FRE_OK ? FRESetArrayLength(token,length) : checked;
        }
        if (property.object && (property.object->resource_kind == FVM_RESOURCE_AVM2_VECTOR3D ||
            property.object->resource_kind == FVM_RESOURCE_AVM2_MATRIX3D))
        {
            return fvm_fre::spatial_member(frame,*property.object,property.key.c_str(),true,1,&value,0);
        }
        if (property.object && property.object->resource_kind == FVM_RESOURCE_DATE)
        {
            return fvm_fre::date_member(frame,*property.object,property.key.c_str(),true,1,&value,0);
        }
        if (property.derived)
        {
            return access_derived(frame,property,entry,0);
        }
        if (property.bytes)
        {
            return fvm_fre::write_byte_property(frame, *property.bytes, property.key.c_str(), *entry);
        }
        if (property.color)
        {
            return access_color(frame, property, entry);
        }
        if ((property.object->resource_kind == FVM_RESOURCE_POINT ||
             property.object->resource_kind == FVM_RESOURCE_RECTANGLE ||
             property.object->resource_kind == FVM_RESOURCE_AVM2_MATRIX) &&
            (entry->metatable || !fvm_fre::coordinate_value(*entry)))
        {
            return FRE_TYPE_MISMATCH;
        }
        FVM_Value stored = *entry;
        const size_t cost = property.creation +
            (stored.type == FVM_VALUE_STRING ? stored.string_size + 1U : 0U);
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
