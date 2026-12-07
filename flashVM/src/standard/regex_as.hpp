/* Copyright (c) 2026 bhgv
 * EN: Expose the portable regex engine as the FlashVM Re class.
 * RU: Предоставить переносимый движок регулярных выражений через класс Re.
 */
#ifndef FVM_STANDARD_REGEX_AS_HPP
#define FVM_STANDARD_REGEX_AS_HPP /* Header guard / Защита заголовка. */
#include "flashvm/value.h"


/* [GC:] EN: Stage the Re class and its context-local prototype.
 * RU: Подготовить класс Re и прототип в контексте установки. */
FVM_Result fvm_re_class(FVM_Context *, FVM_Object *function_prototype, FVM_Value *);
#endif
