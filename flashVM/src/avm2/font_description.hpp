/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed SWF 10 font requests. RU: Управляемые запросы шрифта SWF 10.
 */
#ifndef FVM_AVM2_FONT_DESCRIPTION_HPP
#define FVM_AVM2_FONT_DESCRIPTION_HPP
#include "library_values.hpp"

namespace fvm_avm2
{
/* EN: Family, weight and posture identify one face.
 * RU: Семейство, жирность и наклон определяют одно начертание. */
const size_t DescriptionStyleCount = 3;

bool description_property(const FVM_Value &name);
FVM_Result read_description(FVM_Object &record, const FVM_Value &name, FVM_Value &out);
FVM_Result write_description(FVM_Object &record, const FVM_Value &name, const FVM_Value &value);
FVM_Result clone_description(FVM_Object &record, size_t count, FVM_Value &out);


/* EN: Irreversibly lock a checked FontDescription when it becomes part of a style.
 * RU: Необратимо заблокировать проверенное описание при включении его в стиль. */
void lock_description(FVM_Object &record);
}
#endif
