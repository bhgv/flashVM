/* Copyright (c) 2026 bhgv
 * EN: Private exchange of captured ActionScript bindings between task owners.
 * RU: Внутренний обмен захваченными привязками ActionScript между владельцами.
 */
#ifndef FVM_STANDARD_ASYNC_CAPTURE_HPP
#define FVM_STANDARD_ASYNC_CAPTURE_HPP
#include "flashvm/value.h"
#include "../details/string.hpp"

struct FVM_AsyncCapture; /* Owns copied publication bytes and owner-local pins. */


/* [GC:] EN: Pin names in the original scope and build a detached initial scope.
 * RU: Удержать имена исходного окружения и подготовить его отделённую копию. */
FVM_Result fvm_async_capture_binding(FVM_Context *, FVM_Object *, FVM_Object *, const FVM_Value *, FVM_Value *);
FVM_Result fvm_async_capture_from_binding(FVM_Context *, FVM_Object *, FVM_AsyncCapture **, FVM_Value *);
FVM_Result fvm_async_capture_create(FVM_Context *, FVM_Object *, FVM_Object *, const FVM_Value &,
                                    FVM_AsyncCapture **, FVM_Value *);


/* [GC:] EN: Release the owner pins only after the worker has joined.
 * RU: Снять корни владельца только после завершения рабочего потока. */
void fvm_async_capture_destroy(FVM_Context *, FVM_AsyncCapture *);

/* EN: Wake the capturing worker and make its wait fail after cooperative stop.
 * RU: Разбудить поток с захватами и завершить ожидание после запроса остановки. */
void fvm_async_capture_cancel(FVM_AsyncCapture *);

/* EN: Set the host wake before starting the worker. State lives through join.
 * RU: Установить сигнал владельца до запуска потока. Состояние живёт до join. */
void fvm_async_capture_notify(FVM_AsyncCapture *, void (*notify)(void *), void *state);


/* EN: Advance one publication direction on the caller's owner.
 * RU: Обслужить одно направление публикации в контексте владельца. */
FVM_Result fvm_async_capture_owner(FVM_Context *, FVM_AsyncCapture *, bool receive, unsigned long writer);


/* [GC:] EN: Borrow the copied function's private lexical scope while it runs.
 * RU: Заимствовать отделённое окружение скопированной функции на время исполнения. */
FVM_Result fvm_async_capture_enter(FVM_Context *, FVM_Object *, FVM_AsyncCapture *);
void fvm_async_capture_leave(FVM_Context *);
FVM_Result fvm_async_capture_poll(FVM_Context *);

/* EN: Inspect detached publication state under its mutex, without touching either VM heap.
 * RU: Проверить состояние публикаций под мьютексом без доступа к кучам VM. */
bool fvm_async_capture_ready(FVM_AsyncCapture *);

/* [GC:] EN: Queue a binding event with old/new values and its accepted publisher.
 * RU: Поставить в очередь событие привязки со старым и новым значениями и автором. */
FVM_Result fvm_async_observer_publish(FVM_Context *, FVM_Object *, const char *, const FVM_Value *,
                                      unsigned long writer, unsigned long version);
FVM_Object *fvm_async_binding_owner(FVM_Context *, FVM_Object *, FVM_Object *, const fvm_detail::string &);

#endif
