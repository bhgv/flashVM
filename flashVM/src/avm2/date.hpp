/* Copyright (c) 2026 bhgv
 * EN: Bind the AS3 Date class to native calendar operations.
 * RU: Связать класс Date из AS3 с нативными операциями календаря.
 */
#ifndef FVM_AVM2_DATE_HPP
#define FVM_AVM2_DATE_HPP
#include "../standard/date_calendar.hpp"

namespace fvm_avm2
{
class Activation; /* Owner of the current AS3 conversion operations. */


/* EN: Identify the seven Flash date and time formats.
 * RU: Обозначить семь форматов даты и времени Flash. */
enum DateText
{
    DateLocal,          /* Local date, time and GMT offset. */
    DateOnly,           /* Local abbreviated weekday, month, day and year. */
    DateTimeOnly,       /* Local time and GMT offset. */
    DateLocale,         /* Local date and 12-hour time. */
    DateLocaleOnly,     /* Date locale variant. */
    DateLocaleTimeOnly, /* Time locale variant. */
    DateUTC             /* Date and time in UTC. */
};


/* EN: Find a Date method's arity, choosing the class or instance namespace.
 * RU: Найти число параметров метода Date в пространстве класса или экземпляра. */
size_t date_arity(const FVM_Value &key, bool klass);


/* EN: Check a named Date property or method without reading the calendar.
 * RU: Проверить наличие свойства или метода Date без обращения к календарю. */
bool has_date_member(const FVM_Value &key);


/* EN: Read a public Date property from the native timestamp.
 * RU: Прочитать открытое свойство Date из нативного времени. */
FVM_Result read_date_property(const FVM_Object &date, const FVM_Value &key, FVM_Value &out);


/* [GC:] EN: Render an AS3 date format in the owner's string storage.
 * RU: Выдать текст Date в формате AS3 в хранилище строк владельца. */
FVM_Result format_date(FVM_Context *context, double time, DateText style, FVM_Value &out);


/* EN: Parse a counted Flash date string into UTC milliseconds or NaN.
 * RU: Преобразовать строку даты Flash с известной длиной в миллисекунды UTC или NaN. */
FVM_Result parse_date(const FVM_Value &text, double &out);


/* [GC:] EN: Return current local time text for Date used as a function.
 * RU: Вернуть строку текущего местного времени при вызове Date как функции. */
FVM_Result date_call(FVM_Context *context, FVM_Value &out);


/* EN: Project Date arguments through AVM2 coercion on the calling frame.
 * RU: Преобразовать аргументы Date по правилам AVM2 в вызывающем кадре. */
class DateOperation
{
    Activation &frame_; /* Active frame that roots operands across conversions. */

    /* EN: Convert a numeric argument without changing the receiver.
     * RU: Преобразовать числовой аргумент без изменения получателя. */
    FVM_Result number(const FVM_Value &input, double &out);

    /* EN: Assemble and normalize date components in operand order.
     * RU: Собрать и нормализовать компоненты даты в порядке аргументов. */
    FVM_Result components(size_t count, const FVM_Value *args, bool utc, double &out);

  public:

    /* EN: Borrow frame for one native Date operation.
     * RU: Заимствовать кадр для одной нативной операции Date. */
    explicit DateOperation(Activation &frame) : frame_(frame)
    {
    }

    /* [GC:] EN: Allocate one Date from the clock, a timestamp, text or components.
     * RU: Создать Date из системных часов, времени, текста или компонентов. */
    FVM_Result construct(size_t count, const FVM_Value *args, FVM_Value &out);

    /* EN: Dispatch a public static Date method with AS3 coercion.
     * RU: Выполнить открытый статический метод Date с преобразованием AS3. */
    FVM_Result static_method(const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);

    /* [GC:] EN: Execute a Date method on an existing native instance.
     * RU: Выполнить метод Date на существующем нативном экземпляре. */
    FVM_Result method(FVM_Object &date, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out);

    /* EN: Write a Date property using the same operation as its setter method.
     * RU: Записать свойство Date той же операцией, что и в методе записи. */
    FVM_Result write(FVM_Object &date, const FVM_Value &key, const FVM_Value &assigned);
};
}
#endif
