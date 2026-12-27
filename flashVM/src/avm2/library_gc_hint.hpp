/* Copyright (c) 2026 bhgv
 * EN: One historical admission rule for the FP11.0 GC scheduling hint.
 * RU: Единый исторический допуск подсказки сборщику FP11.0.
 */
#ifndef FVM_AVM2_LIBRARY_GC_HINT_HPP
#define FVM_AVM2_LIBRARY_GC_HINT_HPP /* Private AS3 contract / Закрытый контракт AS3. */
#include "names.hpp"

namespace fvm_avm2
{


/* EN: Identify the dedicated static System key without invoking guest code.
 * RU: Распознать статическое имя System без исполнения гостевого кода. */
bool system_gc_hint_trait(GlobalNative id, const FVM_Value &name);


/* EN: Check the active calling movie's historical profile on context.
 * RU: Проверить исторический профиль вызывающего фильма в context. */
bool system_gc_hint_admitted(FVM_Context *context);
}
#endif
