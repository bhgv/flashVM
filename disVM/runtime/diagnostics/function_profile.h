/* Copyright (c) 2026 bhgv
 * EN: Timing at actual Dis guest-frame transitions on native owners.
 * RU: Замеры при реальных сменах кадра Dis на нативных владельцах.
 */
#ifndef DVM_FUNCTION_PROFILE_H
#define DVM_FUNCTION_PROFILE_H

struct Prog;
struct Module;
struct Inst;
struct FVM_FunctionProfileSample;

extern int dvm_function_profiling; /* Initialized before launching guest owners. */

#ifdef DVM_RUNTIME_INSTRUCTION_PROFILE
#define DVM_PROFILE_FRAME(owner, module, frame, pc) do { \
    if (dvm_function_profiling) { \
        dvm_function_profile_frame(owner, module, frame, pc); \
    } \
} while (0)
#else
#define DVM_PROFILE_FRAME(owner, module, frame, pc) ((void)0)
#endif


/* EN: Enable sampling from VM_FUNCTION_PROFILE before any guest starts.
 * RU: Включить замеры из VM_FUNCTION_PROFILE до запуска гостевых потоков. */
void dvm_function_profile_start(void);


/* EN: Observe the checked module, frame and next PC of this owner's active guest.
 * Borrow all VM data for the call. No managed references are retained.
 * RU: Учесть проверенные модуль, кадр и следующий PC активного гостя.
 * Заимствовать данные VM до возврата. Управляемые ссылки не удерживаются. */
void dvm_function_profile_frame(const struct Prog *owner, const struct Module *module,
    const void *frame, const struct Inst *pc);


/* EN: Finish this native owner's outstanding samples before retiring it.
 * RU: Завершить оставшиеся замеры нативного владельца перед его остановкой. */
void dvm_function_profile_finish(void);


/* EN: Copy process timings under the store lock. Caller owns the snapshot.
 * RU: Скопировать замеры процесса под замком. Снимок принадлежит вызывающему. */
void dvm_function_profile_read(struct FVM_FunctionProfileSample *out);


/* EN: Write the process summary after all resident guests have joined.
 * RU: Записать сводку процесса после завершения резидентных гостей. */
void dvm_function_profile_report(void);

#endif
