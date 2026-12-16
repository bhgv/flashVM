/* Copyright (c) 2026 bhgv
 * EN: Stage detached static methods during native AS3 source translation.
 * RU: Подготовить отделённые статические методы при трансляции AS3.
 */
#ifndef FIR_SOURCE_ASINC_H
#define FIR_SOURCE_ASINC_H
#include "lower.h"


/* EN: Validate and mark the active static method at the copied source prefix at.
 * RU: Проверить и отметить текущий статический метод по позиции префикса at. */
void source_class_asinc(SourceMark at);


/* EN: Split marked bodies in the completed class with borrowed qualified name owner.
 * RU: Отделить отмеченные тела завершённого класса с заимствованным полным именем owner. */
void source_class_asinc_finalize(const char *owner);


#endif
