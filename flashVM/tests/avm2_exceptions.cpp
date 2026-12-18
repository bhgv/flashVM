/* Copyright (c) 2026 bhgv
 * EN: Play Flex exception handlers and reject invalid ABC control flow before publication.
 * RU: Выполнить обработчики Flex и отклонить неверные переходы ABC до публикации.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/core/exception_internal.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Read an original Flex image.
 * RU: Прочитать исходный образ, собранный Flex. */
Bytes read_swf(const char *path)
{
    std::ifstream file(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}


/* EN: Raise the same native resource fault used by a host operation.
 * RU: Бросить такое же исключение ресурса, как при нативной операции. */
FVM_Result trace_fault(FVM_Context *context, FVM_Object *self, unsigned int argc, const FVM_Value *argv,
                       FVM_Value *out, void *data)
{
    const char request[] = "native exception";
    if (argc == 1 && argv[0].type == FVM_VALUE_STRING && fvm_value_string_size(argv) == sizeof(request) - 1 &&
        std::memcmp(argv[0].string, request, sizeof(request) - 1) == 0)
    {
        fvm_resource_fault(context, FVM_RESOURCE_IO, 91, "trace", 0);
        return FVM_EXCEPTION;
    }
    return trace(context, self, argc, argv, out, data);
}


/* EN: Verify exact effects, the uncaught value, and native continuation entries.
 * RU: Проверить точный порядок эффектов, неперехваченное значение и входы в машинный код. */
bool playback(const Bytes &image, FVM_Context *context, FVM_ExecutionMode mode, unsigned long &calls)
{
    Trace output;
    output.image = &image;
    FVM_ExecutionStats before;
    before.struct_size = sizeof(before);
    if (fvm_execution_get_stats(context, &before) != FVM_OK || image.size() < 8 || image[3] != 9 || fvm_execution_set_mode(context, mode, 0) != FVM_OK ||
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) != FVM_OK || fvm_gc_mode(context, FVM_GC_FULL) != FVM_OK)
    {
        return false;
    }
    const FVM_Result loaded = fvm_load_memory(context, &image[0], image.size());
    if (loaded != FVM_OK || fvm_standard_install(context) != FVM_OK ||
        fvm_swf_root(context, &output.root) != FVM_OK ||
        fvm_avm1_set_trace_rooted(context, trace_fault, &output, 0) != FVM_OK)
    {
        std::fprintf(stderr, "Cannot load original SWF 9 in mode %d (%d)\n", mode, loaded);
        return false;
    }
    const FVM_Result result = fvm_movieclip_advance(context, output.root, 1);
    const char *const expected[] = {
        "nested 11 30 29 TMFZTSFAZTFIZ",
        "switch -5 10 20 20 30 40 -5",
        "cleanup 50 50 true 42",
        "error Error broken 41 Error: broken",
        "empty error true true Empty 0",
        "native ResourceException resource.io: File input or output failed. 1008 1008 trace",
        "before escape",
        "escape pending",
        "escape cleanup"
    };
    const size_t count = sizeof(expected) / sizeof(expected[0]);
    if (result != FVM_EXCEPTION || output.lines != std::vector<std::string>(expected, expected + count))
    {
        std::fprintf(stderr, "Unexpected completion or trace in mode %d (%d)\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "  %s\n", output.lines[i].c_str());
        }
        return false;
    }
    FVM_Value pending;
    if (fvm_exception_get(context, &pending) != FVM_OK || pending.type != FVM_VALUE_STRING ||
        std::string(pending.string, fvm_value_string_size(&pending)) != "escape" ||
        fvm_exception_clear(context) != FVM_OK || fvm_exception_get(context, &pending) != FVM_NOT_FOUND)
    {
        std::fputs("Wrong pending value after finally\n", stderr);
        return false;
    }

    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    if (fvm_execution_get_stats(context, &stats) != FVM_OK)
    {
        return false;
    }
    stats.compiled_bodies -= before.compiled_bodies;
    stats.native_entries -= before.native_entries;
    stats.interpreter_entries -= before.interpreter_entries;
    stats.fallbacks -= before.fallbacks;
    if (mode == FVM_EXECUTION_JIT && fvm_jit_available())
    {
        if (stats.native_entries > calls && stats.compiled_bodies &&
            !stats.interpreter_entries && !stats.fallbacks)
        {
            std::printf("%s: %lu native entries (%lu interpreter method calls)\n",
                        fvm_jit_backend_name(), stats.native_entries, calls);
            return true;
        }
    }
    else if (!stats.native_entries && stats.interpreter_entries)
    {
        calls = stats.interpreter_entries;
        return true;
    }
    std::fprintf(stderr, "Unexpected backend counters in mode %d (%lu native / %lu interpreted / %lu fallback)\n",
                 mode, stats.native_entries, stats.interpreter_entries, stats.fallbacks);
    return false;
}


/* EN: Wrap size bytes of code in an eager method with an optional five-field handler
 * and max_scope entries of local scope stack, local_count registers and max_stack operands.
 * RU: Собрать size байтов кода в немедленный метод с необязательным обработчиком
 * из пяти полей, стеком областей max_scope, local_count регистрами и стеком операндов max_stack. */
Bytes eager(const unsigned char *code, size_t size, const unsigned char *handler,
            unsigned int max_scope = 0, unsigned int local_count = 1, unsigned int max_stack = 2)
{
    const unsigned char header[] = {
        16, 0, 46, 0,      /* ABC 46.16. */
        1, 1, 1, 1, 1, 1, 1, /* Empty constant pools. */
        1, 0, 0, 0, 0,   /* One untyped method with no formal arguments. */
        0, 0,             /* No metadata or classes. */
        1, 0, 0,          /* One script initialized by method 0. */
        1                 /* One method body. */
    };
    Bytes abc(header, header + sizeof(header));
    body(abc, 0, max_stack, local_count, 0, max_scope, code, size);
    if (handler)
    {
        abc[abc.size() - 2] = 1;
        abc.insert(abc.end() - 1, handler, handler + 5);
    }
    return movie(abc, 0);
}


/* EN: Exercise pushscope in the context's current engine. Check the original
 * primitive value, the two TypeError IDs, and catch resumption.
 * RU: Проверить pushscope в текущем движке контекста. Сверить исходное
 * примитивное значение, два кода TypeError и продолжение из обработчика. */
bool scope_values(FVM_Context *context)
{
    const unsigned char number[] = {
        0x24, 7, 0x30, 0x65, 0, 0x24, 7, 0x19, 2, 0, 0,
        0x20, 0x03, 0x1d, 0x47
    }; /* Compare getscopeobject 0 with 7. Throw if the value changed. */
    const Bytes primitive = eager(number, sizeof(number), 0, 1);
    Trace output;
    const FVM_Result primitive_result = first_frame(primitive, output, context);
    if (primitive_result != FVM_OK)
    {
        std::fprintf(stderr, "pushscope did not preserve the primitive (%d)\n", primitive_result);
        return false;
    }
    const unsigned char nullish[] = {0x20, 0x21}; /* pushnull and pushundefined. */
    const int expected_ids[] = {1009, 1010};
    for (size_t i = 0; i < sizeof(nullish) / sizeof(nullish[0]); ++i)
    {
        const unsigned char code[] = {nullish[i], 0x30, 0x1d, 0x47};
        const Bytes uncaught = eager(code, sizeof(code), 0, 1);
        const FVM_Result result = first_frame(uncaught, output, context);
        FVM_Value error, kind, id;
        if (result != FVM_EXCEPTION || fvm_exception_get(context, &error) != FVM_OK ||
            error.type != FVM_VALUE_OBJECT || fvm_object_get(context, error.object, "name", &kind) != FVM_OK ||
            kind.type != FVM_VALUE_STRING || std::string(kind.string, fvm_value_string_size(&kind)) != "TypeError" ||
            fvm_object_get(context, error.object, "errorID", &id) != FVM_OK ||
            id.type != FVM_VALUE_NUMBER || id.number != expected_ids[i] || fvm_exception_clear(context) != FVM_OK)
        {
            std::fprintf(stderr, "pushscope did not raise TypeError #%d (%d)\n", expected_ids[i], result);
            return false;
        }
        const unsigned char caught_code[] = {nullish[i], 0x30, 0x1d, 0x47, 0x29, 0x24, 42, 0x03};
        const unsigned char handler[] = {1, 2, 4, 0, 0};
        const Bytes caught = eager(caught_code, sizeof(caught_code), handler, 1);
        if (first_frame(caught, output, context) != FVM_EXCEPTION ||
            fvm_exception_get(context, &error) != FVM_OK || error.type != FVM_VALUE_NUMBER ||
            error.number != 42 || fvm_exception_clear(context) != FVM_OK)
        {
            std::fprintf(stderr, "pushscope did not enter the catch handler for #%d\n", expected_ids[i]);
            return false;
        }
    }
    return true;
}


/* EN: Verify rejected records leave the active root in place.
 * RU: Проверить сохранение активного корня при отклонении записей. */
bool rejected(FVM_Context *context, const Bytes &image, const char *description, FVM_Object *root)
{
    FVM_Object *same = 0;
    const FVM_Result result = fvm_load_memory(context, &image[0], image.size());
    if (result != FVM_INVALID_ARGUMENT || fvm_swf_root(context, &same) != FVM_OK || same != root)
    {
        std::fprintf(stderr, "Invalid ABC (%s) was not rejected cleanly (%d)\n", description, result);
        return false;
    }
    return true;
}


/* EN: Check both name positions of a literal and a name recovered from an exception local.
 * RU: Проверить обе позиции имён литерала и имя из локальной переменной в обработчике. */
bool literal_names(FVM_Context *context)
{
    const unsigned char good[] = {0x24, 1, 0x70, 0x24, 9, 0x24, 2, 0x70, 0x24, 8, 0x55, 2, 0x29, 0x47};
    Trace output;
    if (first_frame(eager(good, sizeof(good), 0, 0, 1, 4), output, context) != FVM_OK)
    {
        std::fputs("Object literal rejected converted string names\n", stderr);
        return false;
    }
    const unsigned char first_number[] = {0x24, 1, 0x24, 9, 0x24, 2, 0x70, 0x24, 8, 0x55, 2, 0x29, 0x47};
    const unsigned char last_number[] = {0x24, 1, 0x70, 0x24, 9, 0x24, 2, 0x24, 8, 0x55, 2, 0x29, 0x47};
    const unsigned char handler_name[] = {
        0x26, 0xd5, 0x20, 0x03, 0x29, 0xd1, 0x24, 9, 0x55, 1, 0x29, 0x47
    }; /* Keep a Boolean in local 1 across throw. */
    const unsigned char handler[] = {2, 4, 4, 0, 0};
    return rejected(context, eager(first_number, sizeof(first_number), 0, 0, 1, 4),
                    "first newobject name is int", output.root) &&
        rejected(context, eager(last_number, sizeof(last_number), 0, 0, 1, 4),
                 "last newobject name is int", output.root) &&
        rejected(context, eager(handler_name, sizeof(handler_name), handler, 0, 2),
                 "newobject name is a Boolean local at catch entry", output.root);
}


/* EN: Run both return opcodes with declared result types and compare their trace.
 * RU: Выполнить обе инструкции возврата с объявленными типами результата и сверить трассу. */
bool typed_returns(FVM_Context *context)
{
    const unsigned char header[] = {16, 0, 46, 0, 1, 1, 1, 8};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "int", "uint", "Number", "Boolean", "String", "void"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char pools[] = {2, 0x16, 0, 1, 8}; /* One public namespace, seven qualified names. */
    abc.insert(abc.end(), pools, pools + sizeof(pools));
    for (unsigned char i = 1; i <= 7; ++i)
    {
        const unsigned char name[] = {0x07, 1, i};
        abc.insert(abc.end(), name, name + sizeof(name));
    }
    const unsigned char signatures[] = {
        8, 0, 0, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0,
        0, 5, 0, 0, 0, 6, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0,
        0, 0, 1, 0, 0, 8                       /* One script and eight bodies. */
    };
    abc.insert(abc.end(), signatures, signatures + sizeof(signatures));
    const unsigned char push_global[] = {0xd0, 0x30};
    Bytes init(push_global, push_global + sizeof(push_global));
    for (unsigned char i = 1; i <= 7; ++i)
    {
        const unsigned char call[] = {0x5d, 1, 0xd0, 0x44, i, 0, 0x4f, 1, 1};
        init.insert(init.end(), call, call + sizeof(call));
    }
    init.push_back(0x47);
    body(abc, 0, 2, 1, 0, 1, &init[0], init.size());
    const unsigned char implicit[] = {0x47};
    for (unsigned char i = 1; i <= 6; ++i)
    {
        body(abc, i, 0, 1, 0, 0, implicit, sizeof(implicit));
    }
    const unsigned char explicit_void[] = {0x24, 42, 0x48};
    body(abc, 7, 1, 1, 0, 0, explicit_void, sizeof(explicit_void));
    const Bytes swf = movie(abc, 0);
    Trace output;
    const FVM_Result result = first_frame(swf, output, context);
    const char *const expected[] = {"0", "0", "NaN", "false", "null", "undefined", "undefined"};
    if (result != FVM_OK || output.lines != std::vector<std::string>(expected, expected + 7))
    {
        std::fprintf(stderr, "Typed returns produced %d and %lu trace lines\n", result,
                     static_cast<unsigned long>(output.lines.size()));
        return false;
    }
    return true;
}


/* EN: Verify S24 backward dispatch and reject broken encodings and catch entry depths.
 * RU: Проверить обратный переход S24 и отклонить неверные кодировки и глубины входа. */
bool verifier(FVM_Context *context)
{
    const unsigned char backward[] = {0x10, 1, 0, 0, 0x47, 0x24, 0, 0x1b, 0xfd, 0xff, 0xff, 0, 0xfd, 0xff, 0xff};
    const Bytes valid = eager(backward, sizeof(backward), 0);
    Trace output;
    if (first_frame(valid, output, context) != FVM_OK)
    {
        std::fputs("Backward switch did not enter its target\n", stderr);
        return false;
    }
    const unsigned char skipped_try[] = {0x47, 0x02, 0x02}; /* Return before the protected nop and handler. */
    const unsigned char skipped_catch[] = {1, 2, 2, 0, 0};
    const Bytes dormant = eager(skipped_try, sizeof(skipped_try), skipped_catch);
    if (first_frame(dormant, output, context) != FVM_OK)
    {
        std::fputs("Dead protected range made its catch reachable\n", stderr);
        return false;
    }
    const Bytes empty_stack = eager(skipped_try, sizeof(skipped_try), skipped_catch, 0, 1, 0);
    if (first_frame(empty_stack, output, context) != FVM_OK)
    {
        std::fputs("Dead protected range required an operand slot\n", stderr);
        return false;
    }
    const unsigned char inert_try[] = {0x02, 0x47, 0x29, 0x47}; /* A nop and an unused catch. */
    const unsigned char inert_catch[] = {0, 1, 2, 0, 0};
    if (first_frame(eager(inert_try, sizeof(inert_try), inert_catch, 0, 1, 0), output, context) != FVM_OK)
    {
        std::fputs("An inert protected instruction required a catch operand slot\n", stderr);
        return false;
    }
    const unsigned char catch_selector[] = {
        0x26, 0xd5, 0x24, 0, 0xd5, 0x20, 0x03, 0x29, 0xd1,
        0x1b, 8, 0, 0, 0, 8, 0, 0, 0x47
    }; /* Assign an int before throw. The earlier Boolean value cannot enter the catch. */
    const unsigned char selector_catch[] = {2, 7, 7, 0, 0};
    if (first_frame(eager(catch_selector, sizeof(catch_selector), selector_catch, 0, 2, 1), output, context) != FVM_OK)
    {
        std::fputs("Catch verification included a local from an inert instruction\n", stderr);
        return false;
    }
    const unsigned char switches[] = {0x24, 0, 0x1b, 8, 0, 0, 0, 1, 0, 0, 0x47};
    const unsigned char caught[] = {0x24, 42, 0x03, 0x5a, 0, 0x29, 0x29, 0x47};
    const unsigned char bad_catch[] = {0x24, 42, 0x03, 0x5a, 1, 0x29, 0x29, 0x47};
    const unsigned char underflow[] = {0x24, 42, 0x03, 0x29, 0x29, 0x47};
    const unsigned char unnamed_catch_slot[] = {0x24, 42, 0x03, 0x5a, 0, 0x6c, 1, 0x29, 0x29, 0x47};
    const unsigned char filtered_catch_slot[] = {0x24, 42, 0x03, 0x78, 0x6c, 1, 0x29, 0x47};
    const unsigned char boolean_selector[] = {0x26, 0x1b, 8, 0, 0, 0, 8, 0, 0, 0x47};
    const unsigned char joined_selector[] = {
        0x26, 0x11, 5, 0, 0, 0x28, 0x10, 1, 0, 0, 0x21,
        0x1b, 8, 0, 0, 0, 8, 0, 0, 0x47
    }; /* The selector joins a Number and undefined at the same stack depth. */
    const unsigned char mixed_selector[] = {
        0x26, 0x11, 6, 0, 0, 0x24, 0, 0x10, 1, 0, 0, 0x26,
        0x1b, 8, 0, 0, 0, 8, 0, 0, 0x47
    }; /* One branch contributes an int and the other contributes a Boolean. */
    Bytes converted_selector(mixed_selector, mixed_selector + sizeof(mixed_selector));
    converted_selector.insert(converted_selector.begin() + 12, 0x73); /* Convert the joined value to int. */
    if (first_frame(eager(&converted_selector[0], converted_selector.size(), 0), output, context) != FVM_OK)
    {
        std::fputs("A converted selector failed after a mixed join\n", stderr);
        return false;
    }
    const unsigned char boolean_cursor[] = {0x20, 0x26, 0x1f, 0x29, 0x47};
    const unsigned char local_cursor[] = {0x26, 0xd5, 0x32, 0, 1, 0x29, 0x47};
    const unsigned char handler[] = {0, 3, 3, 0, 0};
    const unsigned char bad_from[] = {1, 3, 3, 0, 0};
    const unsigned char bad_to[] = {0, 4, 3, 0, 0};
    const unsigned char bad_target[] = {0, 3, 4, 0, 0};
    const unsigned char bad_type[] = {0, 3, 3, 1, 0};
    const unsigned char bad_name[] = {0, 3, 3, 0, 1};
    const unsigned char outside[] = {0x10, 1, 0, 0};
    return rejected(context, eager(outside, sizeof(outside), 0), "reachable jump past the end", output.root) &&
        rejected(context, eager(switches, 9, 0), "truncated switch", output.root) &&
        rejected(context, eager(switches, sizeof(switches), 0), "switch target", output.root) &&
        rejected(context, eager(caught, sizeof(caught), bad_from), "handler start", output.root) &&
        rejected(context, eager(caught, sizeof(caught), bad_to), "handler end", output.root) &&
        rejected(context, eager(caught, sizeof(caught), bad_target), "handler target", output.root) &&
        rejected(context, eager(caught, sizeof(caught), bad_type), "handler type", output.root) &&
        rejected(context, eager(caught, sizeof(caught), bad_name), "handler name", output.root) &&
        rejected(context, eager(bad_catch, sizeof(bad_catch), handler), "newcatch index", output.root) &&
        rejected(context, eager(unnamed_catch_slot, sizeof(unnamed_catch_slot), handler), "unnamed catch has no slot", output.root) &&
        rejected(context, eager(filtered_catch_slot, sizeof(filtered_catch_slot), handler), "filter result has no slot", output.root) &&
        rejected(context, eager(boolean_selector, sizeof(boolean_selector), 0), "Boolean switch selector", output.root) &&
        rejected(context, eager(joined_selector, sizeof(joined_selector), 0), "joined switch selector without int", output.root) &&
        rejected(context, eager(mixed_selector, sizeof(mixed_selector), 0), "joined switch selector of int and Boolean", output.root) &&
        rejected(context, eager(boolean_cursor, sizeof(boolean_cursor), 0), "Boolean hasnext cursor", output.root) &&
        rejected(context, eager(local_cursor, sizeof(local_cursor), 0, 0, 2), "Boolean hasnext2 register", output.root) &&
        rejected(context, eager(underflow, sizeof(underflow), handler), "handler underflow", output.root);
}


/* EN: Check that assigning an incompatible value to an Error catch cell raises TypeError.
 * RU: Проверить TypeError при присваивании несовместимого значения ячейке перехвата Error. */
bool typed_catch_cell(FVM_Context *context)
{
    const unsigned char header[] = {16, 0, 46, 0, 1, 1, 1, 4};
    Bytes abc(header, header + sizeof(header));
    string(abc, "Error");
    string(abc, "caught");
    string(abc, "wrong type");
    const unsigned char declarations[] = {
        2, 0x16, 0, 1,           /* Empty public namespace and no namespace sets. */
        3, 0x07, 1, 1, 0x07, 1, 2, /* Error type and catch variable. */
        1, 0, 0, 0, 0,          /* Untyped, no-argument script method. */
        0, 0, 1, 0, 0, 1        /* One script and body, no class or metadata. */
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char code[] = {
        0x60, 1, 0x42, 0, 0x03,              /* throw new Error(); */
        0x5a, 0, 0x2a, 0xd5, 0x2b, 0x6d, 1, /* Install the thrown Error in catch.caught. */
        0xd1, 0x2c, 3, 0x6d, 1, 0x47        /* Assign a string to the typed catch cell. */
    };
    body(abc, 0, 3, 2, 0, 0, code, sizeof(code));
    const unsigned char handler[] = {0, 5, 5, 1, 2};
    abc[abc.size() - 2] = 1;
    abc.insert(abc.end() - 1, handler, handler + sizeof(handler));
    Trace output;
    const FVM_Result result = first_frame(movie(abc, 0), output, context);
    FVM_Value error, kind, id;
    if (result != FVM_EXCEPTION || fvm_exception_get(context, &error) != FVM_OK ||
        error.type != FVM_VALUE_OBJECT || fvm_object_get(context, error.object, "name", &kind) != FVM_OK ||
        kind.type != FVM_VALUE_STRING || std::string(kind.string, fvm_value_string_size(&kind)) != "TypeError" ||
        fvm_object_get(context, error.object, "errorID", &id) != FVM_OK || id.type != FVM_VALUE_NUMBER ||
        id.number != 1034 || fvm_exception_clear(context) != FVM_OK)
    {
        std::fprintf(stderr, "Assignment to the catch cell did not raise TypeError #1034 (%d)\n", result);
        return false;
    }
    return true;
}
}


/* EN: Run the same fixtures in both modes with separate VM state.
 * RU: Выполнить одни и те же фильмы в двух режимах с отдельным состоянием VM. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        return EXIT_FAILURE;
    }
    const Bytes optimized = read_swf(argv[1]);
    const Bytes separate = read_swf(argv[2]);
    unsigned long calls[2] = {0, 0};
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]); ++i)
    {
        FVM_Runtime *runtime = 0;
        FVM_Context *context = 0;
        FVM_Config config;
        const bool passed = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
            fvm_context_create(runtime, &context) == FVM_OK && playback(optimized, context, modes[i], calls[0]) &&
            playback(separate, context, modes[i], calls[1]) && verifier(context) && scope_values(context) &&
            literal_names(context) && typed_returns(context) && typed_catch_cell(context);
        if (context)
        {
            fvm_context_destroy(context);
        }
        if (runtime)
        {
            fvm_runtime_destroy(runtime);
        }
        if (!passed)
        {
            return EXIT_FAILURE;
        }
    }
    std::puts("SWF 9 exception and switch playback passed");
    return EXIT_SUCCESS;
}
