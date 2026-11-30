/* Copyright (c) 2026 bhgv
 * EN: Hosted Dis opcode profiling at committed interpreter and native boundaries.
 * RU: Профилирование завершённых инструкций Dis в интерпретаторе и нативных ветвях.
 */
#ifndef DVM_INSTRUCTION_PROFILE_H
#define DVM_INSTRUCTION_PROFILE_H

enum DVM_InstructionEngine
{
    DVM_INSTRUCTION_INTERPRETER, /* Normal decoded C dispatch. */
    DVM_INSTRUCTION_JIT,         /* Accepted hosted JIT callback. */
    DVM_INSTRUCTION_TRANSLATED,  /* A module's successful translated step. */
    DVM_INSTRUCTION_SHARED,      /* One step in a shared arithmetic trace. */
    DVM_INSTRUCTION_ENGINES      /* Number of execution paths. */
};

#ifdef DVM_RUNTIME_INSTRUCTION_PROFILE
/* A disabled runtime needs only a branch. Extracted opcode tests use the no-op below. */
#define DVM_RECORD_OPCODE(engine, opcode) do { \
    if (dvm_instruction_profiling) { \
        dvm_instruction_profile_count(engine, opcode); \
    } \
} while (0)
#else
#define DVM_RECORD_OPCODE(engine, opcode) ((void)(engine), (void)(opcode))
#endif

extern int dvm_instruction_profiling; /* Initialized before starting any resident guests. */


/* EN: Enable profiling from VM_INSTRUCTION_PROFILE=1 at CLI startup.
 * RU: Включить профилирование через VM_INSTRUCTION_PROFILE=1 при запуске CLI. */
void dvm_instruction_profile_start(void);


/* EN: Add one completed byte opcode on the executed path, saturating at UInt64.
 * RU: Добавить выполненный байтовый opcode на пройденном пути до насыщения UInt64. */
void dvm_instruction_profile_count(enum DVM_InstructionEngine engine, unsigned opcode);


/* EN: Print nonzero counters to stderr after joining resident guests.
 * RU: Вывести ненулевые счётчики в stderr после завершения процессов. */
void dvm_instruction_profile_report(void);
#endif
