/* Copyright (c) 2026 bhgv
 * EN: Check AS3 Vector conversions, front mutations and live cursors in SWF 10.
 * RU: Проверить преобразования Vector, изменение начала и живые курсоры в SWF 10.
 */
#include "avm2_vector_fixture.hpp"
#include "flashvm/gc.h"

namespace
{


/* EN: Exercise call, callproperty, callproplex and callpropvoid with generic names.
 * RU: Проверить call, callproperty, callproplex и callpropvoid с параметризованными именами. */
bool collections(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0xd0, 0x30,
        /* v = Vector.<int>([-1, 7/2]), via call. */
        0x60, 11, 0x20, 0x24, 0xff, 0x24, 7, 0x24, 2, 0xa3, 0x56, 2, 0x41, 1, 0xd5,
        0x5d, 1, 0xd1, 0x66, 7, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 1, 0x66, 16, 0x4f, 1, 1,
        0xd1, 0x26, 0x61, 8,
        /* Vector.<int>(v) preserves identity. Vector.<uint>(v) makes an unfixed copy. */
        0x5d, 1, 0x5d, 11, 0xd1, 0x46, 11, 1, 0xd1, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x66, 8, 0x4f, 1, 1,
        0x5d, 12, 0xd1, 0x4c, 12, 1, 0xd6,
        0x5d, 1, 0xd2, 0x66, 8, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x66, 19, 0x4f, 1, 1,
        0x5d, 13, 0xd2, 0x4f, 13, 1,
        0x5d, 1, 0xd2, 0x24, 6, 0x24, 0xfe, 0x46, 21, 2, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x46, 20, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x66, 19, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x66, 19, 0x4f, 1, 1,
        /* Deleting an index succeeds without creating a hole or shortening the vector. */
        0x5d, 1, 0xd2, 0x24, 0, 0x6a, 16, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x6a, 19, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x66, 19, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x6a, 8, 0x4f, 1, 1,
        /* A one-based cursor gives a zero-based numeric key and a live value. */
        0xd2, 0x24, 0, 0x1f, 0xd7,
        0x5d, 1, 0xd2, 0xd3, 0x1e, 0x24, 0, 0xac, 0x4f, 1, 1,
        0xd2, 0x24, 0, 0x24, 42, 0x61, 16,
        0x5d, 1, 0xd2, 0xd3, 0x23, 0x4f, 1, 1,
        0x5d, 1, 0x32, 2, 3, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0xd3, 0x23, 0x4f, 1, 1,
        0xd2, 0x24, 1, 0x61, 7,
        0x5d, 1, 0x32, 2, 3, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x20, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd3, 0x4f, 1, 1,
        /* Vector.<*>({length: 1, "0": "kept"}). */
        0x5d, 14, 0x2c, 7, 0x24, 1, 0x2c, 14, 0x2c, 13, 0x55, 2, 0x46, 14, 1, 0xd6,
        0x5d, 1, 0xd2, 0x46, 20, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x46, 20, 0, 0x21, 0xac, 0x4f, 1, 1,
        0x47
    };
    const char *expected[] = {"2", "3", "true", "true", "false", "4294967295", "4", "6",
        "4294967294", "-1", "true", "true", "4294967294", "false", "true", "42", "true", "4294967295", "false", "true", "0", "kept", "true"};
    const Bytes swf = image(code, sizeof(code));
    Trace trace;
    FVM_Context *context = 0;
    FVM_Result status = FVM_ERROR;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_OK && engine(context, mode) &&
        trace.lines.size() == sizeof(expected) / sizeof(*expected) && fvm_gc_collect(context, 0) == FVM_OK;
    for (size_t i = 0; ok && i < trace.lines.size(); ++i)
    {
        ok = trace.lines[i] == expected[i];
    }
    if (!ok)
    {
        std::fprintf(stderr, "Vector conversions mode %d status %d\n", mode, status);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Reject invalid casts, front changes of fixed length and extra shift arguments.
 * RU: Отвергнуть неверное приведение, изменение фиксированной длины и лишние аргументы shift. */
bool failures(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char arity[] = {0x60, 11, 0x20, 0x41, 0, 0x29};
    const unsigned char scalar[] = {0x5d, 11, 0x24, 7, 0x4f, 11, 1};
    const unsigned char fixed[] = {0x60, 11, 0x24, 1, 0x26, 0x42, 2, 0x4f, 20, 0};
    const unsigned char grow[] = {0x60, 11, 0x24, 1, 0x26, 0x42, 2, 0x24, 7, 0x4f, 21, 1};
    const unsigned char extra[] = {0x60, 11, 0x42, 0, 0x24, 0, 0x4f, 20, 1};
    return fault(runtime, mode, arity, sizeof(arity), 1112) && fault(runtime, mode, scalar, sizeof(scalar), 1034) &&
        fault(runtime, mode, fixed, sizeof(fixed), 1126) && fault(runtime, mode, grow, sizeof(grow), 1126) &&
        fault(runtime, mode, extra, sizeof(extra), 1063);
}
}


/* EN: Require identical SWF behavior in both execution modes.
 * RU: Требовать одинакового поведения SWF в обоих режимах исполнения. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = collections(runtime, FVM_EXECUTION_INTERPRETER) && failures(runtime, FVM_EXECUTION_INTERPRETER) &&
        collections(runtime, FVM_EXECUTION_JIT) && failures(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS Vector casts, live enumeration, shifts, 23 traces and 5 faults per mode%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
