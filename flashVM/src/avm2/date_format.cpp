/* Copyright (c) 2026 bhgv
 * [GC:] EN: Render Date text in the Flash Player 9 layouts.
 * RU: Форматировать текст Date в вариантах Flash Player 9.
 */
#include "date.hpp"
#include "../core/runtime.hpp"
#include "../standard/date_constants.h"
#include "../../ports/clock_port.h"
#include <cmath>
#include <cstdio>

namespace fvm_avm2
{


/* [GC:] EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result format_date(FVM_Context *context, double time, DateText style, FVM_Value &out)
{
    using namespace fvm_date_calendar;
    if (!fvm_date_calendar::finite(time))
    {
        return fvm_value_string(&out, "Invalid Date");
    }
    double east = 0;
    if (style != DateUTC && !fvm_port_calendar_offset(time, &east))
    {
        return FVM_UNSUPPORTED;
    }
    const Fields fields = split(time + east * FVM_DATE_MS_PER_MINUTE);
    const char *weekday = Weekdays[static_cast<unsigned int>(fields.weekday)];
    const char *month = Months[static_cast<unsigned int>(fields.month)];
    const int day = static_cast<int>(fields.day);
    const long year = static_cast<long>(fields.year);
    const int hour = static_cast<int>(fields.hour);
    const int hour12 = hour % 12 ? hour % 12 : 12;
    const char meridiem = hour < 12 ? 'A' : 'P';
    const int minute = static_cast<int>(fields.minute);
    const int second = static_cast<int>(fields.second);
    const int magnitude = static_cast<int>(std::fabs(east));
    char buffer[96];
    int written;
    switch (style)
    {
    case DateLocal:
        written = std::sprintf(buffer, "%s %s %d %02d:%02d:%02d GMT%c%02d%02d %ld",
            weekday, month, day, hour, minute, second, east < 0 ? '-' : '+', magnitude / 60, magnitude % 60, year);
        break;
    case DateOnly:
    case DateLocaleOnly:
        written = std::sprintf(buffer, "%s %s %d %ld", weekday, month, day, year);
        break;
    case DateTimeOnly:
        written = std::sprintf(buffer, "%02d:%02d:%02d GMT%c%02d%02d",
            hour, minute, second, east < 0 ? '-' : '+', magnitude / 60, magnitude % 60);
        break;
    case DateLocale:
        written = std::sprintf(buffer, "%s %s %d %ld %02d:%02d:%02d %cM",
            weekday, month, day, year, hour12, minute, second, meridiem);
        break;
    case DateLocaleTimeOnly:
        written = std::sprintf(buffer, "%02d:%02d:%02d %cM", hour12, minute, second, meridiem);
        break;
    case DateUTC:
        written = std::sprintf(buffer, "%s %s %d %02d:%02d:%02d %ld UTC",
            weekday, month, day, hour, minute, second, year);
        break;
    default:
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result status = fvm_value_string_bytes(&out, buffer, static_cast<size_t>(written));
    return fvm_native_result(context, status, &out);
}


/* [GC:] EN/RU: See date.hpp. / См. date.hpp. */
FVM_Result date_call(FVM_Context *context, FVM_Value &out)
{
    double now = 0;
    return fvm_port_clock_ms(&now) ? format_date(context, now, DateLocal, out) : FVM_ERROR;
}
}
