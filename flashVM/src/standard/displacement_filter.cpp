/* Copyright (c) 2026 bhgv
 * EN: Expose DisplacementMapFilter construction, property coercion and independent clone state.
 * RU: Конструктор DisplacementMapFilter, преобразование свойств и независимое состояние копий.
 */
#include "displacement_filter.hpp"
#include "bitmap_state.hpp"
#include "movieclip_storage.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/property_lookup.hpp"
#include "../core/string_internal.hpp"
#include "flashvm/exception.h"
#include "flashvm/property.h"
#include "flashvm/standard.h"
#include <cstring>

namespace
{
using namespace fvm_geometry_detail;
using fvm_movieclip_storage::private_object;

const char opacity_key[] = "$displacementOpacity";  /* Optional exact script alpha beside the raster byte. */
const char state_key[] = "$displacementState";      /* Hidden edge to normalized filter state. */
const unsigned long construct_id = 5040UL;          /* Stable constructor ID in transferred graphs. */
const unsigned long clone_id = 5041UL;              /* Stable clone ID. */
const unsigned long property_id = 5042UL;           /* First alternating getter/setter ID. */
const char *const modes[] = {"wrap", "clamp", "ignore", "color"}; /* Public names in native mode order. */


/* EN: Borrow the private record or return null after an invalid receiver.
 * RU: Заимствовать закрытую запись или вернуть null при недопустимом получателе. */
FVM_Object *state(FVM_Context *context, FVM_Object *filter)
{
    FVM_Object *data = 0;
    return filter && filter->owner == context && private_object(filter, state_key, data) == FVM_OK ? data : 0;
}


/* EN: Saturate a numeric property, including NaN. / RU: Ограничить число, включая NaN. */
double bounded(double value, double low, double high)
{
    return value != value ? 0 : value < low ? low : value > high ? high : value;
}


/* [GC:] EN: Read both own coordinates. Preserve the first ActionScript exception while coercing the second.
 * RU: Прочитать обе собственные координаты. Сохранить первое исключение при преобразовании второй. */
FVM_Result map_point(FVM_Context *context, FVM_Object *data, const FVM_Value &value)
{
    FVM_NativeCallGuard guard(context);
    long px = 0, py = 0;
    FVM_Result result = FVM_OK;
    if (value.type == FVM_VALUE_OBJECT)
    {
        const Properties::const_iterator x = fvm_property_find(context, value.object->properties, fvm_detail::string("x"));
        const bool has_x = x != value.object->properties.end();
        const FVM_Value horizontal = has_x ? x->second : scalar(0);
        double converted_x = 0, converted_y = 0;
        result = fvm_value_to_number(context, &horizontal, &converted_x);
        if (result != FVM_OK && result != FVM_EXCEPTION)
        {
            return result;
        }
        const bool suspended = result == FVM_EXCEPTION;
        FVM_Value exception;
        FVM_ExceptionInfo fault;
        bool value_pending = false, fault_pending = false;
        if (suspended)
        {
            exception = context->exception_value;
            fault = context->fault;
            value_pending = context->exception_pending;
            fault_pending = context->fault_pending;
            fvm_exception_clear(context);
        }
        const Properties::const_iterator y = fvm_property_find(context, value.object->properties, fvm_detail::string("y"));
        const bool has_y = y != value.object->properties.end();
        const FVM_Value vertical_value = has_y ? y->second : scalar(0);
        const FVM_Result vertical = fvm_value_to_number(context, &vertical_value, &converted_y);
        if (suspended)
        {
            context->exception_value = exception;
            context->fault = fault;
            context->exception_pending = value_pending;
            context->fault_pending = fault_pending;
        }
        if (has_x && has_y)
        {
            px = suspended ? FVM_DISPLACEMENT_INT_MIN :
                static_cast<long>(bounded(converted_x, FVM_DISPLACEMENT_INT_MIN, FVM_DISPLACEMENT_INT_MAX));
            py = vertical == FVM_OK ?
                static_cast<long>(bounded(converted_y, FVM_DISPLACEMENT_INT_MIN, FVM_DISPLACEMENT_INT_MAX)) :
                FVM_DISPLACEMENT_INT_MIN;
        }
        if (!suspended)
        {
            result = vertical;
        }
    }
    if (result == FVM_OK || result == FVM_EXCEPTION)
    {
        data->indexed[FVM_DISPLACEMENT_MAP_X_SLOT] = scalar(px);
        data->indexed[FVM_DISPLACEMENT_MAP_Y_SLOT] = scalar(py);
    }
    return result;
}


/* [GC:] EN: Normalize one public property without changing the others.
 * RU: Нормализовать одно открытое свойство, не меняя остальные. */
FVM_Result assign(FVM_Context *context, FVM_Object *data, unsigned int slot, const FVM_Value &input)
{
    if (slot == FVM_DISPLACEMENT_MAP_SLOT)
    {
        if (input.type == FVM_VALUE_OBJECT && fvm_bitmap_pixels(input.object))
        {
            data->indexed[slot] = input;
        }
        return FVM_OK;
    }
    if (slot == FVM_DISPLACEMENT_MAP_X_SLOT)
    {
        return map_point(context, data, input);
    }
    FVM_Value value;
    if (slot == FVM_DISPLACEMENT_MODE_SLOT)
    {
        const FVM_Result result = fvm_exec_to_string(context, &input, &value);
        if (result != FVM_OK)
        {
            return result;
        }
        unsigned int mode = FVM_DISPLACEMENT_WRAP;
        for (unsigned int i = FVM_DISPLACEMENT_CLAMP; i <= FVM_DISPLACEMENT_COLOR; ++i)
        {
            const size_t width = std::strlen(modes[i]);
            if (fvm_string_size(value) == width && std::memcmp(value.string, modes[i], width) == 0)
            {
                mode = i;
                break;
            }
        }
        data->indexed[slot] = scalar(mode);
        return FVM_OK;
    }
    const bool rounded = slot == FVM_DISPLACEMENT_COMPONENT_X_SLOT || slot == FVM_DISPLACEMENT_COMPONENT_Y_SLOT ||
        slot == FVM_DISPLACEMENT_COLOR_SLOT;
    const FVM_Result result = fvm_exec_to_number(context, rounded, &input, &value);
    if (result == FVM_OK)
    {
        if (slot == FVM_DISPLACEMENT_COLOR_SLOT)
        {
            value.number = static_cast<unsigned long>(static_cast<long>(value.number)) & FVM_DISPLACEMENT_MAX_RGB;
        }
        else if (slot == FVM_DISPLACEMENT_ALPHA_SLOT)
        {
            const double opacity = bounded(value.number, 0, 1);
            data->properties[opacity_key] = scalar(opacity);
            value.number = static_cast<unsigned int>(opacity * 255);
        }
        else if (!rounded)
        {
            value.number = static_cast<float>(bounded(value.number, -FVM_DISPLACEMENT_SCALE_MAX, FVM_DISPLACEMENT_SCALE_MAX));
        }
        data->indexed[slot] = value;
    }
    return result;
}


/* [GC:] EN: Project one stored property, creating a detached Point for the map origin.
 * RU: Вернуть одно свойство, создавая отдельный Point для начала карты. */
template <unsigned int slot>
FVM_Result get(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *bindings)
{
    FVM_Object *data = state(context, self);
    if (!data)
    {
        return FVM_OK;
    }
    const fvm_movieclip_storage::Slots::const_iterator current = data->indexed.find(slot);
    if (current == data->indexed.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (slot == FVM_DISPLACEMENT_MAP_X_SLOT || slot == FVM_DISPLACEMENT_MODE_SLOT || slot == FVM_DISPLACEMENT_ALPHA_SLOT)
    {
        FVM_Displacement parameters;
        FVM_Object *map = 0;
        if (!fvm_displacement_restore(data, parameters, map))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (slot == FVM_DISPLACEMENT_MAP_X_SLOT)
        {
            const FVM_Value point[] = {scalar(parameters.map_x), scalar(parameters.map_y)};
            return new_point(context, bindings, point, out);
        }
        if (slot == FVM_DISPLACEMENT_MODE_SLOT)
        {
            return fvm_value_string(out, modes[parameters.mode]);
        }
        if (fvm_movieclip_storage::field(data, opacity_key, *out) != FVM_OK)
        {
            *out = scalar(parameters.color.a / 255.0);
        }
    }
    else
    {
        *out = current->second;
    }
    return FVM_OK;
}


/* [GC:] EN: Apply a setter to a native receiver. / RU: Вызвать сеттер нативного получателя. */
template <unsigned int slot>
FVM_Result put(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *values, FVM_Value *, void *)
{
    FVM_Object *data = state(context, self);
    return data && count ? assign(context, data, slot, values[0]) : FVM_OK;
}


/* EN: Link one accessor pair to its constructor argument position.
 * RU: Связать пару обработчиков с позицией параметра конструктора. */
struct Property
{
    const char *name;          /* Public ActionScript property. */
    unsigned int slot;        /* First private slot for the value. */
    FVM_NativeFunction get;   /* Native getter with a retained factory. */
    FVM_NativeFunction put;   /* Native setter. */
};

const Property properties[] = { /* Constructor order and persistent accessor graph IDs. */
    {"mapBitmap", FVM_DISPLACEMENT_MAP_SLOT, get<FVM_DISPLACEMENT_MAP_SLOT>, put<FVM_DISPLACEMENT_MAP_SLOT>},
    {"mapPoint", FVM_DISPLACEMENT_MAP_X_SLOT, get<FVM_DISPLACEMENT_MAP_X_SLOT>, put<FVM_DISPLACEMENT_MAP_X_SLOT>},
    {"componentX", FVM_DISPLACEMENT_COMPONENT_X_SLOT, get<FVM_DISPLACEMENT_COMPONENT_X_SLOT>,
        put<FVM_DISPLACEMENT_COMPONENT_X_SLOT>},
    {"componentY", FVM_DISPLACEMENT_COMPONENT_Y_SLOT, get<FVM_DISPLACEMENT_COMPONENT_Y_SLOT>,
        put<FVM_DISPLACEMENT_COMPONENT_Y_SLOT>},
    {"scaleX", FVM_DISPLACEMENT_SCALE_X_SLOT, get<FVM_DISPLACEMENT_SCALE_X_SLOT>, put<FVM_DISPLACEMENT_SCALE_X_SLOT>},
    {"scaleY", FVM_DISPLACEMENT_SCALE_Y_SLOT, get<FVM_DISPLACEMENT_SCALE_Y_SLOT>, put<FVM_DISPLACEMENT_SCALE_Y_SLOT>},
    {"mode", FVM_DISPLACEMENT_MODE_SLOT, get<FVM_DISPLACEMENT_MODE_SLOT>, put<FVM_DISPLACEMENT_MODE_SLOT>},
    {"color", FVM_DISPLACEMENT_COLOR_SLOT, get<FVM_DISPLACEMENT_COLOR_SLOT>, put<FVM_DISPLACEMENT_COLOR_SLOT>},
    {"alpha", FVM_DISPLACEMENT_ALPHA_SLOT, get<FVM_DISPLACEMENT_ALPHA_SLOT>, put<FVM_DISPLACEMENT_ALPHA_SLOT>}};
const size_t property_count = sizeof(properties) / sizeof(properties[0]); /* Number of public fields. */


/* [GC:] EN: Construct a filter from normalized defaults and counted arguments.
 * RU: Создать фильтр из значений по умолчанию и переданных аргументов. */
FVM_Result construct(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *out,
    void *bindings)
{
    FVM_Object *klass = 0, *object = 0;
    FVM_Result result = captured_class(context, bindings, "DisplacementMapFilter", klass);
    if (result == FVM_OK)
    {
        result = fvm_displacement_create(context, klass, FVM_Displacement(), 0, &object);
    }
    FVM_Object *data = result == FVM_OK ? state(context, object) : 0;
    for (size_t i = 0; result == FVM_OK && i < argc && i < property_count; ++i)
    {
        result = assign(context, data, properties[i].slot, argv[i]);
    }
    if (result == FVM_OK)
    {
        *out = managed(object);
    }
    return result;
}


/* [GC:] EN: Clone parameters and retain the same map data.
 * RU: Клонировать параметры и сохранить ссылку на ту же карту. */
FVM_Result clone(FVM_Context *context, FVM_Object *self, unsigned int, const FVM_Value *, FVM_Value *out, void *bindings)
{
    FVM_Displacement parameters;
    FVM_Object *map = 0, *klass = 0, *copy = 0;
    if (!fvm_displacement_read(context, self, parameters, map))
    {
        return FVM_OK;
    }
    FVM_Result result = captured_class(context, bindings, "DisplacementMapFilter", klass);
    if (result == FVM_OK)
    {
        result = fvm_displacement_create(context, klass, parameters, map, &copy);
    }
    if (result == FVM_OK)
    {
        FVM_Value opacity;
        if (fvm_movieclip_storage::field(state(context, self), opacity_key, opacity) == FVM_OK)
        {
            state(context, copy)->properties[opacity_key] = opacity;
        }
        *out = managed(copy);
    }
    return result;
}
}


/* [GC:] EN/RU: See displacement_filter.hpp. / См. displacement_filter.hpp. */
bool fvm_displacement_instance(FVM_Context *context, FVM_Object *filter)
{
    if (!filter || !filter->prototype || !state(context, filter))
    {
        return false;
    }
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &methods = filter->prototype->methods;
    const fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::const_iterator method = methods.find("clone");
    return method != methods.end() && method->second.callback == clone;
}


/* [GC:] EN/RU: See displacement_filter.hpp. / См. displacement_filter.hpp. */
bool fvm_displacement_read(FVM_Context *context, FVM_Object *filter, FVM_Displacement &parameters, FVM_Object *&map)
{
    return fvm_displacement_restore(state(context, filter), parameters, map);
}


/* [GC:] EN/RU: See displacement_filter.hpp. / См. displacement_filter.hpp. */
FVM_Result fvm_displacement_create(FVM_Context *context, FVM_Object *klass, const FVM_Displacement &parameters,
    FVM_Object *map, FVM_Object **out)
{
    FVM_Object *prototype = 0, *filter = 0, *data = 0;
    FVM_Result result = private_object(klass, "prototype", prototype);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &filter);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &data);
    }
    if (result == FVM_OK)
    {
        fvm_displacement_store(data, parameters, map);
        filter->prototype = prototype;
        filter->properties[state_key] = managed(data);
        filter->attributes[state_key] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        *out = filter;
    }
    return result;
}


/* [GC:] EN/RU: See displacement_filter.hpp. / См. displacement_filter.hpp. */
FVM_Result fvm_displacement_stage(FVM_Context *context, FVM_Object *space, FVM_Object *bindings, FVM_Object *base,
    FVM_Object *function, fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &constructors)
{
    FVM_Object *klass = 0, *prototype = 0;
    FVM_Result result = fvm_object_create(context, &klass);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &prototype);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    klass->prototype = function;
    prototype->prototype = base;
    klass->properties["prototype"] = managed(prototype);
    klass->attributes["prototype"] = FVM_PROPERTY_BUILTIN_FLAGS;
    prototype->properties["constructor"] = managed(klass);
    prototype->attributes["constructor"] = FVM_PROPERTY_BUILTIN_FLAGS;
    FVM_NativeEntry entry;
    entry.callback = construct;
    entry.root = bindings;
    entry.userdata = bindings;
    klass->constructable = klass->invocable = entry;
    constructors["flash.filters.DisplacementMapFilter"] = entry;
    entry.callback = clone;
    prototype->methods["clone"] = entry;
    prototype->attributes["clone"] = FVM_PROPERTY_BUILTIN_FLAGS;
    for (size_t i = 0; i < property_count; ++i)
    {
        FVM_AccessorEntry accessor;
        accessor.getter = properties[i].get;
        accessor.setter = properties[i].put;
        accessor.root = bindings;
        accessor.userdata = bindings;
        prototype->accessors[properties[i].name] = accessor;
        prototype->attributes[properties[i].name] = FVM_PROPERTY_BUILTIN_FLAGS;
    }
    space->properties["DisplacementMapFilter"] = managed(klass);
    bindings->properties["DisplacementMapFilter"] = managed(klass);
    return FVM_OK;
}


/* EN/RU: See displacement_filter.hpp. / См. displacement_filter.hpp. */
unsigned long fvm_displacement_callback_id(FVM_NativeFunction callback)
{
    if (callback == construct || callback == clone)
    {
        return callback == construct ? construct_id : clone_id;
    }
    for (size_t i = 0; i < property_count; ++i)
    {
        if (callback == properties[i].get || callback == properties[i].put)
        {
            return property_id + i * 2 + (callback == properties[i].put);
        }
    }
    return 0;
}


/* EN/RU: See displacement_filter.hpp. / См. displacement_filter.hpp. */
FVM_NativeFunction fvm_displacement_callback_from_id(unsigned long id)
{
    if (id == construct_id || id == clone_id)
    {
        return id == construct_id ? construct : clone;
    }
    if (id < property_id || id - property_id >= property_count * 2)
    {
        return 0;
    }
    const unsigned long offset = id - property_id;
    return offset % 2 ? properties[offset / 2].put : properties[offset / 2].get;
}
