/* Copyright (c) 2026 bhgv
 * EN: Keep compiling AS3 methods after the former 256-body cache ceiling.
 * RU: Продолжать компиляцию методов AS3 после прежней границы в 256 тел.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include <cstdio>

namespace
{
using namespace avm2_test;
const unsigned long Methods = 321;

Bytes many_methods()
{
    const unsigned char pools[] = {16, 0, 46, 0, 0, 0, 0, 0, 0, 0, 0};
    const unsigned char scripts[] = {0, 0, 1, 0, 0}; /* metadata, classes, script init and traits */
    const unsigned char return_void[] = {0x47};
    Bytes abc(pools, pools + sizeof(pools));
    u30(abc, Methods);
    abc.resize(abc.size() + Methods * 4, 0); /* parameter count, return type, name, flags */
    abc.insert(abc.end(), scripts, scripts + sizeof(scripts));
    u30(abc, Methods);
    Bytes entry;
    entry.push_back(0xd0); /* getlocal_0 */
    entry.push_back(0x30); /* pushscope */
    for (unsigned long method = 1; method < Methods; ++method)
    {
        entry.push_back(0xd0);
        entry.push_back(0x44); /* callstatic */
        u30(entry, method);
        entry.push_back(0);    /* no arguments */
        entry.push_back(0x29); /* pop */
    }
    entry.push_back(return_void[0]);
    body(abc, 0, 1, 1, 0, 1, &entry[0], entry.size());
    for (unsigned long method = 1; method < Methods; ++method)
    {
        body(abc, method, 0, 1, 0, 0, return_void, sizeof(return_void));
    }
    return movie(abc, 0);
}

bool check(FVM_Runtime *runtime, const Bytes &swf, FVM_ExecutionMode mode)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_ExecutionStats stats = {};
    stats.struct_size = sizeof(stats);
    const bool played = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(swf, output, context) == FVM_OK &&
        fvm_execution_get_stats(context, &stats) == FVM_OK;
    fvm_context_destroy(context);
    const bool native = mode != FVM_EXECUTION_INTERPRETER && fvm_jit_available();
    const bool accepted = native ? stats.compiled_bodies == Methods && stats.native_entries == Methods &&
        !stats.interpreter_entries && !stats.fallbacks :
        stats.interpreter_entries == Methods && !stats.compiled_bodies && !stats.native_entries;
    if (!played || !accepted)
    {
        std::fprintf(stderr, "mode=%d played=%d compiled=%lu native=%lu interpreter=%lu fallbacks=%lu\n",
            mode, played, stats.compiled_bodies, stats.native_entries, stats.interpreter_entries, stats.fallbacks);
        return false;
    }
    return true;
}
}

int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const Bytes swf = many_methods();
    const bool passed = check(runtime, swf, FVM_EXECUTION_INTERPRETER) &&
        check(runtime, swf, FVM_EXECUTION_LEGACY_JIT) && check(runtime, swf, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    return passed ? 0 : 1;
}
