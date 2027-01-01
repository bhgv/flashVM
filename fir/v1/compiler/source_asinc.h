/* Copyright (c) 2026 bhgv
 * EN: Stage detached static methods during native AS3 source translation.
 * RU: Подготовить отделённые статические методы при трансляции AS3.
 */
#ifndef FIR_SOURCE_ASINC_H
#define FIR_SOURCE_ASINC_H
#include "lower.h"

#define FIR_TASK_CAPTURE_LIMIT 256U /* Maximum names in one source method. / Лимит имён в методе. */
#define FIR_TASK_DEPTH_LIMIT 64U /* Source grammar nesting budget. / Глубина вложенности в грамматике. */


/* EN: Describe ordered slots retained by an anonymous launcher.
 * RU: Описать упорядоченные слоты, удерживаемые анонимным запуском. */
typedef enum
{
    FIR_TASK_CAPTURE_UNUSED, /* Omit the owner's value. / Пропустить значение владельца. */
    FIR_TASK_CAPTURE_VALUE,  /* Retain an immutable binding's value. / Хранить неизменяемое значение. */
    FIR_TASK_CAPTURE_REF     /* Read the mutable binding at invocation. / Прочитать изменяемую привязку при вызове. */
} FirTaskCapture;


/* EN: Map an anonymous launcher's retained array to the worker snapshot.
 * RU: Сопоставить удерживаемый массив анонимного запуска со снимком рабочего потока. */
typedef struct FirTaskCaptures
{
    unsigned count;                           /* Initialized prefix. / Инициализированный префикс. */
    int bound;                                /* Outer environment retains a bound worker. / Среда хранит связанный метод. */
    FirTaskCapture slots[FIR_TASK_CAPTURE_LIMIT]; /* Capture policy per entry. / Политика по элементу. */
} FirTaskCaptures;


/* EN: Check and mark a completed package function at the source prefix at.
 * RU: Проверить и отметить завершённую функцию пакета по позиции префикса at. */
void source_package_asinc(SourceMark at);


/* EN: Validate and mark the active method at the copied source prefix at.
 * RU: Проверить и отметить текущий метод по позиции префикса at. */
void source_class_asinc(SourceMark at);


/* EN: Split marked bodies in the completed class with borrowed qualified name owner.
 * RU: Отделить отмеченные тела завершённого класса с заимствованным полным именем owner. */
void source_class_asinc_finalize(const char *owner);


/* EN: Distinguish async blocks, async launchers and synchronous closure bodies.
 * RU: Различать блоки задач, вызываемые запуски задач и тела синхронных замыканий. */
typedef enum
{
    FIR_AS3_TASK_BLOCK,     /* Immediately scheduled task with an inferred signature. */
    FIR_AS3_TASK_FUNCTION,  /* Callable launcher with authored formals. */
    FIR_AS3_CLOSURE         /* Callable body with live lexical cells. */
} FirAs3NestedKind;


/* EN: Stage kind in the active class at at, using self for a named closure or -1.
 * RU: Подготовить тело kind в текущем классе по позиции at. self задаёт имя замыкания или -1. */
int source_class_nested_begin(FirAs3NestedKind kind, int self, SourceMark at);


/* EN: Finish the body at at and produce the closure or launch a task when requested.
 * RU: Завершить тело по позиции at и создать замыкание либо запустить задачу. */
int source_class_nested_end(int statement, SourceMark at);


/* EN: Admit the implicit instance receiver and remember if the active task needs it.
 * RU: Разрешить неявного получателя и запомнить, нужен ли он активной задаче. */
int source_class_use_receiver(void);


/* EN: Check a display property or previously declared slot in this method or constructor
 * without capturing this or resolving an unrelated local or class name.
 * RU: Найти свойство сцены или ранее объявленное поле экземпляра в текущем методе или конструкторе.
 * Не захватывать this и не разрешать имена других локальных переменных и классов. */
int source_class_instance_slot(const char *name);


/* EN: Park the owner and start body. live_cells imports references and self
 * identifies the temporary cell for the closure's own name or -1.
 * RU: Сохранить владельца и начать body. live_cells импортирует ссылки, а self
 * задаёт временную ячейку имени самого замыкания или -1. */
int source_task_body_begin(FILE *body, SourceMark at, int live_cells, int self);


/* EN: Make a private cell for a named closure, returning its temporary binding or -1 on failure.
 * RU: Создать закрытую ячейку имени замыкания и вернуть временную привязку либо -1 при ошибке. */
int source_closure_self(int name);


/* EN: Store value in the private self binding and retire the spelling in the enclosing scope.
 * RU: Записать value в закрытую привязку self и убрать имя из окружающей области. */
void source_closure_publish(int self, int value);


/* EN: Restore the owner after finishing the child. Capture arrives in param.
 * When captures is supplied, retain cells for a callable instead of taking their values.
 * Return the owner tuple's SSA, or -1 on failure.
 * RU: Восстановить владельца после дочернего тела. Захват приходит в param.
 * При captures сохранить ячейки вызываемой функции вместо чтения их значений.
 * Вернуть SSA массива владельца или -1 при ошибке. */
int source_task_body_end(FirType result, unsigned param, FirTaskCaptures *captures, SourceMark at);


#endif
