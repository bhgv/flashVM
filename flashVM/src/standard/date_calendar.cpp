/* Copyright (c) 2026 bhgv
 * EN: Normalize dates and share the host calendar with native timestamp objects.
 * RU: Нормализовать даты и переиспользовать системный календарь для нативных объектов Date.
 */
#include "date_calendar.hpp"
#include "date_constants.h"
#include "../core/runtime.hpp"
#include "../../ports/clock_port.h"
#include <cmath>
#include <limits>

namespace fvm_date_calendar
{
const char *const Months[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
const char *const Weekdays[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};


/* EN: Return the invalid timestamp value.
 * RU: Вернуть недопустимое значение времени. */
double invalid()
{
    return std::numeric_limits<double>::quiet_NaN();
}


/* EN: Test whether v is a finite calendar number.
 * RU: Проверить, является ли v конечным числом. */
bool finite(double v)
{
    return v == v && std::fabs(v) != std::numeric_limits<double>::infinity();
}


/* EN: Truncate the finite value v toward zero.
 * RU: Усечь конечное значение v к нулю. */
double integer(double v)
{
    return v < 0 ? -std::floor(-v) : std::floor(v);
}


/* EN: Convert milliseconds v to the supported integer timestamp range.
 * RU: Привести миллисекунды v к допустимому диапазону целого времени. */
double clip(double v)
{
    return !finite(v) || std::fabs(v) > FVM_DATE_TIME_CLIP_LIMIT ? invalid() : integer(v);
}


/* EN: Normalize zero-based month and return days from the UTC epoch.
 * RU: Нормализовать месяц от нуля и вернуть дни от эпохи UTC. */
double days(double year, double month, double day)
{
    const double normalized = year + std::floor(month / 12);
    month = std::fmod(month, 12);
    if (month < 0)
    {
        month += 12;
    }
    if (!finite(normalized) || std::fabs(normalized) > FVM_DATE_WORKING_YEAR_LIMIT)
    {
        return invalid();
    }
    long y = (long)normalized;
    y -= month <= 1;

    /* Initialization / Инициализация локального состояния. */
    double era = std::floor((double)y / 400);
    long yoe = y - (long)(era * 400);
    long mp = (long)month + (month > 1 ? -2 : 10);
    double doy = (153 * mp + 2) / 5 + day - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}


/* EN: Combine local or UTC calendar fields into linear milliseconds.
 * RU: Собрать поля местного времени или UTC в линейные миллисекунды. */
double make(const Fields &f)
{
    return days(f.year, f.month, f.day) * FVM_DATE_MS_PER_DAY + f.hour * FVM_DATE_MS_PER_HOUR +
        f.minute * FVM_DATE_MS_PER_MINUTE + f.second * FVM_DATE_MS_PER_SECOND + f.ms;
}


/* EN: Decompose finite milliseconds time as a linear calendar.
 * RU: Разложить конечное число миллисекунд time по полям календаря. */
Fields split(double time)
{

    /* Initialization / Инициализация локального состояния. */
    Fields f;
    double day = std::floor(time / FVM_DATE_MS_PER_DAY);
    long z = (long)day + 719468;
    long era = (long)std::floor((double)z / 146097);
    long doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long y = yoe + era * 400, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;

    /* Computation / Вычисление и обновление состояния. */
    f.day = doy - (153 * mp + 2) / 5 + 1;
    f.month = mp + (mp < 10 ? 2 : -10);
    f.year = y + (f.month <= 1);
    double rest = time - day * FVM_DATE_MS_PER_DAY;

    /* Computation / Вычисление и обновление состояния. */
    f.hour = std::floor(rest / FVM_DATE_MS_PER_HOUR);
    rest -= f.hour * FVM_DATE_MS_PER_HOUR;
    f.minute = std::floor(rest / FVM_DATE_MS_PER_MINUTE);
    rest -= f.minute * FVM_DATE_MS_PER_MINUTE;
    f.second = std::floor(rest / FVM_DATE_MS_PER_SECOND);
    f.ms = rest - f.second * FVM_DATE_MS_PER_SECOND;
    f.weekday = std::fmod(day + 4, 7);
    if (f.weekday < 0)
    {
        f.weekday += 7;
    }
    return f;
}


/* EN: Normalize input and use the host calendar to convert local time to UTC.
 * RU: Нормализовать input и перевести местное время в UTC через календарь системы. */
FVM_Result normalized_utc(const Fields &input, double &out)
{
    double local = make(input);
    if (!finite(local) || std::fabs(local) > FVM_DATE_TIME_CLIP_LIMIT)
    {
        out = invalid();
        return FVM_OK;
    }
    Fields f = split(local);
    if (!fvm_port_calendar_utc(f.year, f.month, f.day, f.hour, f.minute, f.second, f.ms, &out))
    {
        return FVM_UNSUPPORTED;
    }
    out = clip(out);
    return FVM_OK;
}


/* [GC:] EN/RU: See date_calendar.hpp. / См. date_calendar.hpp. */
FVM_Result timestamp(FVM_Context *context, double time, FVM_Value &out)
{
    FVM_Object *object = 0;
    const FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_DATE;
        object->prototype = context->object_builtin_prototype;
        object->resource_result_valid = true;
        fvm_value_number(&object->resource_result, clip(time) + 0.0);
        fvm_value_undefined(&out);
        out.type = FVM_VALUE_OBJECT;
        out.object = object;
    }
    return status;
}


/* EN/RU: See date_calendar.hpp. / См. date_calendar.hpp. */
FVM_Object *native(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *object = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    return object && object->owner == context && object->resource_kind == FVM_RESOURCE_DATE &&
        object->resource_result_valid && object->resource_result.type == FVM_VALUE_NUMBER ? object : 0;
}
}
