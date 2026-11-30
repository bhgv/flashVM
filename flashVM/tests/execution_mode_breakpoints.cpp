#include <stdio.h>
#include <stdlib.h>
#include "../src/jit/internal.hpp"
#include "../src/jit/mode_internal.hpp"
#include <cstring>

static unsigned hits;

/* EN: Observe a live frame before the first two actions, including native code.
 * RU: Проверить живой кадр перед первыми двумя действиями, включая нативный код. */
static FVM_Result hit(FVM_Context *c, const FVM_DebugBreakpoint *location, void *)
{
    const unsigned long offset = hits ? 8 : 0;
    FVM_DebugFrame frame;
    if (location->offset != offset || std::strcmp(location->function, "work") ||
        fvm_debug_frame_at(c, 0, &frame) != FVM_OK || frame.offset != offset ||
        frame.engine != (fvm_jit_available() ? FVM_CRASH_ENGINE_JIT : FVM_CRASH_ENGINE_INTERPRETER) ||
        (fvm_jit_available() && (!frame.machine_code || !frame.machine_code_size)))
    {
        fprintf(stderr, "%s:%d: breakpoint lost the live execution frame at %lu\n",
            __FILE__, __LINE__, offset);
        exit(EXIT_FAILURE);
    }
    if (++hits == 1 &&
        (fvm_debug_set_breakpoint(c, "work", 0, 0) != FVM_OK || fvm_debug_next_action(c) != FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    return FVM_OK;
}


int main()
{
    FVM_Config cfg;
    FVM_Runtime *rt;
    FVM_Context *c;
    FVM_Value out;
    const unsigned char body[] = {0x96, 5, 0, 7, 42, 0, 0, 0, 0x3e, 0};
    if (!(fvm_config_init(&cfg) == FVM_OK && fvm_runtime_create(&cfg, &rt) == FVM_OK &&
          fvm_context_create(rt, &c) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_ScriptFunction script;
    script.name = "work";
    script.body.assign(body, body + sizeof(body));
    c->script_functions["work"] = script;
    if (!(fvm_execution_set_mode(c, FVM_EXECUTION_JIT, 0) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_avm1_call(c, "work", 0, 0, 0, &out) == FVM_OK && out.number == 42))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_ExecutionStats before;
    before.struct_size = sizeof(before);
    if (!(fvm_execution_get_stats(c, &before) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_debug_set_breakpoint_handler(c, hit, 0) == FVM_OK && fvm_debug_set_breakpoint(c, "work", 0, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_avm1_call(c, "work", 0, 0, 0, &out) == FVM_OK && out.number == 42 && hits == 2))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_ExecutionStats after;
    after.struct_size = sizeof(after);
    const int native = fvm_jit_available() ? 1 : 0;
    if (!(fvm_execution_get_stats(c, &after) == FVM_OK && after.native_entries == before.native_entries + native &&
          after.interpreter_entries == before.interpreter_entries + (1 - native)))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_avm1_call(c, "work", 0, 0, 0, &out) == FVM_OK && hits == 2))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_execution_get_stats(c, &after) == FVM_OK &&
          after.native_entries == before.native_entries + 2 * native))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    /* EN/RU: Explicit attachments stay active in manual mode. / Явный JIT остаётся в ручном режиме. */
    FVM_Object *fn;
    if (!(fvm_function_create_avm1(c, body, sizeof(body), 0, 0, 0, &fn) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    FVM_JitCode *code = 0;
    if (fvm_jit_available())
    {
        if (!(fvm_jit_compile(body, sizeof(body), &code) == FVM_OK &&
              fvm_function_set_body(c, fn, fvm_jit_body, code, 0) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    if (!(fvm_debug_set_breakpoint_handler(c, 0, 0) == FVM_OK &&
          fvm_debug_set_breakpoint(c, "<function>", 0, 1) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_execution_set_mode(c, FVM_EXECUTION_MANUAL, 0) == FVM_OK &&
          fvm_execution_get_stats(c, &before) == FVM_OK))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_function_invoke(c, fn, 0, 0, 0, &out) == FVM_OK && out.number == 42 &&
          fvm_execution_get_stats(c, &after) == FVM_OK && after.native_entries == before.native_entries + native))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (!(fvm_debug_set_breakpoint(c, "", 0, 1) == FVM_OK &&
          fvm_execution_set_mode(c, FVM_EXECUTION_JIT, 0) == FVM_OK &&
          fvm_avm1_execute(c, body, sizeof(body)) == FVM_OK && fvm_execution_get_stats(c, &after) == FVM_OK &&
          after.native_entries == before.native_entries + 2 * native))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    if (code)
    {
        if (!(fvm_function_set_body(c, fn, 0, 0, 0) == FVM_OK && fvm_jit_destroy(code) == FVM_OK))
        {
            fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
            exit(EXIT_FAILURE);
        }
    }
    if (!(fvm_debug_set_breakpoint(c, "", 0, 0) == FVM_OK && !fvm_debug_has_breakpoints(c, fvm_detail::string())))
    {
        fprintf(stderr, "%s:%d: condition check failed\n", __FILE__, __LINE__);
        exit(EXIT_FAILURE);
    }
    fvm_context_destroy(c);
    fvm_runtime_destroy(rt);
    return 0;
}
