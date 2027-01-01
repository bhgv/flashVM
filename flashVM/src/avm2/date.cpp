/* Copyright (c) 2026 bhgv
 * EN: Expose AS3 Date construction, native fields and methods.
 * RU: Реализовать создание Date, нативные поля и методы AS3.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "date.hpp"
#include "date_data.hpp"
#include "host_bindings.hpp"
#include "../standard/date_constants.h"
#include "../../ports/clock_port.h"
#include <algorithm>

namespace fvm_avm2
{
namespace
{
using fvm_date_calendar::Fields;
using fvm_date_calendar::invalid;
using fvm_date_calendar::finite;
using fvm_date_calendar::integer;
using fvm_date_calendar::split;
using fvm_date_calendar::clip;
using fvm_date_calendar::make;
using fvm_date_calendar::normalized_utc;


/* EN: Group a Date field's public spellings and its native value.
 * RU: Объединить открытые имена поля Date и его нативное значение. */
struct Field
{
    const char *property;  /* Public property name. */
    const char *get;       /* The corresponding getter method. */
    const char *set;       /* The setter method, or null for read-only access. */
    double Fields::*slot;  /* Calendar field, or null for time and timezone. */
    size_t width;          /* Maximum formals for the setter. */
    bool utc;              /* The projection is in UTC. */
};

const Field FieldsByName[] = {
    {"fullYear", "getFullYear", "setFullYear", &Fields::year, 3, false},
    {"month", "getMonth", "setMonth", &Fields::month, 2, false},
    {"date", "getDate", "setDate", &Fields::day, 1, false},
    {"hours", "getHours", "setHours", &Fields::hour, 4, false},
    {"minutes", "getMinutes", "setMinutes", &Fields::minute, 3, false},
    {"seconds", "getSeconds", "setSeconds", &Fields::second, 2, false},
    {"milliseconds", "getMilliseconds", "setMilliseconds", &Fields::ms, 1, false},
    {"day", "getDay", 0, &Fields::weekday, 0, false},
    {"fullYearUTC", "getUTCFullYear", "setUTCFullYear", &Fields::year, 3, true},
    {"monthUTC", "getUTCMonth", "setUTCMonth", &Fields::month, 2, true},
    {"dateUTC", "getUTCDate", "setUTCDate", &Fields::day, 1, true},
    {"hoursUTC", "getUTCHours", "setUTCHours", &Fields::hour, 4, true},
    {"minutesUTC", "getUTCMinutes", "setUTCMinutes", &Fields::minute, 3, true},
    {"secondsUTC", "getUTCSeconds", "setUTCSeconds", &Fields::second, 2, true},
    {"millisecondsUTC", "getUTCMilliseconds", "setUTCMilliseconds", &Fields::ms, 1, true},
    {"dayUTC", "getUTCDay", 0, &Fields::weekday, 0, true},
    {"time", "getTime", "setTime", 0, 1, true},
    {"timezoneOffset", "getTimezoneOffset", 0, 0, 0, false}
}; /* Flash 9 Date properties and methods. */

const char *const TextMethods[] = {"toString", "toDateString", "toTimeString", "toLocaleString",
    "toLocaleDateString", "toLocaleTimeString", "toUTCString"}; /* DateText order. */


/* EN: Resolve key as a property or a getter/setter method.
 * RU: Разрешить key как свойство или метод чтения/записи. */
const Field *find_field(const FVM_Value &key, bool property, bool &write)
{
    write = false;
    for (size_t i = 0; i < sizeof(FieldsByName) / sizeof(*FieldsByName); ++i)
    {
        const Field &field = FieldsByName[i];
        if (core_name(key, property ? field.property : field.get))
        {
            return &field;
        }
        if (!property && field.set && core_name(key, field.set))
        {
            write = true;
            return &field;
        }
    }
    return 0;
}


/* EN: Return the text style for a recognized method or the out-of-range sentinel.
 * RU: Вернуть стиль текста для известного метода либо номер за пределами списка. */
size_t text_style(const FVM_Value &key)
{
    const size_t count = sizeof(TextMethods) / sizeof(*TextMethods);
    for (size_t i = 0; i < count; ++i)
    {
        if (core_name(key, TextMethods[i]))
        {
            return i;
        }
    }
    return count;
}


/* EN: Project the field with the proper local offset, preserving an invalid timestamp.
 * RU: Вычислить поле с местным смещением и сохранить признак недопустимой даты. */
FVM_Result read_field(const FVM_Object &date, const Field &field, FVM_Value &out)
{
    const double time = date.resource_result.number;
    if (!finite(time) || (!field.slot && field.utc))
    {
        fvm_value_number(&out, time);
        return FVM_OK;
    }
    double east = 0;
    if (!field.utc && !fvm_port_calendar_offset(time, &east))
    {
        return FVM_UNSUPPORTED;
    }
    const Fields local = split(time + east * FVM_DATE_MS_PER_MINUTE);
    fvm_value_number(&out, field.slot ? local.*field.slot : 0.0 - east);
    return FVM_OK;
}


/* EN: Apply supplied components to time, with the AS3 invalid-date recovery rule.
 * RU: Применить заданные поля к time с правилом AS3 восстановления недопустимой даты. */
FVM_Result adjust(double &time, const Field &field, size_t count, const double *values)
{
    if (!field.slot)
    {
        time = clip(count ? values[0] : invalid()) + 0.0;
        return FVM_OK;
    }
    if (!count)
    {
        return FVM_OK;
    }
    double east = 0;
    if (!finite(time))
    {
        if (field.slot != &Fields::year)
        {
            return FVM_OK;
        }
        time = 0;
    }
    else if (!field.utc && !fvm_port_calendar_offset(time, &east))
    {
        return FVM_UNSUPPORTED;
    }
    Fields parts = split(time + east * FVM_DATE_MS_PER_MINUTE);
    double Fields::*const slots[] = {&Fields::year, &Fields::month, &Fields::day, &Fields::hour,
        &Fields::minute, &Fields::second, &Fields::ms};
    size_t first = 0;
    while (slots[first] != field.slot)
    {
        ++first;
    }
    for (size_t i = 0; i < count; ++i)
    {
        parts.*slots[first + i] = integer(values[i]);
    }
    if (!field.utc)
    {
        return normalized_utc(parts, time);
    }
    time = clip(make(parts)) + 0.0;
    return FVM_OK;
}
}


/* EN/RU: See date.hpp. / См. date.hpp. */
size_t date_arity(const FVM_Value &key, bool klass)
{
    if (klass)
    {
        if (core_name(key, "UTC"))
        {
            return FVM_DATE_ARGUMENT_LIMIT;
        }
        return core_name(key, "parse") ? 1 : FVM_AVM2_NO_METHOD;
    }
    bool write;
    const Field *field = find_field(key, false, write);
    if (field)
    {
        return write ? field->width : 0;
    }
    return core_name(key, "valueOf") || text_style(key) <= DateUTC ? 0 : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See date.hpp. / См. date.hpp. */
bool has_date_member(const FVM_Value &key)
{
    bool unused;
    return find_field(key, true, unused) || date_arity(key, false) != FVM_AVM2_NO_METHOD;
}


/* EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result read_date_property(const FVM_Object &date, const FVM_Value &key, FVM_Value &out)
{
    bool unused;
    const Field *field = find_field(key, true, unused);
    return field ? read_field(date, *field, out) : FVM_NOT_FOUND;
}


/* EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result DateOperation::number(const FVM_Value &input, double &out)
{
    FVM_Value value = input;
    const FVM_Result status = frame_.coerce_operand(value, NumberType, FVM_AVM2_NO_CLASS);
    if (status == FVM_OK)
    {
        out = value.number;
    }
    return status;
}


/* EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result DateOperation::components(size_t count, const FVM_Value *args, bool utc, double &out)
{
    const size_t used = std::min(count, static_cast<size_t>(FVM_DATE_ARGUMENT_LIMIT));
    double values[FVM_DATE_ARGUMENT_LIMIT];
    for (size_t i = 0; i < used; ++i)
    {
        const FVM_Result status = number(args[i], values[i]);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return numeric_date_components(values,used,utc,out);
}


/* EN/RU: See date_data.hpp / См. date_data.hpp. */
FVM_Result numeric_date_member(const FVM_Object &date, const FVM_Value &key, bool property,
    size_t count, const double *values, FVM_Value &out, bool &write)
{
    const Field *field = find_field(key,property,write);
    if (!field)
    {
        if (property || !core_name(key,"valueOf"))
        {
            return FVM_NOT_FOUND;
        }
        out = date.resource_result;
        return count ? FVM_INVALID_ARGUMENT : FVM_OK;
    }
    if (property && count)
    {
        if (!field->set)
        {
            return FVM_NOT_FOUND;
        }
        write = true;
    }
    if (count > (write ? field->width : 0U))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!write)
    {
        return read_field(date,*field,out);
    }
    bool valid = true;
    for (size_t i = 0; i < count; ++i)
    {
        valid = valid && finite(values[i]);
    }
    double time = valid ? date.resource_result.number : invalid();
    const FVM_Result status = valid ? adjust(time,*field,count,values) : FVM_OK;
    if (status == FVM_OK)
    {
        fvm_value_number(&out,time);
    }
    return status;
}


/* EN/RU: See date_data.hpp / См. date_data.hpp. */
FVM_Result numeric_date_components(const double *values, size_t count, bool utc, double &out)
{
    Fields parts = {0, 0, 1, 0, 0, 0, 0, 0};
    double *const fields[] = {&parts.year, &parts.month, &parts.day, &parts.hour,
        &parts.minute, &parts.second, &parts.ms};
    if (count > FVM_DATE_ARGUMENT_LIMIT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bool valid = true;
    for (size_t i = 0; i < count; ++i)
    {
        valid = valid && finite(values[i]);
        *fields[i] = integer(values[i]);
    }
    if (!valid)
    {
        out = invalid();
        return FVM_OK;
    }
    if (parts.year < FVM_DATE_LEGACY_YEAR_CEILING)
    {
        parts.year += FVM_DATE_LEGACY_YEAR_BASE;
    }
    if (!utc)
    {
        return normalized_utc(parts, out);
    }
    out = clip(make(parts)) + 0.0;
    return FVM_OK;
}


/* [GC:] EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result DateOperation::construct(size_t count, const FVM_Value *args, FVM_Value &out)
{
    double time = 0;
    FVM_Result status = FVM_OK;
    if (!count)
    {
        status = fvm_port_clock_ms(&time) ? FVM_OK : FVM_ERROR;
    }
    else if (count == 1)
    {
        status = args[0].type == FVM_VALUE_STRING ? parse_date(args[0], time) : number(args[0], time);
    }
    else
    {
        status = components(count, args, false, time);
    }
    return status == FVM_OK ? fvm_date_calendar::timestamp(frame_.script_.context, time, out) : status;
}


/* EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result DateOperation::static_method(const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out)
{
    const bool parse = core_name(key, "parse");
    if (!parse && !core_name(key, "UTC"))
    {
        return FVM_NOT_FOUND;
    }
    if (parse ? count != 1 : count < 2)
    {
        return raise_error(frame_.script_.context, NativeArgumentError, "Wrong number of Date arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Result status;
    double time;
    if (parse)
    {
        FVM_Value text = args[0];
        status = frame_.coerce_operand(text, StringType, FVM_AVM2_NO_CLASS, true);
        if (status == FVM_OK)
        {
            status = parse_date(text, time);
        }
    }
    else
    {
        status = components(count, args, true, time);
    }
    if (status == FVM_OK)
    {
        fvm_value_number(&out, time);
    }
    return status;
}


/* [GC:] EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result DateOperation::method(FVM_Object &date, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    bool write;
    const Field *field = find_field(key, false, write);
    if (!field)
    {
        const size_t style = text_style(key);
        const bool value = core_name(key, "valueOf");
        if (!value && style > DateUTC)
        {
            return FVM_NOT_FOUND;
        }
        if (count)
        {
            return raise_error(context, NativeArgumentError, "Wrong number of Date arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        if (value)
        {
            out = date.resource_result;
            return FVM_OK;
        }
        return format_date(context, date.resource_result.number, static_cast<DateText>(style), out);
    }
    if (count > (write ? field->width : 0))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Date arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (!write)
    {
        return read_field(date, *field, out);
    }
    double values[FVM_DATE_ARGUMENT_LIMIT];
    bool valid = true;
    for (size_t i = 0; i < count; ++i)
    {
        const FVM_Result status = number(args[i], values[i]);
        if (status != FVM_OK)
        {
            return status;
        }
        if (values[i] != values[i])
        {
            fvm_value_number(&date.resource_result, invalid());
            out = date.resource_result;
            return FVM_OK;
        }
        valid = valid && finite(values[i]);
    }
    double time = valid ? date.resource_result.number : invalid();
    const FVM_Result status = valid ? adjust(time, *field, count, values) : FVM_OK;
    if (status == FVM_OK)
    {
        fvm_value_number(&date.resource_result, time);
        out = date.resource_result;
    }
    return status;
}


/* EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result DateOperation::write(FVM_Object &date, const FVM_Value &key, const FVM_Value &assigned)
{
    bool unused;
    const Field *field = find_field(key, true, unused);
    if (field && field->set)
    {
        FVM_Value setter, out;
        fvm_value_string(&setter, field->set);
        return method(date, setter, 1, &assigned, out);
    }
    return raise_error(frame_.script_.context, NativeReferenceError, "Cannot assign Date property",
        has_date_member(key) ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
}
}
