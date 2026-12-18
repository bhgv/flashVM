/* Copyright (c) 2026 bhgv
 * EN: Exercise typed script traits, exact namespaces and existing native adapters in SWF playback.
 * RU: Проверить типизированные члены, пространства имён и нативные привязки при воспроизведении SWF.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;

enum Variant
{
    Valid,          /* Names and defaults are well formed. */
    ZeroOption,     /* Optional int zero is the implicit pool entry. */
    BadOption,      /* Optional constant refers outside its pool. */
    DuplicateTrait, /* Two declarations in the same namespace. */
    NoSuchSlot,     /* Undefined numeric slot. */
    Ambiguous,      /* A namespace set matches two declarations. */
    PrivateMismatch,/* A private namespace has the same URI but a different identity. */
    RewriteConst    /* A regular write follows a valid const initialization. */
};


/* EN: Build one script that calls typed methods and reads/writes fixed slots.
 * RU: Собрать скрипт с типизированными методами и фиксированными слотами. */
Bytes typed_abc(Variant variant)
{
    const unsigned char pools[] = {16, 0, 46, 0, 3, 9, 5, 2, 0xff, 0xff, 0xff, 0xff, 0x0f, 0};
    Bytes program(pools, pools + sizeof(pools));
    const char *strings[] = {"trace", "void", "int", "String", "counter", "caption", "bump", "demo", "private", "0x10"};
    u30(program, sizeof(strings) / sizeof(*strings) + 1);
    for (size_t i = 0; i < sizeof(strings) / sizeof(*strings); ++i)
    {
        string(program, strings[i]);
    }
    const unsigned char names[] = {
        5, 0x16, 0, 0x16, 8, 0x05, 8, 0x05, 8, /* Public, demo, and two distinct private namespaces. */
        3, 1, 3, 2, 2, 3,                      /* Set 1 selects private; set 2 is ambiguous. */
        13,
        0x07, 1, 1, 0x07, 1, 2, 0x07, 1, 3, 0x07, 1, 4,
        0x07, 1, 5, 0x07, 1, 6, 0x07, 2, 7, 0x07, 3, 7, 0x07, 4, 7,
        0x09, 7, 1, 0x09, 7, 2, 0x07, 1, 7
    };
    program.insert(program.end(), names, names + sizeof(names));
    const unsigned char definitions[] = {
        3,                                 /* Three method signatures. */
        0, 2, 0, 0,                        /* init():void. */
        1, 3, 3, 0, 0x08, 1, static_cast<unsigned char>(variant == BadOption ? 3 : variant == ZeroOption ? 0 : 2), 0x03,
        0, 4, 0, 0,                        /* private function bump():String. */
        0, 0, 1, 0, 4,                     /* No classes; one script with four traits. */
        5, 0, 1, 3, 1, 0x03,              /* counter:int = 9 at slot 1. */
        6, 6, 0, 4, 0,                    /* Const caption:String at implicit slot 2. */
        7, 1, 0, 1,                       /* demo::bump. */
        static_cast<unsigned char>(variant == DuplicateTrait ? 7 : 8), 1, 0, 2,
        3
    };
    program.insert(program.end(), definitions, definitions + sizeof(definitions));
    const unsigned char target = variant == Ambiguous ? 11 : variant == PrivateMismatch ? 9 : 10;
    const unsigned char code[] = {
        0xd0, 0x30,
        0x5d, 1, 0x6e, static_cast<unsigned char>(variant == NoSuchSlot ? 3 : 1), 0x4f, 1, 1,
        0xd0, 0x21, 0x68, 6,                     /* Initialize the typed const to null. */
        0x5d, 1, 0x60, 6, 0x4f, 1, 1,
        0x5d, 1, 0x5d, target, 0x4c, target, 0, 0x4f, 1, 1,
        0x5d, 1, 0x5d, 7, 0x2c, 10, 0x46, 7, 1, 0x4f, 1, 1,
        0x5d, 1, 0x5d, 7, 0x46, 7, 0, 0x4f, 1, 1,
        0xd0, 0x2e, 1, 0x6d, 1,                 /* Wrap uint 0xffffffff into int -1. */
        0x5d, 1, 0x64, 0x6c, 1, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0x2e, 1, 0x24, 2, 0xc5, 0x4f, 1, 1,
        0x5d, 1, 0x20, 0x75, 0x4f, 1, 1,
        0x5d, 1, 0x21, 0x75, 0x4f, 1, 1
    };
    Bytes init(code, code + sizeof(code));
    if (variant == RewriteConst)
    {
        const unsigned char write[] = {0xd0, 0x2c, 9, 0x61, 6};
        init.insert(init.end(), write, write + sizeof(write));
    }
    init.push_back(0x47);
    body(program, 0, 3, 1, 0, 1, &init[0], init.size());
    const unsigned char add[] = {0x6e, 1, 0xd1, 0xc5, 0x2a, 0x6f, 1, 0x48};
    body(program, 1, 2, 2, 1, 1, add, sizeof(add));
    const unsigned char private_method[] = {0x67, 0, 0x29, 0x2c, 9, 0x48};
    body(program, 2, 1, 1, 1, 1, private_method, sizeof(private_method));
    return program;
}


/* EN: Build a program using existing Table and Mutex without installing a new runtime.
 * RU: Собрать программу с существующими Table и Mutex. */
Bytes native_abc()
{
    const unsigned char header[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes program(header, header + sizeof(header));
    const char *strings[] = {"trace", "flashvm", "Table", "Mutex", "answer", "isKey", "set", "state", "reset"};
    u30(program, sizeof(strings) / sizeof(*strings) + 1);
    for (size_t i = 0; i < sizeof(strings) / sizeof(*strings); ++i)
    {
        string(program, strings[i]);
    }
    const unsigned char definitions[] = {
        3, 0x16, 0, 0x16, 2, 0, 9,
        0x07, 1, 1, 0x07, 2, 3, 0x07, 2, 4, 0x07, 1, 5,
        0x07, 1, 6, 0x07, 1, 7, 0x07, 1, 8, 0x07, 1, 9,
        1, 0, 0, 0, 0,
        0, 0, 1, 0, 0, 1
    };
    program.insert(program.end(), definitions, definitions + sizeof(definitions));
    const unsigned char code[] = {
        0xd0, 0x30,
        0x60, 2, 0x42, 0, 0x80, 2, 0xd5,      /* new flashvm.Table and typed assignment. */
        0xd1, 0x24, 42, 0x61, 4,
        0x5d, 1, 0xd1, 0x66, 4, 0x4f, 1, 1,
        0x5d, 1, 0xd1, 0x2c, 5, 0x46, 5, 1, 0x4f, 1, 1,
#ifdef OS_PORTS
        0x5d, 3, 0x4a, 3, 0, 0x80, 3, 0xd6,
        0xd2, 0x4f, 6, 0,
        0x5d, 1, 0xd2, 0x66, 7, 0x4f, 1, 1,
        0xd2, 0x4f, 8, 0,
        0x5d, 1, 0xd2, 0x66, 7, 0x4f, 1, 1,
#endif
        0x47
    };
    body(program, 0, 3, 3, 0, 1, code, sizeof(code));
    return program;
}


/* EN: Verify exact rejection of malformed traits and inaccessible private names.
 * RU: Проверить отклонение неверных членов и недоступных закрытых имён. */
bool rejection()
{
    const Variant cases[] = {BadOption, DuplicateTrait, NoSuchSlot, Ambiguous, PrivateMismatch};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
    {
        const Bytes swf = movie(typed_abc(cases[i]), 0);
        FVM_SWFInfo info;
        info.struct_size = sizeof(info);
        const FVM_Result expected = cases[i] == PrivateMismatch ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
        const FVM_Result result = fvm_swf_inspect(&swf[0], swf.size(), &info);
        if (result != expected)
        {
            std::fprintf(stderr, "Trait admission case %lu returned %d (expected %d)\n",
                         static_cast<unsigned long>(i), result, expected);
            return false;
        }
    }
    return true;
}


/* EN: Exercise two Namespace default kinds that address the same namespace pool.
 * RU: Проверить два вида начального значения Namespace из одного пула пространств. */
bool namespace_defaults(FVM_Context *context)
{
    const unsigned char header[] = {16, 0, 46, 0, 1, 1, 1, 6};
    Bytes abc(header, header + sizeof(header));
    const char *names[] = {"trace", "Namespace", "first", "second", "example"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char definitions[] = {
        3, 0x16, 0, 0x17, 5,         /* Public and example's package-internal namespace. */
        1, 5,                        /* No sets and four QNames. */
        7, 1, 1, 7, 1, 2, 7, 1, 3, 7, 1, 4,
        1, 0, 0, 0, 0, 0, 0,        /* One method with no metadata or classes. */
        1, 0, 2,                     /* Two traits on the eager script. */
        3, 6, 1, 2, 2, 0x08,        /* Generic Namespace kind, internal pool entry. */
        4, 6, 2, 2, 2, 0x17,        /* PackageInternalNs kind, same pool entry. */
        1
    };
    abc.insert(abc.end(), definitions, definitions + sizeof(definitions));
    const unsigned char code[] = {
        0xd0, 0x30, 0x5d, 1, 0xd0, 0x6c, 1, 0x70, 0x4f, 1, 1,
        0x5d, 1, 0xd0, 0x6c, 2, 0x70, 0x4f, 1, 1, 0x47
    };
    body(abc, 0, 2, 1, 0, 1, code, sizeof(code));
    const Bytes swf = movie(abc, 0);
    const FVM_ExecutionMode engines[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    const std::vector<std::string> expected(2, "example");
    for (size_t i = 0; i < sizeof(engines) / sizeof(*engines); ++i)
    {
        Trace output;
        const FVM_Result mode = fvm_execution_set_mode(context, engines[i], 0);
        const FVM_Result result = mode == FVM_OK ? first_frame(swf, output, context) : mode;
        if (result != FVM_OK || output.lines != expected)
        {
            std::fprintf(stderr, "Namespace script defaults failed in mode %d (%d)\n", engines[i], result);
            return false;
        }
    }
    return true;
}
}


/* EN: Exercise both fixtures through the real loaded-movie entry point.
 * RU: Исполнить обе сборки через штатный вход загруженного фильма. */
int main()
{
    if (!rejection())
    {
        return EXIT_FAILURE;
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK ||
        fvm_context_create(runtime, &context) != FVM_OK)
    {
        fvm_runtime_destroy(runtime);
        return EXIT_FAILURE;
    }
    const char *const typed_lines[] = {"9", "null", "private", "25", "30", "-1", "1", "0", "NaN"};
    const char *const native_lines[] = {"42", "true",
#ifdef OS_PORTS
        "1", "0"
#endif
    };
    const Bytes typed = movie(typed_abc(Valid), 0);
    const Bytes implicit_zero = movie(typed_abc(ZeroOption), 0);
    const Bytes native = movie(native_abc(), 0);
    const Bytes broken = movie(typed_abc(RewriteConst), 0);
    Trace output;
    FVM_Result result = first_frame(typed, output, context);
    bool good = result == FVM_OK &&
        output.lines == std::vector<std::string>(typed_lines, typed_lines + sizeof(typed_lines) / sizeof(*typed_lines));
    if (!good)
    {
        std::fprintf(stderr, "Typed script returned %d with %lu trace lines\n",
                     result, static_cast<unsigned long>(output.lines.size()));
    }
    output.lines.clear();
    if (first_frame(implicit_zero, output, context) != FVM_OK ||
        output.lines.size() != sizeof(typed_lines) / sizeof(*typed_lines) || output.lines[4] != "25")
    {
        std::fputs("Optional int zero must use the implicit pool entry\n", stderr);
        good = false;
    }
    output.lines.clear();
    result = first_frame(native, output, context);
    if (result != FVM_OK ||
        output.lines != std::vector<std::string>(native_lines, native_lines + sizeof(native_lines) / sizeof(*native_lines)))
    {
        std::fprintf(stderr, "Native AS3 script returned %d with %lu trace lines\n",
                     result, static_cast<unsigned long>(output.lines.size()));
        good = false;
    }
    output.lines.clear();
    if (first_frame(broken, output, context) != FVM_ERROR || output.lines.size() != sizeof(typed_lines) / sizeof(*typed_lines) ||
        fvm_movieclip_advance(context, output.root, 1) != FVM_ERROR || output.lines.size() != sizeof(typed_lines) / sizeof(*typed_lines))
    {
        std::fputs("A regular const write must fail without replaying the script\n", stderr);
        good = false;
    }
    good = namespace_defaults(context) && good;
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return good ? EXIT_SUCCESS : EXIT_FAILURE;
}
