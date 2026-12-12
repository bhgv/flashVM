/* Copyright (c) 2026 bhgv
 * EN: Connect AS3 tab properties to the shared native focus order.
 * RU: Связать свойства Tab AS3 с общим нативным порядком фокуса.
 */
#ifndef FVM_AVM2_TAB_NAVIGATION_HPP
#define FVM_AVM2_TAB_NAVIGATION_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{


/* EN: Match an AS3 tab property and return the shared storage name.
 * RU: Распознать свойство Tab AS3 и вернуть общее имя хранения. */
const char *tab_property(const FVM_Value &name);


/* EN: Read or write a supported tab property on the interactive clip.
 * RU: Прочитать либо записать свойство Tab интерактивного клипа. */
FVM_Result read_tab_property(FVM_Object &clip, const char *name, FVM_Value &out);
FVM_Result write_tab_property(FVM_Object &clip, const char *name, const FVM_Value &value);
}
#endif
