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


/* EN: Report the current document's native base, or no base for a script or function.
 * RU: Вернуть нативную базу документа либо отсутствие базы для скрипта и функции. */
FirAbcDisplayBase source_project_document(void);


/* EN: Append a counted scanner token to a checked dotted name with optional separator.
 * RU: Добавить токен сканера к проверяемому имени с возможной точкой. */
void source_project_part(char *name, const char *part, size_t size, SourceMark at);


/* EN: Record a borrowed explicit import at its authored position.
 * RU: Записать заимствованное имя импорта и его координаты. */
void source_project_import(const char *name, SourceMark at);


/* EN: Record one function name after the parsed package prefix, without borrowing it.
 * RU: Записать имя функции после разобранного имени пакета без заимствования. */
void source_project_export(char *name, const char *function, size_t size, SourceMark at);


/* EN: Resolve the declared native base through the authored imports, borrowing name.
 * RU: Разрешить объявленную нативную базу через импорты, заимствуя name. */
void source_project_base(const char *name, int final_class, SourceMark at);


/* EN: Require a borrowed constructor spelling identical to the class name.
 * RU: Проверить, что заимствованное имя конструктора совпадает с именем класса. */
void source_project_constructor(const char *name, SourceMark at);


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


/* EN: Report whether the borrowed method path takes frame/function pairs.
 * RU: Определить, принимает ли метод по заимствованному пути пары кадр/функция. */
int source_abc_frame_scripts(const char *path);


/* EN: Read an unshadowed imported package function from its parser name index.
 * RU: Прочитать незатенённую импортированную функцию по индексу имени парсера. */
int source_abc_function(int name);


/* EN: Emit a scalar read from a borrowed path relative to the document receiver.
 * RU: Выпустить чтение скаляра по заимствованному пути от объекта документа. */
int source_abc_read(const char *path);


/* EN: Write the evaluated scalar to a borrowed display property path.
 * RU: Записать вычисленный скаляр в свойство по заимствованному пути. */
void source_abc_write(const char *path, int value);


/* EN: Evaluate a method receiver before its operands. Return a Graphics SSA
 * index or -1 for the document receiver. Invalid paths diagnose at the call site.
 * RU: Вычислить получателя до аргументов. Вернуть индекс Graphics либо -1
 * для объекта документа. Неверный путь даёт ошибку на месте вызова. */
int source_abc_receiver(const char *path);


/* EN: Invoke a display method with borrowed, already evaluated arguments.
 * RU: Вызвать метод сцены с заимствованными вычисленными аргументами. */
void source_abc_invoke(const char *path, int receiver, const int *arguments, unsigned count);


#endif
