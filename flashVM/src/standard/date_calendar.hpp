/* Copyright (c) 2026 bhgv
 * EN: Share native calendar arithmetic and timestamps between AVM1 and AVM2.
 * RU: Переиспользовать нативную арифметику календаря и время в AVM1 и AVM2.
 */
#ifndef FVM_STANDARD_DATE_CALENDAR_HPP
#define FVM_STANDARD_DATE_CALENDAR_HPP
#include "flashvm/value.h"

namespace fvm_date_calendar
{


struct Fields
{
    double year;        /* Gregorian year. */
    double month;       /* Zero-based month. */
    double day;         /* One-based day of month. */
    double hour;        /* Hour. */
    double minute;      /* Minute. */
    double second;      /* Second. */
    double ms;          /* Millisecond. */
    double weekday;     /* Zero-based day of week, Sunday first. */
};

extern const char *const Months[12];   /* Flash month abbreviations. */
extern const char *const Weekdays[7];  /* Flash weekday abbreviations. */


/* EN: Return the invalid timestamp value.
 * RU: Вернуть недопустимое значение времени. */
double invalid();


/* EN: Test whether v is a finite calendar number.
 * RU: Проверить, является ли v конечным числом. */
bool finite(double v);


/* EN: Truncate the finite value v toward zero.
 * RU: Усечь конечное значение v к нулю. */
double integer(double v);


/* EN: Convert milliseconds v to the supported integer timestamp range.
 * RU: Привести миллисекунды v к допустимому диапазону целого времени. */
double clip(double v);


/* EN: Normalize zero-based month and return days from the UTC epoch.
 * RU: Нормализовать месяц от нуля и вернуть дни от эпохи UTC. */
double days(double year, double month, double day);


/* EN: Combine local or UTC calendar fields into linear milliseconds.
 * RU: Собрать поля местного времени или UTC в линейные миллисекунды. */
double make(const Fields &f);


/* EN: Decompose finite milliseconds time as a linear calendar.
 * RU: Разложить конечное число миллисекунд time по полям календаря. */
Fields split(double time);


/* EN: Normalize input and use the host calendar to convert local time to UTC.
 * RU: Нормализовать input и перевести местное время в UTC через календарь системы. */
FVM_Result normalized_utc(const Fields &input, double &out);


/* [GC:] EN: Allocate a Date with an owned, clipped timestamp and the native data prototype.
 * RU: Выделить Date с приведённым временем и нативным прототипом данных. */
FVM_Result timestamp(FVM_Context *context, double time, FVM_Value &out);


/* EN: Borrow the same-context native Date identified by value.
 * RU: Заимствовать нативный Date того же контекста из value. */
FVM_Object *native(FVM_Context *context, const FVM_Value &value);
}
#endif
