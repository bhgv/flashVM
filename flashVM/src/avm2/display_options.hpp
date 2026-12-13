/* Copyright (c) 2026 bhgv
 * EN: Resolve Flash Player 9 display option classes and their immutable constants.
 * RU: Разрешать классы параметров сцены Flash Player 9 и их неизменяемые константы.
 */
#ifndef FVM_AVM2_DISPLAY_OPTIONS_HPP
#define FVM_AVM2_DISPLAY_OPTIONS_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Match an unqualified counted name from flash.display, or return NoNative.
 * RU: Найти класс по короткому имени с длиной из flash.display либо вернуть NoNative. */
GlobalNative display_option_id(const FVM_Value &name);


/* EN: Return the static qualified spelling for id, or null for other classes.
 * RU: Вернуть статическое полное имя id либо null для остальных классов. */
const char *display_option_name(GlobalNative id);


/* EN: Read the constant selected by key on id. Unknown members return NOT_FOUND.
 * RU: Прочитать константу класса id по ключу key. Для неизвестного имени вернуть NOT_FOUND. */
FVM_Result read_display_constant(GlobalNative id, const FVM_Value &key, FVM_Value &out);
}
#endif
