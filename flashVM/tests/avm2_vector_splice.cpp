/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise AVM+ SWF 10 Vector.splice behavior with independent ABC in both engines.
 * RU: Сверить поведение Vector.splice AVM+ SWF 10 на независимом ABC в обоих движках.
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


/* EN: Wrap count bytes of initializer code in a SWF 10 with two retained globals
 * and a valueOf closure that shrinks the Vector stored in changed.
 * RU: Обернуть count байтов инициализатора code в SWF 10 с двумя глобальными
 * слотами и замыканием valueOf, обнуляющим длину Vector из changed. */
Bytes image(const unsigned char *code, size_t count)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Vector", "int", "uint", "Number", "Object", "push",
        "fixed", "length", "splice", "0", "removed", "changed", "__AS3__.vec",
        "kept", "payload", "7", "valueOf"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char pool[] = {3, 0x16, 0, 0x16, 14, 0, 19};
    abc.insert(abc.end(), pool, pool + sizeof(pool));
    for (unsigned int i = 1; i <= 13; ++i)
    {
        const unsigned char name[] = {7, static_cast<unsigned char>(i == 2 ? 2 : 1), static_cast<unsigned char>(i)};
        abc.insert(abc.end(), name, name + sizeof(name));
    }
    const unsigned char script[] = {
        0x1d, 2, 1, 3, 0x1d, 2, 1, 4, 0x1d, 2, 1, 5, 0x1d, 2, 1, 6, 0x1d, 2, 1, 0,
        2, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 2, 12, 0, 1, 18, 0, 13, 0, 2, 0, 0, 2
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char shrink[] = {0x60, 13, 0x24, 0, 0x61, 9, 0x24, 13, 0x48};
    body(abc, 0, 9, 4, 0, 1, code, count);
    body(abc, 1, 2, 1, 1, 1, shrink, sizeof(shrink));
    return movie(abc, 0, false, 10);
}


/* EN: Verify that all entries, including any valueOf callback, use the requested mode.
 * RU: Проверить исполнение всех входов, включая valueOf, в запрошенном режиме. */
bool entered(FVM_Context *context, FVM_ExecutionMode mode, unsigned long entries)
{
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    return fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        stats.native_entries == (native ? entries + context->execution_mode.abc_register_regions : 0U) &&
        stats.interpreter_entries == (native ? 0U : entries);
}


/* [GC:] EN: Collect the context after the frame and check that the removed
 * object, counted string and source cycle are still reachable from root.
 * RU: Собрать мусор после кадра и проверить достижимость удалённых объекта
 * и строки, а также цикла исходного Vector из root. */
bool retained(FVM_Context *context, FVM_Object *root)
{
    if (fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    FVM_Object *domain = fvm_avm2_bound_domain(root->resource_result.object);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != 3)
    {
        return false;
    }
    const FVM_Value &source = plan->entries[0].state.values[2];
    const fvm_avm2::VectorValue *changed = fvm_avm2::vector_value(context, source);
    const fvm_avm2::VectorValue *removed = fvm_avm2::vector_value(context, plan->entries[0].state.values[1]);
    FVM_Value payload;
    return changed && changed->type == fvm_avm2::VectorAnyType && changed->elements.size() == 2 &&
        changed->elements[0].type == FVM_VALUE_OBJECT && changed->elements[0].object == source.object &&
        changed->elements[1].type == FVM_VALUE_UNDEFINED && removed && removed->type == changed->type &&
        !removed->fixed && removed->elements.size() == 2 && removed->elements[0].type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, removed->elements[0].object, "payload", &payload) == FVM_OK &&
        payload.type == FVM_VALUE_NUMBER && payload.number == 77 && removed->elements[1].type == FVM_VALUE_STRING &&
        fvm_value_string_size(&removed->elements[1]) == 4 && !std::memcmp(removed->elements[1].string, "kept", 4);
}


/* EN: Compare independent traces from all five specializations, including
 * legacy fixed resize and negative deleteCount, in a fresh context for mode.
 * RU: Сверить вывод всех пяти специализаций, включая изменение fixed Vector
 * и отрицательный deleteCount, в новом контексте режима mode. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0xd0, 0x30, 0x60, 14, 0x42, 0, 0xd5,
        0xd1, 0x24, 1, 0x24, 2, 0x24, 3, 0x24, 4, 0x24, 5, 0x4f, 7, 5,
        0xd1, 0x26, 0x61, 8, /* fixed = true. */
        0xd1, 0x66, 10, 0xd7,
        0x5d, 1, 0xd3, 0x66, 9, 0x4f, 1, 1, /* bound splice.length. */
        0xd1, 0x24, 0xfc, 0x24, 0xff, 0x2c, 17, 0x24, 9, 0x24, 2, 0xa3, 0x46, 10, 4, 0xd6,
        0x5d, 1, 0xd2, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0xb2, 14, 0x4f, 1, 1,
        0x5d, 1, 0xd2, 0x66, 8, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x66, 8, 0x4f, 1, 1,
        0xd3, 0x20, 0x28, 0x28, 0x24, 8, 0x24, 9, 0x41, 4, 0xd6, /* bound(NaN, NaN, 8, 9). */
        0x5d, 1, 0xd2, 0x66, 9, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 0xfd, 0x24, 2, 0xa3, 0x24, 80, 0x46, 10, 2, 0x70, 0x4f, 1, 1,
        0xd1, 0x24, 0x80, 0x24, 0x81, 0x24, 10, 0x4f, 10, 3,
        0xd1, 0x24, 127, 0x24, 0, 0x24, 11, 0x4f, 10, 3,
        0x5d, 1, 0xd1, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 2, 0x24, 2, 0x24, 12, 0x24, 13, 0x46, 10, 4, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 0, 0x24, 127, 0x46, 10, 2, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x66, 9, 0x4f, 1, 1,
        0x60, 15, 0x42, 0, 0xd5,
        0xd1, 0x24, 0, 0x24, 0, 0x24, 0xff, 0x4f, 10, 3,
        0x5d, 1, 0xd1, 0x66, 11, 0x4f, 1, 1,
        0x60, 16, 0x42, 0, 0xd5,
        0xd1, 0x24, 0, 0x24, 0, 0x24, 3, 0x24, 2, 0xa3, 0x4f, 10, 3,
        0x5d, 1, 0xd1, 0x66, 11, 0x4f, 1, 1,
        0x60, 17, 0x42, 0, 0xd5,
        0xd1, 0x24, 0, 0x24, 0, 0x21, 0x4f, 10, 3,
        0x5d, 1, 0xd1, 0x66, 11, 0x20, 0xac, 0x4f, 1, 1,
        0x5d, 13, 0x60, 18, 0x42, 0, 0x68, 13, 0x60, 13, 0xd5,
        0xd1, 0x24, 0, 0x24, 0, 0x2c, 16, 0x24, 77, 0x55, 1, 0x2c, 15, 0xd1, 0x21, 0x4f, 10, 6,
        0x5d, 12, 0xd1, 0x24, 0, 0x24, 2, 0x46, 10, 2, 0x68, 12, 0x47
    };
    const char *expected[] = {
        "2", "2,3,4", "true", "false", "1,7,4,5", "true", "0", "8,9,1,7,4,5",
        "4,5", "10,8,9,1,7,11", "9,1", "10,8,12,13,7,11", "0", "4294967295", "1.5", "true"
    };
    FVM_Context *context = 0;
    Trace trace;
    const Bytes swf = image(code, sizeof(code));
    FVM_Result status = FVM_ERROR;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == FVM_OK && entered(context, mode, 1) &&
        trace.lines.size() == sizeof(expected) / sizeof(*expected) && retained(context, trace.root);
    for (size_t i = 0; ok && i < trace.lines.size(); ++i)
    {
        ok = trace.lines[i] == expected[i];
    }
    if (!ok)
    {
        std::fprintf(stderr, "Vector.splice mode %d status %d\n", mode, status);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Execute code of size bytes and check the error ID and method entry
 * count for this mode, including any reentrant coercion.
 * RU: Выполнить size байтов code и проверить код ошибки и число входов
 * в методы в режиме mode с учётом повторного входа при приведении. */
bool fault(FVM_Runtime *runtime, FVM_ExecutionMode mode, const unsigned char *code, size_t size,
           int expected, unsigned long entries)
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
        id.type == FVM_VALUE_NUMBER && id.number == expected && entered(context, mode, entries);
    if (!ok)
    {
        std::fprintf(stderr, "Vector.splice expected %d, status %d, mode %d\n", expected, status, mode);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Under the same budget, removing the last item repeatedly must fit
 * while moving a long tail from the front must exhaust the work allowance.
 * RU: При одном бюджете удаление с конца должно завершиться, а сдвиги
 * длинного хвоста при удалении с начала должны исчерпать лимит работы. */
bool budget(FVM_Runtime *runtime, FVM_ExecutionMode mode, bool front)
{
    const unsigned char start[] = {0xd0, 0x30, 0x60, 14, 0x25, 0x80, 0x40, 0x42, 1, 0xd5};
    Bytes code(start, start + sizeof(start));
    for (size_t i = 0; i < 20; ++i)
    {
        const unsigned char remove[] = {
            0xd1, 0x24, static_cast<unsigned char>(front ? 0 : 0xff), 0x24, 1, 0x4f, 10, 2
        };
        code.insert(code.end(), remove, remove + sizeof(remove));
    }
    code.push_back(0x47);
    FVM_Context *context = 0;
    Trace trace;
    const Bytes swf = image(&code[0], code.size());
    const bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(swf, trace, context) == (front ? FVM_ERROR : FVM_OK) && entered(context, mode, 1);
    if (!ok)
    {
        std::fprintf(stderr, "Vector.splice budget front=%d mode=%d\n", front, mode);
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Check both required arguments, a non-callable valueOf and a callback
 * that removes its own insertion slot before returning to the native method.
 * RU: Проверить обязательные аргументы, невызываемый valueOf и замыкание,
 * удаляющее собственную ячейку вставки до возврата в нативный метод. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char noargs[] = {0xd0, 0x30, 0x60, 14, 0x42, 0, 0x4f, 10, 0, 0x47};
    const unsigned char one[] = {0xd0, 0x30, 0x60, 14, 0x42, 0, 0x24, 1, 0x4f, 10, 1, 0x47};
    const unsigned char invalid[] = {
        0xd0, 0x30, 0x60, 14, 0x42, 0, 0x24, 0, 0x24, 0,
        0x2c, 18, 0x24, 1, 0x55, 1, 0x4f, 10, 3, 0x47
    };
    const unsigned char shrink[] = {
        0xd0, 0x30, 0x5d, 13, 0x60, 14, 0x42, 0, 0x68, 13, 0x60, 13,
        0x24, 0, 0x24, 0, 0x2c, 18, 0x40, 1, 0x55, 1, 0x4f, 10, 3, 0x47
    };
    return playback(runtime, mode) && fault(runtime, mode, noargs, sizeof(noargs), 1063, 1) &&
        fault(runtime, mode, one, sizeof(one), 1063, 1) && fault(runtime, mode, invalid, sizeof(invalid), 1006, 1) &&
        fault(runtime, mode, shrink, sizeof(shrink), 1125, 2) &&
        budget(runtime, mode, false) && budget(runtime, mode, true);
}
}


/* EN: Check all cases using a shared runtime and fresh contexts in both modes.
 * RU: Проверить все случаи с общей средой и новыми контекстами в обоих режимах. */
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
        std::printf("PASS SWF 10 Vector.splice, 16 traces, GC, 4 errors and work limits per mode%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
