/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed FontMetrics snapshot properties retained by native AS3.
 * RU: Управляемые поля снимка FontMetrics, удерживаемые нативным AS3.
 */
#ifndef FVM_AVM2_FONT_METRICS_VALUE_HPP
#define FVM_AVM2_FONT_METRICS_VALUE_HPP
#include "library_values.hpp"

namespace fvm_avm2
{


/* EN: Recognize one of the nine original public fields by counted name.
 * RU: Распознать одно из девяти исходных открытых полей по имени с длиной. */
bool font_metrics_property(const FVM_Value &name);


/* [GC:] EN: Read a field from rooted record; borrow the rectangle/class reference.
 * RU: Прочитать поле удерживаемой записи; заимствовать прямоугольник/класс. */
FVM_Result read_font_metrics(FVM_Object &record, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Coerce and retain a field; failed coercion preserves previous value.
 * RU: Привести и удержать поле; при неудаче сохранить прежнее значение. */
FVM_Result write_font_metrics(FVM_Object &record, const FVM_Value &name, const FVM_Value &value);
}
#endif
