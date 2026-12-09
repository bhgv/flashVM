/* Copyright (c) 2026 bhgv
 * EN: Time the complete script activation on the FlashVM owner.
 * RU: Измерять полную активацию функции в потоке владельца FlashVM.
 */
#ifndef FLASHVM_FUNCTION_PROFILE_HPP
#define FLASHVM_FUNCTION_PROFILE_HPP
#include "runtime.hpp"
#include "function_profile_store.h"

extern bool fvm_function_profiling; /* Frozen before guest threads start. */


/* [GC:] EN: Borrow the script label or resolve its existing binding without running getters.
 * RU: Заимствовать имя скрипта или его имеющуюся привязку без запуска аксессоров. */
const char *fvm_script_call_name(FVM_Context *, const fvm_detail::string &,
    const FVM_Object *callee, const FVM_Object *receiver, const FVM_Object *base_clip);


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
