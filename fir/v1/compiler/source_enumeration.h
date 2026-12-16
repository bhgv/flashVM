/* Copyright (c) 2026 bhgv
 * EN: Lower native AS3 for-in and for-each-in headers.
 * RU: Понижать заголовки циклов for-in и for-each-in нативного AS3.
 */
#ifndef FIR_SOURCE_ENUMERATION_H
#define FIR_SOURCE_ENUMERATION_H
#include "fir_abc_project.h"


/* EN: Initialize the declared local before the receiver expression is evaluated.
 * RU: Инициализировать объявленную локальную переменную до вычисления получателя. */
void source_abc_enum_declare(int name, const FirAbcType *type);


/* EN: Save receiver, open its loop and assign name on each advance. each selects values.
 * RU: Сохранить получателя, открыть цикл и присваивать name после каждого шага. each выбирает значения. */
int source_abc_enum_begin(int receiver, int name, int each);
#endif
