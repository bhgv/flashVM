/* Copyright (c) 2026 bhgv
 * [GC:] EN: Execute nested Vector type applications and preserve shared rows through GC.
 * RU: Исполнить вложенные типы Vector и сохранить общие строки при сборке мусора.
 */
#include "avm2_vector_fixture.hpp"
#include "flashvm/gc.h"
#include "../src/avm2/amf3.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/script.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/runtime.hpp"

namespace
{
using namespace avm2_test;


/* [GC:] EN: Only the global slot keeps the graph alive. Check the shared row,
 * the back edge and the string, then reject serialization without publishing bytes.
 * RU: Только глобальный слот удерживает граф. Проверить общую строку вектора,
 * обратную ссылку и текст, затем отказ записи без публикации байтов. */
bool retained(FVM_Context *context, FVM_Object *root)
{
    if (!root || fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    FVM_Object *domain = fvm_avm2_bound_domain(root->resource_result.object);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != 2)
    {
        return false;
    }
    const FVM_Value &value = plan->entries[0].state.values[1];
    const fvm_avm2::VectorValue *outer = fvm_avm2::vector_value(context, value);
    if (!outer || outer->type != fvm_avm2::VectorNestedAnyType || outer->elements.size() != 3 ||
        outer->elements[1].type != FVM_VALUE_OBJECT || outer->elements[0].object != outer->elements[1].object ||
        outer->elements[2].type != FVM_VALUE_NULL)
    {
        return false;
    }
    const fvm_avm2::VectorValue *row = fvm_avm2::vector_value(context, outer->elements[0]);
    if (!row || row->type != fvm_avm2::VectorAnyType || row->elements.size() != 2 ||
        row->elements[0].type != FVM_VALUE_OBJECT || row->elements[0].object != value.object ||
        row->elements[1].type != FVM_VALUE_STRING || fvm_value_string_size(&row->elements[1]) != 4 ||
        std::memcmp(row->elements[1].string, "kept", 4))
    {
        return false;
    }
    FVM_ExecutionWorkScope work(context);
    fvm_avm2::Script script(context, *plan, 0, root, work);
    fvm_avm2::Bytes bytes;
    bytes.push_back(81);
    return fvm_avm2::write_amf3(script, value, FVM_SWF_DEFAULT_LIMIT, 128, 0, bytes) == FVM_UNSUPPORTED &&
        bytes.size() == 1 && bytes[0] == 81;
}


/* EN: Static forward references, repeated TypeNames and dynamic constructions
 * must locate the same class. Enumeration must return the original row.
 * RU: Ссылки вперёд, повторные TypeName и динамические типы должны дать
 * один класс. Перечисление должно вернуть исходную строку вектора. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0xd0, 0x30,
        0x5d, 1, 0x60, 18, 0x20, 0xac, 0x4f, 1, 1, /* holder === null. */
        0x5d, 1, 0x60, 22, 0x60, 28, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x60, 14, 0x53, 1, 0x60, 22, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x60, 11, 0x53, 1, 0x60, 24, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x60, 12, 0x53, 1, 0x60, 25, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x60, 13, 0x53, 1, 0x60, 26, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 2, 0x60, 15, 0x53, 1, 0x60, 27, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0x60, 22, 0x60, 27, 0xac, 0x4f, 1, 1, /* * != Object. */
        0x5d, 18, 0x60, 28, 0x24, 2, 0x42, 1, 0x68, 18,
        0x60, 18, 0xd5,
        0x5d, 1, 0xd1, 0x66, 19, 0x20, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0xb2, 28, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0xb2, 27, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x86, 27, 0x20, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x86, 22, 0xd1, 0xac, 0x4f, 1, 1,
        0x60, 14, 0x42, 0, 0xd6,
        0xd2, 0xd1, 0x2c, 13, 0x4f, 9, 2, /* row.push(holder, "kept"). */
        0xd1, 0x24, 0, 0xd2, 0x61, 16,
        0xd1, 0x24, 1, 0xd2, 0x61, 16,
        0xd1, 0x24, 3, 0x61, 7,
        0x5d, 1, 0xd1, 0x24, 2, 0x66, 16, 0x20, 0xac, 0x4f, 1, 1,
        0xd1, 0x24, 2, 0x21, 0x61, 16, /* undefined -> null. */
        0x24, 0, 0xd7,
        0x5d, 1, 0x32, 1, 3, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0xd3, 0x1e, 0x24, 0, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0xd3, 0x23, 0xd2, 0xac, 0x4f, 1, 1,
        0x47
    };
    const char *expected[] = {"true", "true", "true", "true", "true", "true", "true", "false",
        "true", "true", "false", "true", "true", "true", "true", "true", "true"};
    const Bytes swf = image(code, sizeof(code), 10, 22);
    FVM_Context *context = 0;
    Trace trace;
    FVM_Result status = FVM_ERROR;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_OK && engine(context, mode) &&
        trace.lines.size() == sizeof(expected) / sizeof(*expected) && retained(context, trace.root);
    for (size_t i = 0; ok && i < trace.lines.size(); ++i)
    {
        ok = trace.lines[i] == expected[i];
    }
    if (!ok)
    {
        std::fprintf(stderr, "Nested Vector mode %d status %d, %lu traces\n", mode, status,
            static_cast<unsigned long>(trace.lines.size()));
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: A third level must fail for both static and dynamic type applications.
 * RU: Третий уровень должен отклоняться и для статического, и для динамического типа. */
bool unsupported(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char empty[] = {0xd0, 0x30, 0x47};
    const unsigned char apply[] = {0xd0, 0x30, 0x60, 2, 0x60, 24, 0x53, 1, 0x29, 0x47};
    const Bytes old = image(empty, sizeof(empty), 9, 22);
    const Bytes deep = image(empty, sizeof(empty), 10, 29);
    const Bytes dynamic = image(apply, sizeof(apply), 10, 22);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    FVM_Context *context = 0;
    Trace trace;
    const bool ok = fvm_swf_inspect(&old[0], old.size(), &info) == FVM_UNSUPPORTED &&
        fvm_swf_inspect(&deep[0], deep.size(), &info) == FVM_UNSUPPORTED &&
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(dynamic, trace, context) == FVM_UNSUPPORTED && engine(context, mode);
    if (!ok)
    {
        std::fprintf(stderr, "Nested Vector admission mode %d\n", mode);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Reject incompatible rows, wildcard/Object confusion and fixed growth.
 * RU: Отклонить несовместимые строки, смешение * и Object, рост фиксированного Vector. */
bool faults(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char wrong[] = {
        0x60, 2, 0x60, 11, 0x53, 1, 0x24, 1, 0x42, 1, 0x24, 0, 0x60, 12, 0x42, 0, 0x61, 16
    };
    const unsigned char mixed[] = {
        0x60, 2, 0x60, 14, 0x53, 1, 0x42, 0, 0x60, 15, 0x42, 0, 0x4f, 9, 1
    };
    const unsigned char fixed[] = {
        0x60, 2, 0x60, 11, 0x53, 1, 0x24, 1, 0x26, 0x42, 2, 0x60, 11, 0x42, 0, 0x4f, 9, 1
    };
    return fault(runtime, mode, wrong, sizeof(wrong), 1034) &&
        fault(runtime, mode, mixed, sizeof(mixed), 1034) &&
        fault(runtime, mode, fixed, sizeof(fixed), 1126);
}
}


/* EN: Verify genuine SWF playback in both modes. / RU: Проверить воспроизведение SWF в обоих режимах. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = playback(runtime, FVM_EXECUTION_INTERPRETER) && faults(runtime, FVM_EXECUTION_INTERPRETER) &&
        unsupported(runtime, FVM_EXECUTION_INTERPRETER) && playback(runtime, FVM_EXECUTION_JIT) &&
        faults(runtime, FVM_EXECUTION_JIT) && unsupported(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS SWF 10 nested Vector, 17 traces, 3 faults/mode, aliases, GC, admission and AMF%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
