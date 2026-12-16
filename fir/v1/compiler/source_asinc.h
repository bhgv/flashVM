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


/* EN: Stage a nested task in the active class. Anonymous takes an authored signature.
 * RU: Подготовить вложенную задачу текущего класса. Anonymous означает исходную сигнатуру. */
int source_class_task_begin(int anonymous, SourceMark at);


/* EN: Finish the nested body at at. Emit the launcher, keeping a statement alive until it completes.
 * RU: Завершить вложенное тело в at. Выпустить запуск с удержанием оператора до завершения. */
int source_class_task_end(int statement, SourceMark at);


/* EN: Admit the implicit instance receiver and remember if the active task needs it.
 * RU: Разрешить неявного получателя и запомнить, нужен ли он активной задаче. */
int source_class_use_receiver(void);


/* EN: Park the owner's lowering state and start the child body in borrowed body.
 * RU: Сохранить состояние владельца и начать дочернее тело в заимствованном body. */
int source_task_body_begin(FILE *body, SourceMark at);


/* EN: Restore the owner after finishing the child. Capture arrives in param.
 * When captures is supplied, retain cells for a callable instead of taking their values.
 * Return the owner tuple's SSA, or -1 on failure.
 * RU: Восстановить владельца после дочернего тела. Захват приходит в param.
 * При captures сохранить ячейки вызываемой функции вместо чтения их значений.
 * Вернуть SSA массива владельца или -1 при ошибке. */
int source_task_body_end(FirType result, unsigned param, FirTaskCaptures *captures, SourceMark at);


#endif
