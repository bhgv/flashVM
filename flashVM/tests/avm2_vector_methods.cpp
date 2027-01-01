/* Copyright (c) 2026 bhgv
 * EN: Execute typed Vector sequence methods through a real SWF 10 initializer.
 * RU: Исполнить методы последовательности Vector в реальном инициализаторе SWF 10.
 */
#include "avm2_fixture.hpp"
#include "../src/core/runtime.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cstdio>

namespace
{
using namespace avm2_test;


/* EN: Embed public calls and three TypeNames in an eager DoABC movie.
 * RU: Встроить открытые вызовы и три TypeName в ролик с принудительным DoABC. */
Bytes image(const unsigned char *code, size_t count)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Vector", "int", "Number", "push", "fixed", "length",
        "slice", "concat", "reverse", "indexOf", "lastIndexOf", "join", "toString", "toLocaleString",
        "0", "__AS3__.vec", "|", "2"};
    u30(abc, sizeof(names) / sizeof(*names) + 2);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char pool[] = {
        2, 0, '|', /* 20: separator with embedded NUL. */
        3, 0x16, 0, 0x16, 17, 0, 20
    };
    abc.insert(abc.end(), pool, pool + sizeof(pool));
    for (unsigned int i = 1; i <= 16; ++i)
    {
        const unsigned char qname[] = {7, static_cast<unsigned char>(i == 2 ? 2 : 1), static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {
        0x1d, 2, 1, 3, 0x1d, 2, 1, 4, 0x1d, 2, 1, 0, /* 17: int, 18: Number, 19: *. */
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    body(abc, 0, 8, 4, 0, 1, code, count);
    return movie(abc, 0, false, 10);
}


/* EN: Require one method entry. Count native register regions separately.
 * RU: Требовать один вход в метод. Участки регистрового JIT учитывать отдельно. */
bool entered(FVM_Context *context, FVM_ExecutionMode mode)
{
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    return fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        stats.native_entries == (native ? 1U + context->execution_mode.abc_register_regions : 0U) &&
        stats.interpreter_entries == (native ? 0U : 1U);
}


/* EN: Compare each trace and require the selected engine to enter without fallback.
 * RU: Сравнить каждую строку trace и требовать запуска выбранного движка без fallback. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0xd0, 0x30,
        0x60, 17, 0x42, 0, 0xd5,
        0xd1, 0x24, 2, 0x24, 4, 0x24, 2, 0x24, 9, 0x4f, 5, 4,
        0xd1, 0x26, 0x61, 6, /* v.fixed = true; reverse must retain identity. */
        0x5d, 1, 0xd1, 0x46, 10, 0, 0xd1, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x46, 14, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x2c, 18, 0x46, 13, 1, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x2c, 19, 0x46, 11, 1, 0x4f, 1, 1, /* "2" -> int. */
        0x5d, 1, 0xd1, 0x24, 2, 0x24, 0xfe, 0x46, 11, 2, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 2, 0x46, 12, 1, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 2, 0x24, 0xfe, 0x46, 12, 2, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 9, 0x24, 0x80, 0x46, 12, 2, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 9, 0x24, 4, 0x46, 11, 2, 0x4f, 1, 1,
        0xd1, 0x24, 0xfd, 0x24, 0xff, 0x46, 8, 2, 0xd6, /* a = v.slice(-3,-1). */
        0x5d, 1, 0xd2, 0x46, 13, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x66, 6, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0xb2, 17, 0x4f, 1, 1,
        0xd2, 0x24, 8, 0x61, 16, /* Edit copy independently. */
        0x5d, 1, 0xd1, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x2c, 20, 0x46, 13, 1, 0x4f, 1, 1,
        0xd1, 0x24, 3, 0x24, 1, 0x46, 8, 2, 0xd7,
        0x5d, 1, 0xd3, 0x66, 7, 0x4f, 1, 1,
        0x5d, 1, 0xd3, 0x24, 0, 0x46, 12, 1, 0x4f, 1, 1,
        0x5d, 1, 0xd3, 0x46, 14, 0, 0x4f, 1, 1,
        0xd3, 0x24, 7, 0x4f, 5, 1, /* SWF 10 concat appends argument blocks in reverse order. */
        0xd1, 0xd2, 0xd3, 0x46, 9, 2, 0xd7,
        0x5d, 1, 0xd3, 0x46, 15, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd3, 0x66, 6, 0x4f, 1, 1,
        0x5d, 1, 0xd3, 0xb2, 17, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x46, 9, 0, 0xd1, 0xac, 0x4f, 1, 1, /* v.concat() !== v. */
        0x5d, 1, 0xd1, 0x24, 0xfd, 0x24, 2, 0xa3, 0x46, 8, 1, 0x70, 0x4f, 1, 1,
        0x60, 18, 0x42, 0, 0xd6,
        0xd2, 0x28, 0x4f, 5, 1,
        0x5d, 1, 0xd2, 0x28, 0x46, 11, 1, 0x4f, 1, 1, /* NaN != NaN. */
        0x60, 19, 0x42, 0, 0xd6,
        0xd2, 0x20, 0x21, 0xd1, 0xd2, 0x4f, 5, 4, /* null, undefined, another Vector and a cycle. */
        0x5d, 1, 0xd2, 0xd1, 0x46, 11, 1, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x2c, 18, 0x46, 13, 1, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x46, 15, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x66, 8, 0x66, 7, 0x4f, 1, 1, /* Bound slice.length. */
        0x5d, 1, 0xd1, 0x66, 13, 0x20, 0x2c, 18, 0x41, 1, 0x4f, 1, 1,
        0x47
    };
    const std::string expected[] = {
        "true", "9,2,4,2", "9|2|4|2", "1", "3", "3", "1", "0", "-1",
        "2,4", "false", "true", "9,2,4,2", std::string("8\0|4", 4), "0", "-1", "",
        "9,2,4,2,7,8,4", "false", "true", "false", "4,2", "-1", "2",
        "null|undefined|9,2,4,2|", ",,9,2,4,2,", "2", "9|2|4|2"
    };
    FVM_Context *context = 0;
    Trace trace;
    FVM_Result status = FVM_ERROR;
    const Bytes swf = image(code, sizeof(code));
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_OK &&
        entered(context, mode) && trace.lines.size() == sizeof(expected) / sizeof(*expected);
    for (size_t i = 0; ok && i < trace.lines.size(); ++i)
    {
        ok = trace.lines[i] == expected[i];
    }
    if (!ok)
    {
        std::fprintf(stderr, "Vector sequence mode %d status %d, %lu traces\n",
            mode, status, static_cast<unsigned long>(trace.lines.size()));
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Validate concrete TypeError and ArgumentError IDs through executed SWFs.
 * RU: Проверить точные коды TypeError и ArgumentError через исполненные SWF. */
bool fault(FVM_Runtime *runtime, FVM_ExecutionMode mode, const unsigned char *code, size_t size, int expected)
{
    const Bytes swf = image(code, size);
    FVM_Context *context = 0;
    Trace trace;
    FVM_Value error, id;
    FVM_Result status = FVM_ERROR;
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_EXCEPTION &&
        fvm_exception_get(context, &error) == FVM_OK && error.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == expected && entered(context, mode);
    if (!ok)
    {
        std::fprintf(stderr, "Vector sequence expected error %d, status %d\n", expected, status);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: An early match must fit the budget, a complete scan of the same Vector must not.
 * RU: Раннее совпадение укладывается в бюджет, полный обход того же Vector его превышает. */
bool budget(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0xd0, 0x30, 0x60, 17, 0x25, 0x80, 0x10, 0x42, 1, 0xd5, /* 2048 zeros. */
        0x5d, 1, 0xd1, 0x24, 0, 0x46, 11, 1, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 1, 0x46, 11, 1, 0x4f, 1, 1,
        0x47
    };
    const Bytes swf = image(code, sizeof(code));
    FVM_Context *context = 0;
    Trace trace;
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(swf, trace, context) == FVM_ERROR &&
        trace.lines.size() == 1 && trace.lines[0] == "0" && entered(context, mode);
    if (!ok)
    {
        std::fprintf(stderr, "Vector search budget failed in mode %d\n", mode);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Reject cross-specialization concat and incorrect arity.
 * RU: Отклонить concat разных специализаций и неверное число аргументов. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char mismatch[] = {
        0xd0, 0x30, 0x60, 17, 0x42, 0, 0x60, 18, 0x42, 0, 0x4f, 9, 1, 0x47
    };
    const unsigned char missing[] = {0xd0, 0x30, 0x60, 17, 0x42, 0, 0x4f, 11, 0, 0x47};
    const unsigned char extra[] = {0xd0, 0x30, 0x60, 17, 0x42, 0, 0x24, 1, 0x4f, 10, 1, 0x47};
    return playback(runtime, mode) && budget(runtime, mode) && fault(runtime, mode, mismatch, sizeof(mismatch), 1034) &&
        fault(runtime, mode, missing, sizeof(missing), 1063) && fault(runtime, mode, extra, sizeof(extra), 1063);
}
}


/* EN: Require parity in both modes. / RU: Требовать совпадения в обоих режимах. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 1;
    }
    config.instruction_limit = 1024;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = run(runtime, FVM_EXECUTION_INTERPRETER) && run(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS SWF 10 Vector sequence, 28 traces, budget and 3 faults/mode%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
