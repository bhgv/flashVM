/* Copyright (c) 2026 bhgv
 * EN: Resolve Flash Player 9 option classes and their immutable constants.
 * RU: Разрешать классы параметров Flash Player 9 и их неизменяемые константы.
 */
#ifndef FVM_AVM2_DISPLAY_OPTIONS_HPP
#define FVM_AVM2_DISPLAY_OPTIONS_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Match a counted local name in the approved package set.
 * RU: Найти короткое имя с длиной в разрешённом наборе пакетов. */
GlobalNative option_class_id(const FVM_Value &name, unsigned int packages);


/* EN: Return the static qualified spelling for id, or null for other classes.
 * RU: Вернуть статическое полное имя id либо null для остальных классов. */
const char *option_class_name(GlobalNative id);


/* EN: Read the constant selected by key on id. Unknown members return NOT_FOUND.
 * RU: Прочитать константу класса id по ключу key. Для неизвестного имени вернуть NOT_FOUND. */
FVM_Result read_option_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out);
}
#endif
