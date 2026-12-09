/* Copyright (c) 2026 bhgv
 * EN: Time the complete script activation on the FlashVM owner.
 * RU: Измерять полную активацию функции в потоке владельца FlashVM.
 */
#ifndef FLASHVM_FUNCTION_PROFILE_HPP
#define FLASHVM_FUNCTION_PROFILE_HPP
#include "runtime.hpp"
#include "function_profile_store.h"

extern bool fvm_function_profiling; /* Frozen before guest threads start. */


/* [GC:] EN: On context's owner, look for callee in the rooted receiver,
 * base clip, optional caller locals and globals. Borrow the first matching
 * name until its property changes, or return an empty string. No allocation.
 * RU: У владельца context найти callee среди полей удерживаемых получателя,
 * клипа, необязательных локальных переменных вызывающего и глобальных полей.
 * Заимствовать первое имя до изменения свойства либо вернуть пустую строку. */
const char *fvm_script_binding_name(FVM_Context *context, const FVM_Object *callee,
    const FVM_Object *receiver, const FVM_Object *base_clip, const FVM_Object *caller_locals);


/* [GC:] EN: Borrow the script label or resolve its existing binding without running getters.
 * RU: Заимствовать имя скрипта или его имеющуюся привязку без запуска аксессоров. */
const char *fvm_script_call_name(FVM_Context *, const fvm_detail::string &,
    const FVM_Object *callee, const FVM_Object *receiver, const FVM_Object *base_clip,
    const FVM_Object *caller_locals = NULL);


/* EN: Measure a borrowed script call and finish the sample on every exit path.
 * RU: Измерить заимствованную активацию и завершить замер при любом выходе. */
class FVM_FunctionProfileScope
{
    unsigned slot_;    /* Stable slot in the process summary. */
    uint64_t started_; /* Host monotonic start, or zero if no sample is active. */

    FVM_FunctionProfileScope(const FVM_FunctionProfileScope &);
    FVM_FunctionProfileScope &operator=(const FVM_FunctionProfileScope &);

  public:

    /* EN: Look up the incoming name and immutable body if enabled.
     * RU: Найти имя вызова и неизменное тело, если измерение включено. */
    FVM_FunctionProfileScope(FVM_Context *context, const fvm_detail::string &name,
        const FVM_ScriptFunction &function, const FVM_Object *callee,
        const FVM_Object *receiver, const FVM_Object *base_clip);

    /* EN: Add the completed duration without accessing guest state.
     * RU: Учесть длительность без доступа к состоянию гостя. */
    ~FVM_FunctionProfileScope();
};

#endif
