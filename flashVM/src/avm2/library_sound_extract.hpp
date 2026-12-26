/* Copyright (c) 2026 bhgv
 * EN: Shared Sound.extract admission for the native AVM2 dispatch and reflection paths.
 * RU: Общий допуск Sound.extract в нативных вызовах и рефлексии AVM2.
 */
#ifndef FVM_AVM2_LIBRARY_SOUND_EXTRACT_HPP
#define FVM_AVM2_LIBRARY_SOUND_EXTRACT_HPP
#include "flashvm/value.h"

namespace fvm_avm2
{


/* EN: Match the new Sound method by counted AS3 property name.
 * RU: Сопоставить новый метод Sound с именем свойства AS3 известной длины. */
bool sound_extract_member(const FVM_Value &name);


/* EN: Check the executing SWF profile, not the global host or a newer loaded movie.
 * RU: Проверить профиль исполняемого SWF, а не глобального хоста или нового фильма. */
bool sound_extract_supported(FVM_Context *context);
}
#endif
