/* Copyright (c) 2026 bhgv
 * EN: Sort a fixed Vector through public and AS3-qualified calls in SWF 10.
 * RU: Сортировать фиксированный Vector через публичные и AS3-вызовы в SWF 10.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>

namespace
{
using namespace avm2_test;


/* EN: Assemble a fixed [10, 2, 2] and an ABC comparator. The caller supplies
 * tail instructions and the comparison body. The returned SWF owns both.
 * RU: Собрать фиксированный [10, 2, 2] и компаратор ABC. Вызывающий задаёт
 * продолжение и тело сравнения, возвращаемый SWF содержит оба фрагмента. */
Bytes fixture(const unsigned char *tail, size_t count, const unsigned char *callback, size_t size)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Vector", "int", "sort", "fixed", "join", "length",
        "__AS3__.vec", "http://adobe.com/AS3/2006/builtin"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char declarations[] = {
        4, 0x16, 0, 0x16, 8, 0x08, 9, 0, 10,
        7, 1, 1, 7, 2, 2, 7, 1, 3, 7, 1, 4, 7, 1, 5, 7, 1, 6, 7, 1, 7,
        0x1d, 2, 1, 3, 7, 3, 4, /* 8: Vector.<int>, 9: AS3::sort. */
        2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 2
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char prefix[] = {
        0xd0, 0x30, 0x5d, 8, 0x24, 10, 0x24, 2, 0x24, 2, 0x56, 3, 0x46, 8, 1, 0xd5,
        0xd1, 0x26, 0x61, 5
    };
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), tail, tail + count);
    code.push_back(0x47);
    body(abc, 0, 6, 2, 0, 1, &code[0], code.size());
    body(abc, 1, 3, 3, 1, 1, callback, size);
    return movie(abc, 0, false, 10);
}


/* EN: Verify exact results or the thrown error in a fresh context. Require every
 * comparator invocation to enter the selected engine without falling back.
 * RU: Проверить результаты или исключение в новом контексте. Все вызовы
 * компаратора должны входить в выбранный движок без перехода на запасной путь. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &swf, int error,
            const char *const *expected, size_t count, bool compare)
{
    Trace trace;
    FVM_Context *context = 0;
    FVM_Result status = FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == (error ? FVM_EXCEPTION : FVM_OK) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        trace.lines.size() == count;
    if (ok)
    {
        const bool jit = mode == FVM_EXECUTION_JIT && fvm_jit_available();
        const unsigned long entries = jit ? stats.native_entries : stats.interpreter_entries;
        /* EN: A JIT frame may enter several emitted regions (for example
         * a fused Vector call); native_entries counts code entries, not methods.
         * RU: Кадр JIT может входить в несколько областей машинного кода
         * (например, объединённый вызов Vector); native_entries не число методов. */
        const bool enough_entries = compare ? entries > 1 : jit ? entries >= 1 : entries == 1;
        ok = (jit ? !stats.interpreter_entries : !stats.native_entries) && enough_entries;
    }
    if (ok && error)
    {
        FVM_Value thrown, id;
        ok = fvm_exception_get(context, &thrown) == FVM_OK;
        if (ok && thrown.type == FVM_VALUE_OBJECT)
        {
            ok = fvm_object_get(context, thrown.object, "errorID", &id) == FVM_OK &&
                id.type == FVM_VALUE_NUMBER && id.number == error;
        }
        else
        {
            ok = ok && thrown.type == FVM_VALUE_NUMBER && thrown.number == error;
        }
    }
    for (size_t i = 0; ok && i < count; ++i)
    {
        ok = trace.lines[i] == expected[i];
    }
    if (ok && !error)
    {
        ok = fvm_gc_collect(context, 0) == FVM_OK;
    }
    if (!ok)
    {
        std::fprintf(stderr, "Vector sort mode %d status %d expected error %d\n", mode, status, error);
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Check flags, qualified return values, comparator order and errors.
 * RU: Проверить флаги, результат квалифицированного вызова, порядок и ошибки. */
bool suite(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char flags[] = {
        0x5d, 1, 0xd1, 0x66, 4, 0x66, 7, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 24, 0x46, 4, 1, 0x46, 6, 0, 0x4f, 1, 1, /* NUMERIC | RETURNINDEXEDARRAY. */
        0x5d, 1, 0xd1, 0x24, 20, 0x46, 4, 1, 0x4f, 1, 1, /* UNIQUESORT detects duplicates. */
        0x5d, 1, 0xd1, 0x24, 24, 0x46, 9, 1, 0xd1, 0xac, 0x4f, 1, 1, /* AS3::sort returns this. */
        0x5d, 1, 0xd1, 0x46, 6, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 16, 0x46, 4, 1, 0xd1, 0xac, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x46, 6, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 18, 0x46, 4, 1, 0x46, 6, 0, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x24, 0, 0x46, 4, 1, 0x46, 6, 0, 0x4f, 1, 1, /* Lexical order. */
        0x5d, 1, 0xd1, 0x66, 5, 0x4f, 1, 1
    };
    const char *expected[] = {"1", "1,2,0", "0", "true", "10,2,2", "true", "2,2,10", "10,2,2", "10,2,2", "true"};
    const unsigned char invoke[] = {0x5d, 1, 0xd1, 0x40, 1, 0x46, 4, 1, 0x46, 6, 0, 0x4f, 1, 1};
    const unsigned char ascending[] = {0xd1, 0xd2, 0xa1, 0x48};
    const unsigned char fractional[] = {0xd1, 0xd2, 0xa1, 0x24, 16, 0xa3, 0x48};
    const unsigned char fail[] = {0x24, 77, 0x03};
    const unsigned char arity[] = {0xd1, 0x4f, 4, 0};
    const unsigned char bad[] = {0xd1, 0x26, 0x4f, 4, 1};
    const char *sorted[] = {"2,2,10"};
    const char *unchanged[] = {"10,2,2"};
    return verify(runtime, mode, fixture(flags, sizeof(flags), ascending, sizeof(ascending)),
                  0, expected, sizeof(expected) / sizeof(*expected), false) &&
        verify(runtime, mode, fixture(invoke, sizeof(invoke), ascending, sizeof(ascending)), 0, sorted, 1, true) &&
        verify(runtime, mode, fixture(invoke, sizeof(invoke), fractional, sizeof(fractional)), 0, unchanged, 1, true) &&
        verify(runtime, mode, fixture(invoke, sizeof(invoke), fail, sizeof(fail)), 77, 0, 0, true) &&
        verify(runtime, mode, fixture(arity, sizeof(arity), ascending, sizeof(ascending)), 1063, 0, 0, false) &&
        verify(runtime, mode, fixture(bad, sizeof(bad), ascending, sizeof(ascending)), 1034, 0, 0, false);
}
}


/* EN: Run the sort fixtures with independent contexts in both execution modes.
 * RU: Выполнить тесты сортировки с разными контекстами в обоих режимах. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool ok = suite(runtime, FVM_EXECUTION_INTERPRETER) && suite(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS Vector sort flags, AS3 namespace, comparator, faults%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
