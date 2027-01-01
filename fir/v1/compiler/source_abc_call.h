/* Copyright (c) 2026 bhgv
 * EN: Lower native AS3 calls on resolved package functions and evaluated callables.
 * RU: Понижать вызовы AS3 к функциям пакета и вычисленным вызываемым значениям.
 */
#ifndef FIR_SOURCE_ABC_CALL_H
#define FIR_SOURCE_ABC_CALL_H
#include "lower.h"


/* EN: Return callback flags for a bare, unshadowed display method.
 * RU: Получить признаки обработчика для незатенённого метода сцены. */
unsigned source_abc_bare_flags(int name);


/* EN: Emit a typed direct call after arguments have evaluated from left to right.
 * RU: Выпустить типизированный прямой вызов после вычисления аргументов слева направо. */
int source_abc_call(int name, const int *arguments, unsigned count, int discard);

/* EN: Lower one explicit int or uint conversion of the evaluated arguments.
 * RU: Понизить явное приведение int или uint вычисленных аргументов. */
int source_abc_integer_conversion(const int *arguments, unsigned count, FirType kind);

/* EN: Evaluate a local call target before its arguments, or return -1 for a package call.
 * RU: Вычислить локальную цель до её аргументов либо вернуть -1 для функции пакета. */
int source_abc_call_receiver(int name);

/* EN: Invoke a previously evaluated local callable, transferring its result into SSA.
 * RU: Вызвать вычисленное локальное значение, сохранив результат в SSA. */
int source_abc_apply(int receiver, const int *arguments, unsigned count);


/* EN: Return the argument flags of a borrowed native method path, or zero.
 * RU: Вернуть флаги аргументов нативного метода по path либо ноль. */
unsigned source_abc_argument_flags(const char *path);


/* EN: Read an unshadowed imported package function from its parser name index.
 * RU: Прочитать незатенённую импортированную функцию по индексу имени парсера. */
int source_abc_function(int name);


/* EN: Bind the local callable or package function named by the launch prefix.
 * RU: Связать локальное вызываемое значение или функцию пакета по имени запуска. */
int source_abc_launch_entry(int name);


/* EN: Launch the resolved entry with evaluated arguments. A statement discards
 * the result and keeps the task alive through completion. Return the Task SSA.
 * RU: Запустить найденную функцию с вычисленными аргументами. Оператор
 * отбрасывает результат и удерживает задачу до завершения. Вернуть SSA Task. */
int source_abc_launch(int entry, const int *arguments, unsigned count, int statement, SourceMark at);


#endif
