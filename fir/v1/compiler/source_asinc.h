/* Copyright (c) 2026 bhgv
 * EN: Stage detached static methods during native AS3 source translation.
 * RU: Подготовить отделённые статические методы при трансляции AS3.
 */
#ifndef FIR_SOURCE_ASINC_H
#define FIR_SOURCE_ASINC_H
#include "lower.h"


/* EN: Check and mark a completed package function at the source prefix at.
 * RU: Проверить и отметить завершённую функцию пакета по позиции префикса at. */
void source_package_asinc(SourceMark at);


/* EN: Validate and mark the active method at the copied source prefix at.
 * RU: Проверить и отметить текущий метод по позиции префикса at. */
void source_class_asinc(SourceMark at);


/* EN: Split marked bodies in the completed class with borrowed qualified name owner.
 * RU: Отделить отмеченные тела завершённого класса с заимствованным полным именем owner. */
void source_class_asinc_finalize(const char *owner);


#endif
