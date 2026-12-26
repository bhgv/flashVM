/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed SWF 10 text element styles. RU: Управляемые стили текста SWF 10.
 */
#ifndef FVM_AVM2_ELEMENT_FORMAT_HPP
#define FVM_AVM2_ELEMENT_FORMAT_HPP
#include "library_values.hpp"

namespace fvm_avm2
{
/* EN: Identify a fixed public property by its counted name.
 * RU: Определить фиксированное открытое свойство по имени с длиной. */
bool element_format_property(const FVM_Value &name);


/* [GC:] EN: Borrow the stored value from a caller-rooted ElementFormat.
 * RU: Заимствовать сохранённое значение у удерживаемого ElementFormat. */
FVM_Result read_element_format(FVM_Object &record, const FVM_Value &name, FVM_Value &out);


/* [GC:] EN: Validate a replacement before updating the rooted record.
 * RU: Проверить замену до обновления удерживаемой записи. */
FVM_Result write_element_format(FVM_Object &record, const FVM_Value &name, const FVM_Value &value);


/* [GC:] EN: Create an unlocked style with a retained, locked font description.
 * RU: Создать разблокированный стиль с удерживаемым заблокированным описанием шрифта. */
FVM_Result clone_element_format(FVM_Object &record, size_t count, FVM_Value &out);


/* EN: Seal a checked style when a content element adopts it.
 * RU: Заблокировать проверенный стиль при присвоении элементу содержимого. */
void lock_element_format(FVM_Object &record);
}
#endif
