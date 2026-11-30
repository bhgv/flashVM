/* Copyright (c) 2026 bhgv
 * EN: Collect process-wide guest opcode counts for the opt-in native player.
 * RU: Собирать счётчики гостевых операций процесса по запросу нативного плеера.
 */
#include "instruction_profile.h"
#include "../../ports/channel_sync.h"
#include <climits>
#include <cstdio>

#define OPCODES 256U /* Complete AVM1 opcode byte domain. */
#define ENGINES 2U   /* Interpreter or compiled execution checkpoint. */

int fvm_instruction_profiling;                 /* Enabled before any guest threads. */
static FVM_PortSync *profile_lock;             /* Enable once, before launching guest owners. */
static unsigned long totals[ENGINES][OPCODES]; /* Saturating counts, under profile_lock. */


/* EN/RU: See instruction_profile.h. / См. instruction_profile.h. */
extern "C" int fvm_instruction_profile_start(void)
{
    if (!profile_lock)
    {
        profile_lock = fvm_port_sync_create();
    }
    fvm_instruction_profiling = profile_lock != NULL;
    return fvm_instruction_profiling;
}


/* EN/RU: See instruction_profile.h. / См. instruction_profile.h. */
extern "C" void fvm_instruction_profile_count(unsigned opcode, int native)
{
    if (profile_lock)
    {
        fvm_port_sync_lock(profile_lock);
        unsigned long &count = totals[native != 0][opcode];
        if (count < ULONG_MAX)
        {
            ++count;
        }
        fvm_port_sync_unlock(profile_lock);
    }
}


/* EN/RU: See instruction_profile.h. / См. instruction_profile.h. */
extern "C" void fvm_instruction_profile_report(void)
{
    if (!profile_lock)
    {
        return;
    }
    unsigned long snapshot[ENGINES][OPCODES];
    fvm_port_sync_lock(profile_lock);
    for (unsigned int engine = 0; engine < ENGINES; ++engine)
    {
        for (unsigned int opcode = 0; opcode < OPCODES; ++opcode)
        {
            snapshot[engine][opcode] = totals[engine][opcode];
        }
    }
    fvm_port_sync_unlock(profile_lock);
    for (unsigned int engine = 0; engine < ENGINES; ++engine)
    {
        for (unsigned int opcode = 0; opcode < OPCODES; ++opcode)
        {
            if (snapshot[engine][opcode])
            {
                std::fprintf(stderr, "NATIVEVM_OPCODE vm=flashvm engine=%s opcode=%u count=%lu\n",
                    engine ? "jit" : "interpreter", opcode, snapshot[engine][opcode]);
            }
        }
    }
}
