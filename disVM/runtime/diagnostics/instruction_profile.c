/* Copyright (c) 2026 bhgv
 * EN: Separate hosted Dis opcode counters by the execution path that handled them.
 * RU: Собирать счётчики Dis по пути исполнения, обработавшему инструкцию.
 */
#include "instruction_profile.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OPCODES 256U /* Complete Dis opcode byte domain. */

int dvm_instruction_profiling;                           /* Read-only after launching guests. */
static uint64_t counts[DVM_INSTRUCTION_ENGINES][OPCODES]; /* Atomic counters shared by native owners. */


/* EN/RU: See instruction_profile.h. / См. instruction_profile.h. */
void dvm_instruction_profile_start(void)
{
    const char *setting = getenv("VM_INSTRUCTION_PROFILE");
    dvm_instruction_profiling = setting && !strcmp(setting, "1");
}


/* EN/RU: See instruction_profile.h. / См. instruction_profile.h. */
void dvm_instruction_profile_count(enum DVM_InstructionEngine engine, unsigned opcode)
{
    uint64_t *counter = &counts[engine][opcode];
    uint64_t count = __atomic_load_n(counter, __ATOMIC_RELAXED);
    while (count != UINT64_MAX && !__atomic_compare_exchange_n(counter, &count, count + 1U,
        1, __ATOMIC_RELAXED, __ATOMIC_RELAXED))
    {
        /* Failed exchange refreshes count from the other guest. */
    }
}


/* EN/RU: See instruction_profile.h. / См. instruction_profile.h. */
void dvm_instruction_profile_report(void)
{
    static const char *const names[] = {"interpreter", "jit", "translated", "shared"}; /* Output labels. */
    if (!dvm_instruction_profiling)
    {
        return;
    }
    for (unsigned engine = 0; engine < DVM_INSTRUCTION_ENGINES; ++engine)
    {
        for (unsigned opcode = 0; opcode < OPCODES; ++opcode)
        {
            uint64_t count = __atomic_load_n(&counts[engine][opcode], __ATOMIC_RELAXED);
            if (count)
            {
                fprintf(stderr, "NATIVEVM_OPCODE vm=disvm engine=%s opcode=%u count=%" PRIu64 "\n",
                    names[engine], opcode, count);
            }
        }
    }
}
