/* Copyright (c) 2026 bhgv
 * EN: Bounded diagnostic summaries shared by the hosted VM function profilers.
 * RU: Ограниченные сводки для профилирования функций в хостовых VM.
 */
#ifndef FLASHVM_FUNCTION_PROFILE_STORE_H
#define FLASHVM_FUNCTION_PROFILE_STORE_H
#include <stddef.h>
#include <stdint.h>

#define FVM_FUNCTION_PROFILE_CAPACITY 2048U /* Distinct sites retained in one process. */
#define FVM_FUNCTION_PROFILE_NONE ((unsigned)-1) /* A call with no live statistics slot. */
#define FVM_FUNCTION_PROFILE_TOP 6U /* Ranked rows per live snapshot. */
#define FVM_FUNCTION_PROFILE_LABEL 49U /* Escaped label bytes including the terminator. */
#define FVM_FUNCTION_PROFILE_LINE 192U /* Two bounded labels and four decimal uint64 fields. */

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


/* EN: A ranked copy with escaped labels and no references into the profiler.
 * RU: Ранжированная копия с экранированными именами без ссылок в профилировщик. */
typedef struct FVM_FunctionProfileSampleRow
{
    char module[FVM_FUNCTION_PROFILE_LABEL];   /* Escaped module label. */
    char function[FVM_FUNCTION_PROFILE_LABEL]; /* Escaped function label. */
    uint64_t site;                            /* Actual compiled entry identity. */
    uint64_t calls;                           /* Completed intervals. */
    uint64_t total_ns;                        /* Inclusive wall time across intervals. */
    uint64_t max_ns;                          /* Longest completed interval. */
} FVM_FunctionProfileSampleRow;


/* EN: A bounded snapshot of completed function calls in one process.
 * RU: Ограниченный снимок завершённых вызовов функций в одном процессе. */
typedef struct FVM_FunctionProfileSample
{
    FVM_FunctionProfileSampleRow rows[FVM_FUNCTION_PROFILE_TOP]; /* Descending inclusive time. */
    unsigned enabled; /* Timings are enabled in this process. */
    unsigned sites;   /* All sites with completed timings, including omitted rows. */
    unsigned used;    /* Populated prefix of rows. */
    uint64_t dropped; /* Unrecorded calls due to the site quota or allocation. */
} FVM_FunctionProfileSample;


/* EN: Copy completed timings from a locked store, or a disabled sample from NULL.
 * The caller owns out. Reading never changes the store or retains its labels.
 * RU: Скопировать завершённые замеры под замком хранилища. NULL задаёт
 * выключенный режим. Снимок out принадлежит вызывающему и независим от хранилища. */
void fvm_function_profile_copy(const FVM_FunctionProfile *profile, FVM_FunctionProfileSample *out);


/* EN: Write one space-delimited row into caller storage. Return bytes or zero
 * if insufficient space. Labels contain no delimiters or JSON metacharacters.
 * RU: Записать строку с разделителем-пробелом в буфер вызывающего. Вернуть
 * число байт или ноль при нехватке места. Имена не содержат разделителей и метасимволов JSON. */
size_t fvm_function_profile_line(const FVM_FunctionProfileSampleRow *row, char *bytes, size_t capacity);


/* EN: Copy the FlashVM process timings under their lock into caller storage.
 * RU: Скопировать замеры процесса FlashVM под замком в буфер вызывающего. */
void fvm_function_profile_read(FVM_FunctionProfileSample *out);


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
