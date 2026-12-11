/* FlashVM: Built-in ActionScript objects: date.
 * File: src/standard/date.cpp.
 */

#include "date_state.hpp"
#include "date_calendar.hpp"
#include "attribute_stage.hpp"
#include "date_constants.h"
#include "constructor_identity.hpp"
#include "../core/object_root_scope.hpp"
#include "../avm1/coercion.hpp"
#include "flashvm/standard.h"
#include "flashvm/property.h"
#include "../../ports/clock_port.h"
#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
using fvm_date_calendar::Fields;
using fvm_date_calendar::Months;
using fvm_date_calendar::Weekdays;
using fvm_date_calendar::clip;
using fvm_date_calendar::days;
using fvm_date_calendar::finite;
using fvm_date_calendar::integer;
using fvm_date_calendar::invalid;
using fvm_date_calendar::make;
using fvm_date_calendar::normalized_utc;
using fvm_date_calendar::split;


enum
{
    DATE_OBJECT = FVM_RESOURCE_DATE,
    DATE_CLASS = FVM_RESOURCE_DATE_CLASS,
    DATE_GENERIC_PROTOTYPE = FVM_RESOURCE_OBJECT /* Loaded prototype has no native timestamp. */
};


/* Loaded minute setters use signed 32-bit truncation with an invalid sentinel.
 * NaN, infinities and values outside the signed range become INT32_MIN. */
double minute_component(double v)
{
    return v >= -2147483648.0 && v <= 2147483647.0 ? integer(v) : -2147483648.0;
}


#include "date_legacy_fields.inc"


/* Format one timestamp through the existing local calendar adapter. */
FVM_Result format_time(FVM_Context *c, double t, FVM_Value *out)
{
    if (!finite(t))
    {
        return fvm_value_string(out, "Invalid Date");
    }
    double east = 0;
    if (!fvm_port_calendar_offset(t, &east))
    {
        return FVM_UNSUPPORTED;
    }

    /* Initialization / Инициализация локального состояния. */
    Fields f = split(t + east * 60000);
    if (c->swf_loaded)
    {
        f.hour = loaded_hours(t + east * 60000);
    }
    int offset = (int)std::fabs(east);
    char buffer[128];
    /* Loaded Date text leaves the day unpadded, unlike the retained host spelling. */
    const char *format =
        c->swf_loaded ? "%s %s %d %02d:%02d:%02d GMT%c%02d%02d %ld" : "%s %s %02d %02d:%02d:%02d GMT%c%02d%02d %ld";
    std::sprintf(buffer,
                 format,
                 Weekdays[(unsigned int)f.weekday],
                 Months[(unsigned int)f.month],
                 (int)f.day,
                 (int)f.hour,
                 (int)f.minute,
                 (int)f.second,
                 east < 0 ? '-' : '+',
                 offset / 60,
                 offset % 60,
                 (long)f.year);

    /* Initialization / Инициализация локального состояния. */
    FVM_Value v;
    fvm_value_string(&v, buffer);
    return fvm_value_to_string(c, &v, out);
}


/* Format native Date data; unloaded wrong receivers retain the host guard. */
FVM_Result text(FVM_Context *c, FVM_Object *o, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    return date(o) ? format_time(c, o->resource_result.number, out) : FVM_INVALID_ARGUMENT;
}


/* Compute and return components. */
FVM_Result components(FVM_Context *c, unsigned int n, const FVM_Value *args, bool local, double &out)
{

    /* Initialization / Инициализация локального состояния. */
    Fields f;
    double *fields[] = {&f.year, &f.month, &f.day, &f.hour, &f.minute, &f.second, &f.ms};
    double defaults[] = {invalid(), invalid(), 1, 0, 0, 0, 0};
    for (unsigned int i = 0; i < 7; ++i)
    {
        FVM_Result r = number_arg(c, n, args, i, defaults[i], *fields[i]);
        if (r != FVM_OK)
        {
            return r;
        }
        if (!finite(*fields[i]))
        {
            out = invalid();
            return FVM_OK;
        }
    }
    /* Loaded component construction also offsets negative years below 100.
     * Host construction retains the ordinary 0..99 adjustment. */
    if (c->swf_loaded ? f.year < 100 : f.year >= 0 && f.year <= 99)
    {
        f.year += 1900;
    }
    if (local)
    {
        return normalized_utc(f, out);
    }
    out = clip(make(f));
    return FVM_OK;
}


/* Compute and return utc. */
FVM_Result utc(FVM_Context *c, FVM_Object *, unsigned int n, const FVM_Value *args, FVM_Value *out, void *)
{

    /* Initialization / Инициализация локального состояния. */
    double t = 0;
    FVM_Result r = components(c, n, args, false, t);
    if (r == FVM_OK)
    {
        fvm_value_number(out, t);
    }
    return r;
}


/* Initialize a prepared loaded receiver, or allocate using the historical host lookup. */
FVM_Result
constructor(FVM_Context *c, unsigned int n, const FVM_Value *a, FVM_Value *out, void *userdata, FVM_Object *prepared)
{

    /* Initialization / Инициализация локального состояния. */
    double t = 0;
    FVM_Result r = FVM_OK;
    if (!n)
    {
        if (!fvm_port_clock_ms(&t))
        {
            return FVM_ERROR;
        }
        t = clip(t);
    }
    else if (n == 1)
    {
        r = fvm_value_to_number(c, a, &t);
        /* Loaded single-timestamp construction retains bounded fractional data.
         * Keep the existing range/nonfinite guard until the calendar engine is audited. */
        if (!c->swf_loaded || !finite(t) || std::fabs(t) > FVM_DATE_TIME_CLIP_LIMIT)
        {
            t = clip(t);
        }
    }
    else
    {
        r = components(c, n, a, true, t);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    FVM_Object *o = prepared;
    if (!o)
    {
        FVM_Value proto;
        r = fvm_object_get(c, (FVM_Object *)userdata, "prototype", &proto);
        if (r != FVM_OK)
        {
            return r;
        }
        if (proto.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = fvm_object_create(c, &o);
        if (r != FVM_OK)
        {
            return r;
        }
        o->resource_kind = DATE_OBJECT;
        o->prototype = proto.object;
    }
    o->resource_result_valid = true;
    fvm_value_number(&o->resource_result, t);
    fvm_value_undefined(out);

    /* Computation / Вычисление и обновление состояния. */
    out->type = FVM_VALUE_OBJECT;
    out->object = o;
    return FVM_OK;
}


/* Loaded Date() returns current local time as text without coercing arguments.
 * The captured class retains the historical unloaded constructor fallback. */
FVM_Result
date_call(FVM_Context *c, FVM_Object *, unsigned int count, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    if (!c->swf_loaded)
    {
        return constructor(c, count, args, out, userdata, 0);
    }
    double timestamp = 0;
    if (!fvm_port_clock_ms(&timestamp))
    {
        return FVM_ERROR;
    }
    return format_time(c, timestamp, out);
}


#include "date_legacy_methods.inc"
} // namespace
/* Build constructor and prototype for date. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
FVM_Result
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
fvm_date_stage(FVM_Context *c,
               fvm_detail::map<fvm_detail::string, FVM_Value> &globals,
               /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
               fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &constructors,
               fvm_detail::map<fvm_detail::string, FVM_NativeEntry> &functions)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Object *klass = 0, *proto = 0;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Result r = fvm_object_create(c, &klass);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    r = fvm_object_create(c, &proto);
    /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (r != FVM_OK)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return r;
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    klass->resource_kind = DATE_CLASS;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    proto->resource_kind = c->swf_loaded ? DATE_GENERIC_PROTOTYPE : DATE_OBJECT;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    proto->resource_result_valid = !c->swf_loaded;

    /* Initialization / Инициализация локального состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    if (c->swf_loaded)
    {
        fvm_value_undefined(&proto->resource_result);
    }
    else
    {
        fvm_value_number(&proto->resource_result, invalid());
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Value v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    fvm_value_undefined(&v);

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    v.type = FVM_VALUE_OBJECT;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    v.object = klass;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    globals["Date"] = v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    proto->properties["constructor"] = v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    v.object = proto;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    klass->properties["prototype"] = v;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_NativeEntry e;
    /* [GC:] Обходим корни, ссылки или записи кучи в этой фазе сборки. */
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        e.callback = methods[i].callback;
        /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
        proto->methods[methods[i].name] = e;
        proto->attributes[methods[i].name] = c->swf_loaded ? 3 : 1;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }

    /* Computation / Вычисление и обновление состояния. */
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    e.callback = loaded_utc;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    klass->methods["UTC"] = e;
    if (c->swf_loaded)
    {
        klass->attributes["UTC"] = 7;
    }
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    e.callback = loaded_constructor;
    /* [GC:] Сохраняем захваченный объект как трассируемый корень нативного обработчика. */
    e.root = klass;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    e.userdata = klass;
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    constructors["Date"] = e;
    /* [GC:] Retain the class for unloaded function fallback and transported aliases. */
    e.callback = date_call;
    functions["Date"] = e;
    /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
    return FVM_OK;
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}


/* Validate date. */
FVM_Result fvm_date_validate(FVM_Context *c)
{
    FVM_Value v;
    return fvm_get_global(c, "Date", &v) == FVM_OK && v.type == FVM_VALUE_OBJECT &&
                   v.object->resource_kind == DATE_CLASS
               ? FVM_OK
               : FVM_INVALID_ARGUMENT;
}


/* [GC:] Prepare class and per-method flags independently of optional invalid-payload activation.
 * Individual user descriptors and flags retain their shapes before any primitive commits. */
void fvm_date_prepare_loaded(FVM_Context *c, FVM_DatePrototypeActivation &out)
{
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator ctor = c->constructors.find("Date");
    if (ctor == c->constructors.end() || ctor->second.callback != loaded_constructor || !ctor->second.root)
    {
        return;
    }
    FVM_Object *klass = ctor->second.root;
    /* UTC belongs to the captured class, independent of its public prototype slot. */
    out.class_attributes = klass->attributes;
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator utc = klass->methods.find("UTC");
    fvm_detail::map<fvm_detail::string, unsigned int>::iterator utc_flags = klass->attributes.find("UTC");
    if (utc != klass->methods.end() && utc->second.callback == loaded_utc && utc_flags != klass->attributes.end() &&
        utc_flags->second == FVM_PROPERTY_DONT_ENUM && klass->properties.find("UTC") == klass->properties.end() &&
        klass->accessors.find("UTC") == klass->accessors.end())
    {
        out.class_attributes["UTC"] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
    out.klass = klass;
    fvm_detail::map<fvm_detail::string, FVM_Value>::iterator stored = klass->properties.find("prototype");
    if (stored == klass->properties.end() || stored->second.type != FVM_VALUE_OBJECT)
    {
        return;
    }
    FVM_Object *proto = stored->second.object;
    if (!proto || proto->resource_kind != DATE_OBJECT)
    {
        return;
    }
    /* Attribute preparation is independent of the native payload activation guard. */
    out.prototype_attributes = proto->attributes;
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        fvm_stage_default_method_flags(
            proto, methods[i].name, methods[i].callback, FVM_PROPERTY_BUILTIN_FLAGS, out.prototype_attributes);
    }
    out.attribute_prototype = proto;
    if (!date(proto) || proto->resource_result.number == proto->resource_result.number)
    {
        return;
    }
    fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator method = proto->methods.find("getTime");
    if (method == proto->methods.end() || method->second.callback != loaded_value)
    {
        return;
    }
    out.prototype = proto;
}


/* Publish the prepared Date layout and flag tables without a failing operation. */
void fvm_date_commit_loaded(FVM_DatePrototypeActivation &prepared)
{
    if (prepared.klass)
    {
        prepared.klass->attributes.swap(prepared.class_attributes);
    }
    if (prepared.attribute_prototype)
    {
        prepared.attribute_prototype->attributes.swap(prepared.prototype_attributes);
    }
    if (!prepared.prototype)
    {
        return;
    }
    prepared.prototype->resource_kind = DATE_GENERIC_PROTOTYPE;
    prepared.prototype->resource_result_valid = false;
    fvm_value_undefined(&prepared.prototype->resource_result);
}


/* Map a native date callback to its stable serialization identifier. */
unsigned long fvm_date_callback_id(FVM_NativeFunction callback)
{
    if (callback == date_call)
    {
        return 752;
    }
    if (callback == loaded_constructor)
    {
        return 751;
    }
    if (callback == loaded_utc)
    {
        return 750;
    }
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); ++i)
    {
        if (callback == methods[i].callback)
        {
            return 700 + (unsigned long)i;
        }
    }
    return 0;
}


/* Restore a native date callback from its stable serialization identifier. */
FVM_NativeFunction fvm_date_callback_from_id(unsigned long id)
{
    if (id == 752)
    {
        return date_call;
    }
    if (id == 751)
    {
        return loaded_constructor;
    }
    if (id == 750)
    {
        return loaded_utc;
    }
    return id >= 700 && id < 700 + sizeof(methods) / sizeof(methods[0]) ? methods[id - 700].callback : 0;
}
