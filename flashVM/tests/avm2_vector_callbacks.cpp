/* Copyright (c) 2026 bhgv
 * EN: Run Vector visitors and typed transforms via SWF 10 closures, including native JIT.
 * RU: Выполнить обход и типизированные преобразования Vector через замыкания SWF 10, включая JIT.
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


/* EN: Assemble an initializer, a three-argument closure and a typed root for GC checks.
 * RU: Собрать инициализатор, замыкание с тремя аргументами и типизированный корень для проверки GC. */
Bytes image(const unsigned char *tail, size_t count, const unsigned char *callback, size_t size,
            bool wildcard = false)
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Vector", "int", "push", "length", "fixed", "map", "filter",
        "some", "every", "forEach", "offset", "1", "saved", "__AS3__.vec", "http://adobe.com/AS3/2006/builtin"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {4, 0x16, 0, 0x16, 15, 0x08, 16, 0, 18};
    abc.insert(abc.end(), spaces, spaces + sizeof(spaces));
    for (unsigned int i = 1; i <= 14; ++i)
    {
        const unsigned char qname[] = {7, static_cast<unsigned char>(i == 2 ? 2 : 1), static_cast<unsigned char>(i)};
        abc.insert(abc.end(), qname, qname + sizeof(qname));
    }
    const unsigned char script[] = {
        0x1d, 2, 1, 3, 0x1d, 2, 1, 0, 7, 3, 7, /* 15: int, 16: *, 17: AS3::map. */
        2, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, /* Two signatures. */
        0, 0, 1, 0, 1, 14, 0, 1, 16, 0, 2 /* One script with saved:Vector.<*>. */
    };
    abc.insert(abc.end(), script, script + sizeof(script));
    const unsigned char prefix[] = {
        0xd0, 0x30, 0x60, static_cast<unsigned char>(wildcard ? 16 : 15), 0x42, 0, 0xd5,
        0xd1, 0x24, 2, 0x24, 4, 0x24, 6, 0x4f, 4, 3, /* v = [2, 4, 6]. */
        0x40, 1, 0xd6 /* f = newfunction 1. */
    };
    Bytes code(prefix, prefix + sizeof(prefix));
    code.insert(code.end(), tail, tail + count);
    code.push_back(0x47);
    body(abc, 0, 8, 4, 0, 1, &code[0], code.size());
    body(abc, 1, 6, 4, 1, 1, callback, size);
    return movie(abc, 0, false, 10);
}


/* [GC:] EN: Read mapped objects from the only remaining edge after full collection.
 * RU: Прочитать объекты map из единственной оставшейся ссылки после полной сборки. */
bool retained(FVM_Context *context, FVM_Object *root)
{
    if (fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    FVM_Object *domain = fvm_avm2_bound_domain(root->resource_result.object);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(domain);
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != 2)
    {
        return false;
    }
    const fvm_avm2::VectorValue *copy = fvm_avm2::vector_value(context, plan->entries[0].state.values[1]);
    if (!copy || copy->type != fvm_avm2::VectorAnyType || copy->fixed || copy->elements.size() != 3)
    {
        return false;
    }
    for (size_t i = 0; i < copy->elements.size(); ++i)
    {
        FVM_Value field;
        if (copy->elements[i].type != FVM_VALUE_OBJECT ||
            fvm_object_get(context, copy->elements[i].object, "offset", &field) != FVM_OK ||
            field.type != FVM_VALUE_NUMBER || field.number != 2 * (i + 1))
        {
            return false;
        }
    }
    return true;
}


/* EN: Verify exact branch counts, traces, exception IDs and engine selection without fallback.
 * RU: Проверить точное число вызовов, строки, коды исключений и выбор движка без fallback. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const char *name, const Bytes &swf,
            unsigned int entries, const char *const *lines = 0, size_t count = 0,
            int error = 0, bool collect = false)
{
    FVM_Context *context = 0;
    Trace trace;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    FVM_Result status = FVM_ERROR;
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const FVM_Result expected = !entries ? FVM_ERROR : error ? FVM_EXCEPTION : FVM_OK;
    bool ok = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        (status = first_frame(swf, trace, context)) == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK && !stats.fallbacks &&
        !(native ? stats.interpreter_entries : stats.native_entries) && trace.lines.size() == count;
    if (ok)
    {
        /* EN: A straight-line register region inside a callback is not another visitor call.
         * RU: Прямой регистровый участок внутри обработчика не добавляет вызовов обхода. */
        const unsigned long actual = native ? stats.native_entries - context->execution_mode.abc_register_regions :
            stats.interpreter_entries;
        ok = entries ? actual == entries : actual > 1 && actual < 2048;
    }
    for (size_t i = 0; ok && i < count; ++i)
    {
        ok = trace.lines[i] == lines[i];
    }
    if (ok && error)
    {
        FVM_Value exception, id;
        ok = fvm_exception_get(context, &exception) == FVM_OK;
        if (ok && error < 0)
        {
            ok = exception.type == FVM_VALUE_NUMBER && exception.number == -error;
        }
        else if (ok)
        {
            ok = exception.type == FVM_VALUE_OBJECT &&
                fvm_object_get(context, exception.object, "errorID", &id) == FVM_OK &&
                id.type == FVM_VALUE_NUMBER && id.number == error;
        }
    }
    if (ok && collect)
    {
        ok = retained(context, trace.root);
    }
    if (!ok)
    {
        std::fprintf(stderr, "Vector %s mode %d status %d, %lu traces\n",
            name, mode, status, static_cast<unsigned long>(trace.lines.size()));
        for (size_t i = 0; i < trace.lines.size(); ++i)
        {
            std::fprintf(stderr, "%lu: %s\n", static_cast<unsigned long>(i), trace.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return ok;
}


/* EN: Exercise public versus AS3-qualified map, thisObject, conversion, live reads and early exit.
 * RU: Проверить публичный и AS3-вызов map, thisObject, приведение, актуальные данные и ранний выход. */
bool visits(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char mapping[] = {
        0xd1, 0x26, 0x61, 6, /* fixed = true. */
        0xd1, 0xd2, 0x2c, 12, 0x24, 10, 0x55, 1, 0x46, 7, 2, 0xd7,
        0x5d, 1, 0xd3, 0x70, 0xd3, 0x66, 6, 0xd3, 0xb2, 15, 0x4f, 1, 3,
        0x5d, 1, 0xd1, 0xd2, 0x2c, 12, 0x24, 10, 0x55, 1, 0x46, 17, 2, 0x4f, 1, 1
    };
    const unsigned char add[] = {
        0xd1, 0xd2, 0xa0, 0xd0, 0x66, 12, 0xa0, 0x24, 1, 0x24, 2, 0xa3, 0xa0, 0x48
    }; /* value + index + this.offset + 0.5. */
    const char *mapped[] = {"12,15,18 false true", "undefined"};
    const unsigned char filtering[] = {
        0x5d, 1, 0xd1, 0xd2, 0x46, 8, 1, 0x70, 0xd1, 0x70, 0x4f, 1, 2
    };
    const unsigned char change[] = {
        0xd3, 0x24, 7, 0x61, 13, 0xd3, 0x24, 8, 0x4f, 4, 1, 0x26, 0x48
    }; /* Edit the next value, grow the source, retain the original limit. */
    const char *filtered[] = {"2,7,6 2,7,6,8,8,8"};
    const unsigned char predicates[] = {
        0x5d, 1, 0xd1, 0xd2, 0x46, 9, 1, 0xd1, 0xd2, 0x46, 10, 1,
        0xd1, 0xd2, 0x46, 8, 1, 0x70, 0x4f, 1, 3
    };
    const unsigned char equal[] = {0xd1, 0x24, 4, 0xac, 0x48};
    const char *found[] = {"true false 4"};
    const unsigned char truthy[] = {0x24, 1, 0x48};
    const char *strict[] = {"false false "};
    const unsigned char each[] = {0x5d, 1, 0xd1, 0x66, 11, 0x20, 0xd2, 0x41, 1, 0x4f, 1, 1};
    const unsigned char print[] = {0x5d, 1, 0xd1, 0xd2, 0xd3, 0x66, 5, 0x4f, 1, 3, 0x47};
    const char *printed[] = {"2 0 3", "4 1 3", "6 2 3", "undefined"};
    const unsigned char absent[] = {
        0x5d, 1, 0xd1, 0x20, 0x46, 7, 1, 0x70, 0xd1, 0x20, 0x46, 8, 1, 0x66, 5,
        0xd1, 0x20, 0x46, 9, 1, 0xd1, 0x21, 0x46, 10, 1, 0xd1, 0x20, 0x46, 11, 1, 0x4f, 1, 5
    };
    const char *defaults[] = {"0,0,0 0 false true undefined"};
    const unsigned char store[] = {0x5d, 14, 0xd1, 0xd2, 0x46, 7, 1, 0x68, 14};
    const unsigned char wrap[] = {0x2c, 12, 0xd1, 0x55, 1, 0x48};
    return verify(runtime, mode, "map", image(mapping, sizeof(mapping), add, sizeof(add)), 7, mapped, 2) &&
        verify(runtime, mode, "filter", image(filtering, sizeof(filtering), change, sizeof(change)), 4, filtered, 1) &&
        verify(runtime, mode, "predicates", image(predicates, sizeof(predicates), equal, sizeof(equal)), 7, found, 1) &&
        verify(runtime, mode, "strict", image(predicates, sizeof(predicates), truthy, sizeof(truthy)), 8, strict, 1) &&
        verify(runtime, mode, "forEach", image(each, sizeof(each), print, sizeof(print)), 4, printed, 4) &&
        verify(runtime, mode, "null", image(absent, sizeof(absent), equal, sizeof(equal)), 1, defaults, 1) &&
        verify(runtime, mode, "objects", image(store, sizeof(store), wrap, sizeof(wrap), true), 4, 0, 0, 0, true);
}


/* EN: Fail on invalid callbacks, lost indices, thrown values and exhausted shared work.
 * RU: Проверить ошибки обработчика, исчезнувшего индекса, throw и исчерпания общего бюджета. */
bool faults(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char missing[] = {0xd1, 0x4f, 9, 0};
    const unsigned char wrong[] = {0xd1, 0x24, 1, 0x4f, 7, 1};
    const unsigned char bound[] = {0xd1, 0xd1, 0x66, 4, 0x55, 0, 0x4f, 11, 2};
    const unsigned char visit[] = {0xd1, 0xd2, 0x4f, 8, 1};
    const unsigned char shrink[] = {0xd3, 0x24, 0, 0x61, 5, 0x26, 0x48};
    const unsigned char raise[] = {0x24, 77, 0x03};
    const unsigned char large[] = {0xd1, 0x25, 0x80, 0x10, 0x61, 5, 0xd1, 0xd2, 0x4f, 11, 1};
    const unsigned char accept[] = {0x26, 0x48};
    return verify(runtime, mode, "arity", image(missing, sizeof(missing), accept, sizeof(accept)), 1, 0, 0, 1063) &&
        verify(runtime, mode, "type", image(wrong, sizeof(wrong), accept, sizeof(accept)), 1, 0, 0, 1034) &&
        verify(runtime, mode, "bound", image(bound, sizeof(bound), accept, sizeof(accept)), 1, 0, 0, 1510) &&
        verify(runtime, mode, "shrink", image(visit, sizeof(visit), shrink, sizeof(shrink)), 2, 0, 0, 1125) &&
        verify(runtime, mode, "throw", image(visit, sizeof(visit), raise, sizeof(raise)), 2, 0, 0, -77) &&
        verify(runtime, mode, "budget", image(large, sizeof(large), accept, sizeof(accept)), 0);
}
}


/* EN: Check both execution policies. / RU: Проверить оба режима исполнения. */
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
    const bool ok = visits(runtime, FVM_EXECUTION_INTERPRETER) && faults(runtime, FVM_EXECUTION_INTERPRETER) &&
        visits(runtime, FVM_EXECUTION_JIT) && faults(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("PASS SWF 10 Vector callbacks, 13 movies/mode, namespace, GC, budget%s\n",
            fvm_jit_available() ? ", native JIT" : ", interpreter");
    }
    return ok ? 0 : 1;
}
