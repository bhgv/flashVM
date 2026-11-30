/* Copyright (c) 2026 bhgv
 * EN: Opt-in counts of admitted AVM1 actions in the hosted player.
 * RU: Включаемые счётчики допущенных действий AVM1 для хостового плеера.
 */
#ifndef FVM_INSTRUCTION_PROFILE_H
#define FVM_INSTRUCTION_PROFILE_H
#define FVM_FUNCTION_PROFILE_ENV "VM_FUNCTION_PROFILE" /* Enable hosted guest function timings. */
#define FVM_INSTRUCTION_PROFILE_ENV "VM_INSTRUCTION_PROFILE" /* Enable host opcode reports at launch. */

#ifdef __cplusplus
extern "C" {
#endif

extern int fvm_instruction_profiling; /* Frozen before guest threads start. */


/* EN: Enable counts before creating VM contexts. Return zero on setup failure.
 * RU: Включить счётчики до создания контекстов VM. Ноль при отказе настройки. */
int fvm_instruction_profile_start(void);


/* EN: Count a checked byte opcode on the owning VM thread. native is zero for
 * interpreter dispatch or one for a generated JIT action checkpoint.
 * RU: Сосчитать проверенный байт операции в потоке VM. native равен нулю
 * для интерпретатора или единице для точки исполнения JIT. */
void fvm_instruction_profile_count(unsigned opcode, int native);


/* EN: Print nonzero counts to stderr, including the engine for each action.
 * RU: Вывести ненулевые счётчики в stderr с движком каждого действия. */
void fvm_instruction_profile_report(void);


/* EN: Enable inclusive function timings before starting guest threads.
 * RU: Включить замеры функций до запуска потоков гостя. */
int fvm_function_profile_start(void);


/* EN: Emit and release the process summary after all guest threads stop.
 * RU: Вывести и освободить сводку процесса после завершения потоков гостя. */
void fvm_function_profile_report(void);

#ifdef __cplusplus
}
#endif
#endif
