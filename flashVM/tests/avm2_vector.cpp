/* Copyright (c) 2026 bhgv
 * EN: Execute Vector specializations and applytype in actual Player 10 SWF.
 * RU: Исполнить специализации Vector и applytype в реальном SWF Player 10.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/runtime.hpp"
#include <cstdio>

namespace
{
using namespace avm2_test;


/* EN: Assemble an initializer with a typed global slot and public late names.
 * RU: Собрать инициализатор с типизированным глобальным слотом и поздними именами. */
Bytes image(const unsigned char *code, size_t count, unsigned char version = 10)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Vector", "int", "uint", "Number", "Object",
        "length", "fixed", "push", "pop", "__AS3__.vec", "payload", "kept", "0", "holder"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, 0, 0x16, 11, 2, 1, 1};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    u30(abc, 20);
    for (unsigned int i = 1; i <= 10; ++i)
    {
        const unsigned char qname[] = {7, static_cast<unsigned char>(i == 2 ? 2 : 1), static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char generics[] = {
        0x1d, 2, 1, 3, 0x1d, 2, 1, 4, 0x1d, 2, 1, 5,
        0x1d, 2, 1, 0, 0x1d, 2, 1, 6,
        0x1b, 1, /* 16: public MultinameL. */
        7, 1, 12, 7, 1, 15, 7, 1, 14 /* 17: payload, 18: holder, 19: "0". */
    };
    abc.insert(abc.end(), generics, generics + sizeof(generics));
    const unsigned char script[] = {
        1, 0, 0, 0, 0, /* One method. */
        0, 0, 1, 0, 1, /* No metadata/classes; one script with one trait. */
        18, 0, 1, 14, 0, /* holder: Vector.<*>, default null. */
        1 /* One method body. */
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    body(abc, 0, 8, 3, 0, 1, code, count);
    return movie(abc, 0, false, version);
}


/* EN: Require actual native entries with no fallback when JIT is supported.
 * RU: Требовать нативных входов без fallback при доступном JIT. */
bool engine(FVM_Context *context, FVM_ExecutionMode mode)
{
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    return fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries == 1 && !stats.interpreter_entries :
            stats.interpreter_entries == 1 && !stats.native_entries);
}


/* EN: Compare static and dynamic class identity, coercion, mutation, and retained GC edges.
 * RU: Сравнить статический и динамический класс, приведение, изменение и ссылки GC. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0xd0, 0x30,
        0x5d, 1, 0x60, 2, 0x60, 3, 0x53, 1, 0x60, 11, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x60, 4, 0x53, 1, 0x60, 12, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x60, 5, 0x53, 1, 0x60, 13, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x20, 0x53, 1, 0x60, 14, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x60, 6, 0x53, 1, 0x60, 15, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 14, 0x60, 15, 0xac, 0x4f, 1, 1, /* Distinct Object and *. */
        0x5d, 11, 0x24, 2, 0x4a, 11, 1, 0xd5, /* new Vector.<int>(2). */
        0x5d, 1, 0xd1, 0x66, 7, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 0, 0x66, 16, 0x4f, 1, 1,
        0xd1, 0x24, 7, 0x24, 2, 0xa3, 0x61, 19, /* v["0"] = 3.5 => 3. */
        0x5d, 1, 0xd1, 0x66, 19, 0x4f, 1, 1,
        0xd1, 0x24, 2, 0x24, 9, 0x61, 16, /* Append exactly at length. */
        0x5d, 1, 0xd1, 0x24, 0xff, 0x24, 6, 0x46, 9, 2, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x46, 10, 0, 0x4f, 1, 1,
        0xd1, 0x26, 0x61, 8, /* fixed = true */
        0xd1, 0x24, 1, 0x24, 12, 0x61, 16,
        0x5d, 1, 0xd1, 0x24, 1, 0x66, 16, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x66, 8, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0xb2, 11, 0x4f, 1, 1, /* is Vector.<int> */
        0x5d, 1, 0xd1, 0xb2, 12, 0x4f, 1, 1,
        0x60, 12, 0x24, 1, 0x42, 1, 0xd6,
        0xd2, 0x24, 0, 0x24, 0xff, 0x61, 16,
        0x5d, 1, 0xd2, 0x66, 19, 0x4f, 1, 1,
        0x60, 13, 0x24, 1, 0x42, 1, 0xd6,
        0x5d, 1, 0xd2, 0x66, 19, 0x4f, 1, 1, /* Number default 0. */
        0xd2, 0x24, 0, 0x24, 3, 0x24, 2, 0xa3, 0x61, 16,
        0x5d, 1, 0xd2, 0x66, 19, 0x4f, 1, 1,
        0x60, 15, 0x24, 1, 0x42, 1, 0xd6,
        0xd2, 0x24, 0, 0x21, 0x61, 16,
        0x5d, 1, 0xd2, 0x66, 19, 0x20, 0xac, 0x4f, 1, 1, /* undefined -> null. */
        0x5d, 18, 0x60, 14, 0x24, 2, 0x42, 1, 0x68, 18,
        0x60, 18, 0xd6,
        0x5d, 1, 0xd2, 0x66, 19, 0x20, 0xac, 0x4f, 1, 1,
        0xd2, 0x24, 0, 0x2c, 12, 0x24, 77, 0x55, 1, 0x61, 16,
        0xd2, 0x24, 1, 0x2c, 13, 0x61, 16,
        0x47
    };
    const char *expected[] = {"true", "true", "true", "true", "true", "false",
        "2", "0", "3", "5", "6", "12", "true", "true", "false",
        "4294967295", "0", "1.5", "true", "true"};
    const Bytes swf = image(code, sizeof(code));
    FVM_Context *context = 0;
    Trace trace;
    FVM_Result status = FVM_ERROR;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_OK && engine(context, mode) &&
        trace.lines.size() == sizeof(expected) / sizeof(*expected);
    for (size_t i = 0; ok && i < trace.lines.size(); ++i)
    {
        ok = trace.lines[i] == expected[i];
    }
    if (ok)
    {
        FVM_Object *domain = fvm_avm2_bound_domain(trace.root->resource_result.object);
        FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
        ok = plan && plan->entries.size() == 1 && plan->entries[0].state.values.size() == 2 &&
            fvm_gc_collect(context, 0) == FVM_OK;
        if (ok)
        {
            const fvm_avm2::VectorValue *vector = fvm_avm2::vector_value(context, plan->entries[0].state.values[1]);
            FVM_Value payload;
            ok = vector && vector->type == fvm_avm2::VectorAnyType && vector->elements.size() == 2 &&
                vector->elements[0].type == FVM_VALUE_OBJECT &&
                fvm_object_get(context, vector->elements[0].object, "payload", &payload) == FVM_OK &&
                payload.type == FVM_VALUE_NUMBER && payload.number == 77 &&
                vector->elements[1].type == FVM_VALUE_STRING &&
                fvm_value_string_size(&vector->elements[1]) == 4 &&
                !std::memcmp(vector->elements[1].string, "kept", 4);
        }
    }
    if (!ok)
    {
        std::fprintf(stderr, "Vector playback mode %d status %d, %lu traces\n",
            mode, status, static_cast<unsigned long>(trace.lines.size()));
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Check error IDs, not just failure return codes, for real executed ABC.
 * RU: Проверить идентификаторы ошибок при фактическом исполнении ABC. */
bool fault(FVM_Runtime *runtime, FVM_ExecutionMode mode, const unsigned char *tail, size_t count, int error_id)
{
    const unsigned char prefix[] = {0xd0, 0x30};
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), tail, tail + count);
    code.push_back(0x47);
    const Bytes swf = image(&code[0], code.size());
    FVM_Context *context = 0;
    Trace trace;
    FVM_Value error, id;
    FVM_Result status = FVM_ERROR;
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_EXCEPTION &&
        fvm_exception_get(context, &error) == FVM_OK && error.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, error.object, "errorID", &id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == error_id && engine(context, mode);
    if (!ok)
    {
        std::fprintf(stderr, "Vector error %d mode %d status %d\n", error_id, mode, status);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Check bad type applications, fixed resize, and index ranges.
 * RU: Проверить ошибочные параметры, фиксированную длину и границы индекса. */
bool faults(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char arity[] = {0x60, 2, 0x53, 0, 0x29};
    const unsigned char nongeneric[] = {0x60, 3, 0x60, 3, 0x53, 1, 0x29};
    const unsigned char argument[] = {0x60, 2, 0x24, 1, 0x53, 1, 0x29};
    const unsigned char fixed[] = {0x60, 11, 0x24, 1, 0x26, 0x42, 2, 0x24, 2, 0x61, 7};
    const unsigned char fixed_push[] = {0x60, 11, 0x24, 1, 0x26, 0x42, 2, 0x24, 2, 0x4f, 9, 1};
    const unsigned char range[] = {0x60, 11, 0x42, 0, 0x24, 0, 0x66, 16, 0x29};
    const unsigned char gap[] = {0x60, 11, 0x42, 0, 0x24, 1, 0x24, 2, 0x61, 16};
    return fault(runtime, mode, arity, sizeof(arity), 1128) &&
        fault(runtime, mode, nongeneric, sizeof(nongeneric), 1127) &&
        fault(runtime, mode, argument, sizeof(argument), 1107) &&
        fault(runtime, mode, fixed, sizeof(fixed), 1126) &&
        fault(runtime, mode, fixed_push, sizeof(fixed_push), 1126) &&
        fault(runtime, mode, range, sizeof(range), 1125) &&
        fault(runtime, mode, gap, sizeof(gap), 1125);
}
}


/* EN: Run native/interpreted fixtures and SWF version/stack admission checks.
 * RU: Выполнить тесты JIT/интерпретатора и проверить версию SWF и стек. */
int main()
{
    const unsigned char empty[] = {0xd0, 0x30, 0x47};
    const unsigned char missing[] = {0xd0, 0x30, 0x60, 2, 0x53, 1, 0x29, 0x47};
    const Bytes old = image(empty, sizeof(empty), 9);
    const Bytes broken = image(missing, sizeof(missing));
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    if (fvm_swf_inspect(&old[0], old.size(), &info) != FVM_UNSUPPORTED ||
        fvm_swf_inspect(&broken[0], broken.size(), &info) != FVM_INVALID_ARGUMENT)
    {
        std::fprintf(stderr, "Vector admission failed\n");
        return 1;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = playback(runtime, FVM_EXECUTION_INTERPRETER) &&
        faults(runtime, FVM_EXECUTION_INTERPRETER) && playback(runtime, FVM_EXECUTION_JIT) &&
        faults(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS 5 Vector specializations, 20 traces, 7 faults/mode, GC, admission%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
