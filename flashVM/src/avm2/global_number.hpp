/* Copyright (c) 2026 bhgv
 * EN: Resolve the AS3 global numeric parsers and predicates.
 * RU: Разрешать глобальные функции разбора и проверки чисел AS3.
 */
#ifndef FVM_AVM2_GLOBAL_NUMBER_HPP
#define FVM_AVM2_GLOBAL_NUMBER_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Match a counted public numeric function name. Return NoNative if absent.
 * RU: Найти публичную числовую функцию по имени с длиной либо вернуть NoNative. */
GlobalNative number_utility(const FVM_Value &name);


/* EN: Check whether id selects a numeric utility.
 * RU: Проверить, обозначает ли id числовую функцию. */
bool is_number_utility(GlobalNative id);


/* [GC:] EN: Bind the function to the current script for use as a value.
 * RU: Связать функцию с текущим скриптом для использования как значения. */
FVM_Result bind_number_utility(class Script &script, GlobalNative id, FVM_Value &out);
}
#endif
