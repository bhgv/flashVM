/* Copyright (c) 2026 bhgv
 * EN: Bounded diagnostic summaries shared by the hosted VM function profilers.
 * RU: Ограниченные сводки для профилирования функций в хостовых VM.
 */
#ifndef FLASHVM_FUNCTION_PROFILE_STORE_H
#define FLASHVM_FUNCTION_PROFILE_STORE_H
#include <stdint.h>

#define FVM_FUNCTION_PROFILE_CAPACITY 2048U /* Distinct sites retained in one process. */
#define FVM_FUNCTION_PROFILE_NONE ((unsigned)-1) /* A call with no live statistics slot. */

#ifdef __cplusplus
extern "C" {
#endif


/* EN: A copied function identity and its inclusive wall-clock durations.
 * RU: Скопированное имя функции и суммарные длительности с вложенными вызовами. */
typedef struct FVM_FunctionProfileRow
{
    char *module;        /* Owned module label, possibly empty. */
    char *function;      /* Owned function label, possibly empty when symbols are unavailable. */
    uint64_t site;       /* Actual entry PC or bytecode identity in the selected VM. */
    uint64_t calls;      /* Completed timing intervals. */
    uint64_t total_ns;   /* Sum of measured durations, saturating. */
    uint64_t max_ns;     /* Largest duration. */
} FVM_FunctionProfileRow;


/* EN: A process-local store, initially zeroed, protected by its caller.
 * RU: Хранилище процесса, изначально обнулённое, под замком вызывающего. */
typedef struct FVM_FunctionProfile
{
    FVM_FunctionProfileRow rows[FVM_FUNCTION_PROFILE_CAPACITY]; /* Stable slots while profiling. */
    unsigned count;    /* Initialized prefix of rows. */
    uint64_t dropped;  /* Unrecorded calls due to the site quota or allocation. */
} FVM_FunctionProfile;


/* EN: Find or copy a site identity. Borrow both zero-terminated names for the call.
 * Return FVM_FUNCTION_PROFILE_NONE and count a drop if the store cannot grow.
 * RU: Найти или скопировать имя позиции. Строки заимствуются до возврата.
 * При переполнении или нехватке памяти учесть потерю и вернуть NONE. */
unsigned fvm_function_profile_site(FVM_FunctionProfile *profile, const char *module,
    const char *function, uint64_t site);


/* EN: Add a completed inclusive duration to a stable slot under the caller's lock.
 * RU: Учесть полную длительность в постоянной позиции под замком вызывающего. */
void fvm_function_profile_add(FVM_FunctionProfile *profile, unsigned slot, uint64_t elapsed);


/* EN: Print detached summaries after all profiled threads stop, then free owned names.
 * RU: Напечатать сводки после завершения всех потоков и освободить скопированные имена. */
void fvm_function_profile_emit(FVM_FunctionProfile *profile, const char *vm);

#ifdef __cplusplus
}
#endif
#endif
