/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep hosted script checkpoints independent of worker completion.
 * RU: Отделить контрольные точки оконного скрипта от приёмки результата GC.
 */
#ifndef FVM_GC_INTERACTIVE_H
#define FVM_GC_INTERACTIVE_H /* Internal scheduling for event-driven hosts. */
#include "background.h"

#ifdef __cplusplus
extern "C" {
#endif


/* [GC:] EN: On the context owner, defer automatic collection until the next
 * idle turn when a wake is installed and allocation pressure permits. With
 * more, request one follow-up turn after presentation. Return any GC error.
 * RU: На владельце context отложить автоматическую сборку до свободного
 * прохода при наличии сигнала и запасе выделений. Через more запросить
 * один проход после показа. Вернуть возможную ошибку сборки. */
FVM_Result fvm_gc_background_interactive(FVM_Context *context, int *more);


/* [GC:] EN: Set the native input scope and return its previous state.
 * Restore it before the owner processes automatic GC. Explicit GC remains synchronous.
 * RU: Установить режим обработки ввода и вернуть прежнее состояние.
 * Восстановить его перед автоматической сборкой. Явная сборка остаётся синхронной. */
int fvm_gc_background_set_input(FVM_Context *context, int active);


/* [GC:] EN: Advance automatic GC for an audited activation. Frame identifies
 * the current owner scope. Revoke its certificate before a write that can
 * publish a heap edge, a root from outside the frame, or an opaque call.
 * RU: Продвинуть GC в проверенной активации frame. Отозвать допуск до записи
 * ребра кучи, добавления внешнего корня или неизвестного вызова. */
FVM_Result fvm_gc_background_activation(FVM_Context *context, const void *frame);


/* [GC:] EN: Check whether an allocation-free native slice can proceed on this
 * owner without delaying mandatory GC work. Never wait for a worker.
 * RU: Проверить, может ли владелец выполнить машинный участок без выделений,
 * не откладывая обязательную работу GC. Не ждать рабочего потока. */
int fvm_gc_background_slice_allowed(FVM_Context *context);


/* [GC:] EN: Read cumulative owner acceptance time in ms without accessing
 * either worker. Caller owns the active context throughout this read.
 * RU: Прочитать суммарное время приёмки в мс без обращения к рабочим потокам.
 * Во время чтения вызывающий владеет активным контекстом. */
double fvm_gc_background_accept_ms(const FVM_Context *context);


/* [GC:] EN: Read cumulative owner capture time in ms for active context.
 * RU: Прочитать суммарное время подготовки задания в мс для активного context. */
double fvm_gc_background_capture_ms(const FVM_Context *context);

#ifdef __cplusplus
}
#endif
#endif
