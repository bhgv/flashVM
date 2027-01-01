/* Copyright (c) 2027 bhgv
 * EN: Native Date arithmetic without an AS3 activation.
 * RU: Нативная арифметика Date без кадра выполнения AS3.
 */
#ifndef FVM_AVM2_DATE_DATA_HPP
#define FVM_AVM2_DATE_DATA_HPP
#include "../standard/date_calendar.hpp"

namespace fvm_avm2
{


/* EN: Normalize count numeric components of values to milliseconds in out.
 * UTC selects calendar basis. Caller provides two to seven values.
 * RU: Нормировать count числовых полей values в миллисекунды out.
 * utc задаёт основу календаря. Вызывающий передаёт от двух до семи полей. */
FVM_Result numeric_date_components(const double *values, size_t count, bool utc, double &out);


/* EN: Evaluate a known numeric member on borrowed native date without mutation.
 * For a property, zero arguments read and one writes. On success out holds
 * the number to publish, and write tells the caller to update the timestamp.
 * RU: Вычислить числовой метод нативной date без записи в объект. Для свойства
 * ноль аргументов означает чтение, один — запись. При успехе out содержит
 * результат, write указывает на необходимость обновить метку времени. */
FVM_Result numeric_date_member(const FVM_Object &date, const FVM_Value &key, bool property,
    size_t count, const double *values, FVM_Value &out, bool &write);
}
#endif
