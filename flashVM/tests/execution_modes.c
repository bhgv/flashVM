/* C89 entry options select interpreter/JIT, cache supported bodies and retain unsupported fallback. */
#include <stdio.h>
#include <stdlib.h>
#include "flashvm/execution_mode.h"
#include "flashvm/standard.h"


/* EN: With c already in JIT mode, cross the old cache limit using separate
 * supported and unsupported bodies. Return zero if a late body failed to cache.
 * RU: Превысить старый предел кеша c в режиме JIT разными поддерживаемыми и
 * неподдерживаемыми телами. Вернуть ноль, если позднее тело не попало в кеш. */
static int cache_many_bodies(FVM_Context *c)
{
    unsigned char body[] = {0x96, 5, 0, 7, 0, 0, 0, 0, 0x3e, 0};
    unsigned char unsupported[] = {0x99, 2, 0, 1, 0, 0x16, 0x96, 5, 0, 7, 0, 0, 0, 0, 0x3e, 0};
    FVM_ExecutionStats before, after;
    unsigned i;
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    if (fvm_execution_get_stats(c, &before) != FVM_OK)
    {
        return 0;
    }
    for (i = 64; i < 128; ++i)
    {
        body[4] = (unsigned char)i;
        unsupported[10] = (unsigned char)i;
        if (fvm_avm1_execute(c, unsupported, sizeof(unsupported)) != FVM_OK ||
            fvm_avm1_execute(c, body, sizeof(body)) != FVM_OK)
        {
            return 0;
        }
    }
    return fvm_avm1_execute(c, body, sizeof(body)) == FVM_OK &&
        fvm_avm1_execute(c, unsupported, sizeof(unsupported)) == FVM_OK &&
        fvm_execution_get_stats(c, &after) == FVM_OK &&
        after.compiled_bodies - before.compiled_bodies == 64 &&
        after.native_entries - before.native_entries == 65 &&
        after.interpreter_entries - before.interpreter_entries == 65 &&
        after.cache_hits - before.cache_hits == 2;
}


int main(void)
{
    const unsigned char body[] = {0x96, 3, 0, 0, 'x', 0, 0x1c, 0x96, 5, 0, 7, 22, 0, 0, 0, 0x0a, 0x3e, 0};
    /* An unreachable reserved opcode 0x16 retains whole-body interpreter fallback. */
    const unsigned char unsupported[] = {0x99, 2, 0, 1, 0, 0x16, 0x96, 5, 0, 7, 42, 0, 0, 0, 0x3e, 0};
    const char *params[] = {"x"};
    FVM_Config cfg;
    FVM_Runtime *rt;
    FVM_Context *c;
    FVM_Object *fn, *fallback;
    FVM_Value arg, out;
    FVM_ExecutionOptions options, current;
    FVM_ExecutionStats stats;
    unsigned long native;
    if (!(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &rt) == FVM_OK &&
          fvm_context_create(rt, &c) == FVM_OK && fvm_standard_install(c) == FVM_OK &&
          fvm_execution_options_init(&options) == FVM_OK && options.mode == FVM_EXECUTION_INTERPRETER &&
          !options.flags))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_function_create_avm1(c, body, sizeof(body), 1, params, 0, &fn) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(&arg, 20);
    if (!(fvm_function_invoke_options(c, fn, 0, 1, &arg, &out, &options) == FVM_OK && out.number == 42))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    stats.struct_size = sizeof(stats);
    if (!(fvm_execution_get_stats(c, &stats) == FVM_OK && stats.native_entries == 0 && stats.interpreter_entries == 1))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    options.mode = FVM_EXECUTION_JIT;
    if (!(fvm_function_invoke_options(c, fn, 0, 1, &arg, &out, &options) == FVM_OK && out.number == 42 &&
          fvm_function_invoke_options(c, fn, 0, 1, &arg, &out, 0) == FVM_OK && out.number == 42))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_execution_get_stats(c, &stats) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    native = fvm_jit_available() ? 2 : 0;
    if (!(stats.native_entries == native))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (native)
    {
        if (!(stats.compiled_bodies == 1 && stats.cache_hits == 1))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    options.mode = FVM_EXECUTION_INTERPRETER;
    if (!(fvm_function_invoke_options(c, fn, 0, 1, &arg, &out, &options) == FVM_OK && out.number == 42 &&
          fvm_execution_get_stats(c, &stats) == FVM_OK && stats.native_entries == native))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_value_number(&arg, 20);
    if (!(fvm_set_global(c, "x", &arg) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    options.mode = FVM_EXECUTION_JIT;
    if (!(fvm_avm1_execute_options(c, body, sizeof(body), &options) == FVM_OK &&
          fvm_execution_get_stats(c, &stats) == FVM_OK && stats.native_entries == native + (native ? 1 : 0)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_function_create_avm1(c, unsupported, sizeof(unsupported), 0, 0, 0, &fallback) == FVM_OK &&
          fvm_function_invoke_options(c, fallback, 0, 0, 0, &out, 0) == FVM_OK && out.number == 42 &&
          fvm_function_invoke_options(c, fallback, 0, 0, 0, &out, 0) == FVM_OK && out.number == 42 &&
          fvm_execution_get_stats(c, &stats) == FVM_OK && stats.fallbacks >= 2))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    current.struct_size = sizeof(current);
    if (!(fvm_execution_get_options(c, &current) == FVM_OK && current.mode == FVM_EXECUTION_JIT))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (native && !cache_many_bodies(c))
    {
        fputs("automatic JIT cache did not retain late supported and unsupported bodies\n", stderr);
        exit(EXIT_FAILURE);
    }
    options.flags = 8;
    fvm_value_number(&out, 99);
    if (!(fvm_function_invoke_options(c, fn, 0, 0, 0, &out, &options) == FVM_INVALID_ARGUMENT && out.number == 99))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    options.flags = 0;
    options.struct_size = 0;
    if (!(fvm_avm1_execute_options(c, body, sizeof(body), &options) == FVM_INVALID_ARGUMENT))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_execution_set_mode(c, (FVM_ExecutionMode)3, 0) == FVM_INVALID_ARGUMENT &&
          fvm_execution_set_mode(c, FVM_EXECUTION_INTERPRETER, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_context_destroy(c);
    fvm_runtime_destroy(rt);
    return 0;
}
