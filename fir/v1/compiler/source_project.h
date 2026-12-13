/* Copyright (c) 2026 bhgv
 * EN: Collect package names and adapt scalar parsing to project FIR.
 * RU: Собирать имена пакетов и адаптировать скалярный разбор к FIR проекта.
 */
#ifndef FIR_SOURCE_PROJECT_H
#define FIR_SOURCE_PROJECT_H
#include "fir_abc_project.h"
#include "lower.h"


/* EN: Select caller-owned staging metadata for the serial parser, or clear it.
 * RU: Выбрать временные метаданные владельца для последовательного парсера либо сбросить их. */
void source_project_use(FirAbcSourceUnit *unit);


/* EN: Tell the grammar whether this source is a linked AS3 unit.
 * RU: Сообщить грамматике, относится ли файл к проектной сборке AS3. */
int source_project_active(void);


/* EN: Tell the scalar return emitter whether it is compiling a package function.
 * RU: Сообщить транслятору return, что компилируется функция пакета. */
int source_project_function(void);


/* EN: Append a counted scanner token to a checked dotted name with optional separator.
 * RU: Добавить токен сканера к проверяемому имени с возможной точкой. */
void source_project_part(char *name, const char *part, size_t size, SourceMark at);


/* EN: Record a borrowed explicit import at its authored position.
 * RU: Записать заимствованное имя импорта и его координаты. */
void source_project_import(const char *name, SourceMark at);


/* EN: Record one function name after the parsed package prefix, without borrowing it.
 * RU: Записать имя функции после разобранного имени пакета без заимствования. */
void source_project_export(char *name, const char *function, size_t size, SourceMark at);


/* EN: Admit one Number formal and return its one-based incoming register.
 * Return zero with a diagnostic when arity or annotation is invalid.
 * RU: Принять Number и вернуть его входной регистр от единицы.
 * При неверном числе или типе вернуть ноль с диагностикой. */
unsigned source_project_parameter(FirType type, SourceMark at);


/* EN: Check a parsed annotation against the implemented Number method signature.
 * RU: Проверить разобранный тип по поддерживаемой сигнатуре метода Number. */
void source_project_number(FirType type, SourceMark at);


/* EN: Match a borrowed unqualified name to its explicit import or the current
 * package function. Return parser-owned spelling, or NULL with a diagnostic.
 * RU: Сопоставить короткое имя с явным импортом или текущей функцией пакета.
 * Вернуть принадлежащее парсеру имя либо NULL с диагностикой. */
const char *source_project_target(const char *name, SourceMark at);


/* EN: Bind the next formal to the current AS3 frame and its ordinary local cell.
 * RU: Связать очередной параметр с кадром AS3 и обычной локальной ячейкой. */
void source_abc_parameter(int name, FirType type);


/* EN: Append one evaluated SSA argument to the fixed parser vector.
 * RU: Добавить вычисленный SSA-аргумент в ограниченный вектор парсера. */
void source_abc_argument(int *values, unsigned *count, int value, SourceMark at);


/* EN: Emit a typed direct call after arguments have evaluated from left to right.
 * RU: Выпустить типизированный прямой вызов после вычисления аргументов слева направо. */
int source_abc_call(int name, const int *arguments, unsigned count);


#endif
