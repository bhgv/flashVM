/* Copyright (c) 2027 bhgv
 * EN: Numeric Date access for the callback-local FRE adapter.
 * RU: Числовые операции Date внутри обработчика FRE.
 */
#ifndef FVM_FRE_DATE_HPP
#define FVM_FRE_DATE_HPP
#include "fre_frame.hpp"

namespace fvm_fre
{


/* [GC:] EN: Build a date from argc numeric tokens or the platform clock.
 * Root the result in frame before publishing out. No script invocation.
 * RU: Создать дату из argc числовых токенов либо времени платформы.
 * Удержать результат в frame до публикации out. Без исполнения скрипта. */
FREResult construct_date(Frame &frame, FVM_ExecutionWorkScope &work, uint32_t argc,
    FREObject *argv, FREObject *out);


/* [GC:] EN: Apply a property or method by verified UTF-8 name on borrowed date.
 * Resolve argc callback tokens, publish the optional out before committing a
 * setter and leave both untouched on failure. Only the live owner may call.
 * RU: Применить свойство или метод date с проверенным именем UTF-8. Разрешить
 * argc токенов, выдать необязательный out до фиксации записи и не менять
 * оба при ошибке. Только для действующего владельца. */
FREResult date_member(Frame &frame, FVM_Object &date, const char *name, bool property,
    uint32_t argc, FREObject *argv, FREObject *out);
}
#endif
