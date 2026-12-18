/* Copyright (c) 2026 bhgv
 * EN: Check class traits from independent ABC and optional generated Flex SWFs.
 * RU: Проверить члены классов на независимом ABC и фильмах Flex при их наличии.
 */
#include "avm2_fixture.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

enum Variant
{
    Valid,          /* Own public numeric slots and one static method. */
    DuplicateSlot,  /* Two traits claim the same explicit slot ID. */
    DuplicateName,  /* A method claims a field's QName. */
    BadSetter,      /* A setter has no formal argument. */
    Constructor,    /* The constructor is also listed as a static method. */
    Override,       /* A static method claims to override a base trait. */
    AbsentMethodSlot, /* A method reads an absent slot of its own class. */
    WriteConst,     /* An ordinary numeric write targets a static const. */
    ReinitConst,    /* The initializer tries to write a const twice. */
    ForeignInit     /* A script attempts to initialize a class const. */
};


/* EN: Encode one eager class with a static var, const and method. variant selects the error.
 * RU: Записать класс со статическими var, const и методом. variant выбирает ошибку. */
Bytes class_movie(Variant variant)
{
    const unsigned char version[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(version, version + sizeof(version));
    const char *names[] = {"Object", "Counter", "value", "limit", "update", "trace", "int"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char pool[] = {
        2, 0x16, 0, 2, 1, 1, 9, 0x07, 1, 1, 0x07, 1, 2, 0x07, 1, 3,
        0x07, 1, 4, 0x07, 1, 5, 0x07, 1, 6, 0x07, 1, 7, 0x1b, 1,
        4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 0, 0, /* Four method signatures. */
        0, /* Metadata. */
        1, 2, 1, 1, 0, 2, 0, /* Sealed instance of Counter extends Object. */
        1, 3, /* Static initializer index, three class traits. */
        3, 0, 1, 7, 0
    };
    abc.insert(abc.end(), pool, pool + sizeof(pool));
    const unsigned char const_id = variant == DuplicateSlot ? 1 : 2;
    const unsigned char method_name = variant == DuplicateName ? 3 : 5;
    const unsigned char method_kind = variant == Override ? 0x21 : (variant == BadSetter ? 3 : 1);
    const unsigned char method_index = variant == Constructor ? 2 : 3;
    const unsigned char traits[] = {
        4, 6, const_id, 7, 0, method_name, method_kind, 0, method_index,
        1, 0, 1, 2, 4, 1, 0, /* Script publishes Counter. */
        4 /* Method body count. */
    };
    abc.insert(abc.end(), traits, traits + sizeof(traits));

    const unsigned char create[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d, 0x68, 2};
    Bytes script(create, create + sizeof(create));
    if (variant == ForeignInit)
    {
        const unsigned char write[] = {0x60, 2, 0x24, 19, 0x68, 4};
        script.insert(script.end(), write, write + sizeof(write));
    }
    const unsigned char field = variant == WriteConst ? 2 : 1;
    const unsigned char run[] = {
        0x60, 2, 0x24, 20, 0x6d, field,
        0x5d, 6, 0x60, 2, 0x6c, 1, 0x60, 2, 0x2c, 5, 0x46, 8, 0, /* Counter["update"](). */
        0x60, 2, 0x6c, 2, 0x4f, 6, 3, 0x47
    };
    script.insert(script.end(), run, run + sizeof(run));
    body(abc, 0, 4, 1, 0, 2, &script[0], script.size());
    const unsigned char initial[] = {0xd0, 0x24, 4, 0x6d, 1, 0xd0, 0x24, 17, 0x68, 4};
    Bytes cinit(initial, initial + (variant == ForeignInit ? 5 : sizeof(initial)));
    if (variant == ReinitConst)
    {
        cinit.insert(cinit.end(), initial + 5, initial + sizeof(initial));
    }
    cinit.push_back(0x47);
    body(abc, 1, 2, 1, 2, 2, &cinit[0], cinit.size());
    const unsigned char iinit[] = {0xd0, 0x49, 0, 0x47};
    body(abc, 2, 1, 1, 3, 3, iinit, sizeof(iinit));
    const unsigned char slot = variant == AbsentMethodSlot ? 9 : 1;
    const unsigned char update[] = {0xd0, 0x2a, 0x6c, slot, 0x24, 2, 0xc5, 0x6d, 1, 0xd0, 0x6c, 1, 0x48};
    body(abc, 3, 3, 1, 2, 2, update, sizeof(update));
    return movie(abc, 0);
}


/* EN: Select the verified source of the fixed-slot receiver.
 * RU: Выбрать проверяемый способ получения объекта с фиксированным слотом. */
enum ReceiverSource
{
    TypedParameter, /* Authored class formal at a package function entry. */
    StaticResult,   /* Authored return type of callstatic, through convert_o. */
    NewInstance,   /* Construct applied to the class token produced by newclass. */
    NamedCall,     /* A qualified call on a saved exact class token. */
    NamedGetter,   /* A qualified getter on a saved exact class token. */
    LexicalClass,  /* A linked getlex class followed by construct and getslot. */
    TypedGlobal    /* A linked getlex for a typed non-class script slot. */
};


/* EN: Read a public slot outside the declaring class. missing selects an absent slot.
 * RU: Прочитать открытый слот вне класса-владельца. missing выбирает отсутствующий слот. */
Bytes typed_slots_movie(ReceiverSource source, bool missing)
{
    const unsigned char version[] = {16, 0, 46, 0, 0, 0, 0};
    Bytes abc(version, version + sizeof(version));
    const char *names[] = {"Object", "Counter", "value", "read", "trace", "int", "item"};
    u30(abc, sizeof(names) / sizeof(*names) + 1);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char pools[] = {
        2, 0x16, 0, 0, 8, 0x07, 1, 1, 0x07, 1, 2, 0x07, 1, 3,
        0x07, 1, 4, 0x07, 1, 5, 0x07, 1, 6, 0x07, 1, 7,
        4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    abc.insert(abc.end(), pools, pools + sizeof(pools));
    const unsigned char accept_instance[] = {1, 6, 2, 0, 0};
    const unsigned char produce_instance[] = {0, 2, 0, 0};
    const bool named = source == NamedCall || source == NamedGetter;
    if (source == StaticResult || named)
    {
        abc.insert(abc.end(), produce_instance, produce_instance + sizeof(produce_instance));
    }
    else
    {
        abc.insert(abc.end(), accept_instance, accept_instance + sizeof(accept_instance));
    }
    const unsigned char traits[] = {0, 1, 2, 1, 1, 0, 2, 1, 3, 0, 1, 6, 0, 1};
    abc.insert(abc.end(), traits, traits + sizeof(traits));
    abc.push_back(named ? 1 : 0);
    if (named)
    {
        const unsigned char kind = source == NamedGetter ? 2 : 1;
        const unsigned char member[] = {4, kind, 0, 3};
        abc.insert(abc.end(), member, member + sizeof(member));
    }
    const unsigned char global_count = named ? 1 : (source == TypedGlobal ? 3 : 2);
    const unsigned char globals[] = {1, 0, global_count, 2, 4, 1, 0};
    abc.insert(abc.end(), globals, globals + sizeof(globals));
    if (!named)
    {
        const unsigned char global_function[] = {4, 1, 0, 3};
        abc.insert(abc.end(), global_function, global_function + sizeof(global_function));
    }
    if (source == TypedGlobal)
    {
        const unsigned char item[] = {7, 0, 2, 2, 0}; /* item:Counter in script slot 2. */
        abc.insert(abc.end(), item, item + sizeof(item));
    }
    abc.push_back(4);
    const unsigned char create[] = {0xd0, 0x30, 0xd0, 0x60, 1, 0x2a, 0x30, 0x58, 0, 0x1d};
    Bytes script(create, create + sizeof(create));
    if (source == NewInstance || named)
    {
        const unsigned char keep_class[] = {0x2a, 0xd5}; /* dup, setlocal_1 */
        script.insert(script.end(), keep_class, keep_class + sizeof(keep_class));
    }
    const unsigned char publish[] = {0x68, 2, 0x5d, 5}; /* Publish Counter, resolve trace. */
    script.insert(script.end(), publish, publish + sizeof(publish));
    const unsigned char index = missing ? 9 : 1;
    if (source == TypedParameter)
    {
        const unsigned char call[] = {0x5d, 4, 0x60, 2, 0x42, 0, 0x46, 4, 1};
        script.insert(script.end(), call, call + sizeof(call));
    }
    else if (source == StaticResult)
    {
        const unsigned char call[] = {0xd0, 0x44, 3, 0, 0x77, 0x6c, index}; /* callstatic then convert_o. */
        script.insert(script.end(), call, call + sizeof(call));
    }
    else if (source == NamedCall)
    {
        const unsigned char call[] = {0xd1, 0x46, 4, 0, 0x6c, index}; /* callproperty named method. */
        script.insert(script.end(), call, call + sizeof(call));
    }
    else if (source == NamedGetter)
    {
        const unsigned char call[] = {0xd1, 0x66, 4, 0x6c, index}; /* getproperty named getter. */
        script.insert(script.end(), call, call + sizeof(call));
    }
    else if (source == LexicalClass)
    {
        const unsigned char call[] = {0x60, 2, 0x42, 0, 0x6c, index}; /* getlex Counter, then construct. */
        script.insert(script.end(), call, call + sizeof(call));
    }
    else if (source == TypedGlobal)
    {
        const unsigned char initialize[] = {0xd0, 0x60, 2, 0x42, 0, 0x68, 7};
        const unsigned char read_item[] = {0x60, 7, 0x6c, index}; /* getlex item, then getslot. */
        script.insert(script.end(), initialize, initialize + sizeof(initialize));
        script.insert(script.end(), read_item, read_item + sizeof(read_item));
    }
    else
    {
        const unsigned char call[] = {0xd1, 0x42, 0, 0x6c, index}; /* construct from the saved class. */
        script.insert(script.end(), call, call + sizeof(call));
    }
    const unsigned char trace[] = {0x4f, 5, 1, 0x47};
    script.insert(script.end(), trace, trace + sizeof(trace));
    const unsigned char cinit[] = {0x47};
    const unsigned char iinit[] = {0xd0, 0x49, 0, 0xd0, 0x24, 23, 0x6d, 1, 0x47};
    const unsigned char read[] = {0xd1, 0x6c, source == TypedParameter ? index : static_cast<unsigned char>(1), 0x48};
    const unsigned char construct[] = {0x60, 2, 0x42, 0, 0x48};
    body(abc, 0, 3, source == NewInstance || named ? 2 : 1, 0, 2, &script[0], script.size());
    body(abc, 1, 1, 1, 2, 2, cinit, sizeof(cinit));
    body(abc, 2, 2, 1, 3, 3, iinit, sizeof(iinit));
    if (source == StaticResult || named)
    {
        body(abc, 3, 1, 1, named ? 2 : 1, named ? 2 : 1, construct, sizeof(construct));
    }
    else
    {
        body(abc, 3, 1, 2, 1, 1, read, sizeof(read));
    }
    return movie(abc, 0);
}


/* EN: Use a new context for this mode, with an explicit collector between reloads.
 * RU: Создать контекст режима и запустить сборщик между перезагрузками. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
              const char *const *expected, size_t count, bool check_rejected)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    bool passed = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    Trace output;
    FVM_Result played = FVM_OK;
    const std::vector<std::string> lines(expected, expected + count);
    for (size_t run = 0; passed && run < 2; ++run)
    {
        output.lines.clear();
        played = first_frame(image, output, context);
        passed = played == FVM_OK && output.lines == lines && fvm_gc_collect(context, 0) == FVM_OK;
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    passed = passed && fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && stats.compiled_bodies && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries);
    if (!passed)
    {
        std::fprintf(stderr, "Static playback mode %d returned %d\n", mode, played);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "  %s\n", output.lines[i].c_str());
        }
    }
    if (passed && check_rejected)
    {
        for (Variant kind = DuplicateSlot; kind <= AbsentMethodSlot; kind = static_cast<Variant>(kind + 1))
        {
            const Bytes invalid = class_movie(kind);
            FVM_Object *same = 0;
            const FVM_Result result = fvm_load_memory(context, &invalid[0], invalid.size());
            if (result != FVM_INVALID_ARGUMENT || fvm_swf_root(context, &same) != FVM_OK || same != output.root)
            {
                std::fprintf(stderr, "Static trait %d returned %d\n", kind, result);
                passed = false;
                break;
            }
        }
        for (Variant kind = WriteConst; passed && kind <= ForeignInit; kind = static_cast<Variant>(kind + 1))
        {
            const Bytes invalid = class_movie(kind);
            const FVM_Result result = first_frame(invalid, output, context);
            FVM_Value error, name, code;
            if (result != FVM_EXCEPTION || fvm_exception_get(context, &error) != FVM_OK ||
                error.type != FVM_VALUE_OBJECT || fvm_object_get(context, error.object, "name", &name) != FVM_OK ||
                name.type != FVM_VALUE_STRING || std::string(name.string, fvm_value_string_size(&name)) != "ReferenceError" ||
                fvm_object_get(context, error.object, "errorID", &code) != FVM_OK ||
                code.type != FVM_VALUE_NUMBER || code.number != 1074)
            {
                std::fprintf(stderr, "Static const write %d did not raise ReferenceError #1074 (%d)\n", kind, result);
                passed = false;
            }
        }
    }
    if (passed && check_rejected)
    {
        for (int kind = TypedParameter; passed && kind <= TypedGlobal; ++kind)
        {
            const Bytes invalid = typed_slots_movie(static_cast<ReceiverSource>(kind), true);
            const FVM_Result result = fvm_load_memory(context, &invalid[0], invalid.size());
            passed = result == FVM_INVALID_ARGUMENT;
            if (!passed)
            {
                std::fprintf(stderr, "Typed receiver case %d with an absent slot returned %d\n", kind, result);
            }
        }
    }
    if (passed)
    {
        std::printf("Static playback mode %d on %s, %lu native entries\n", mode, fvm_jit_backend_name(),
                    stats.native_entries);
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Read a SWF generated from the optional Flex sources.
 * RU: Прочитать SWF, собранный из дополнительных исходников Flex. */
Bytes read_swf(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}
}


/* EN: Verify synthetic ABC, then any supplied Flex SWF images. Return an explicit failure.
 * RU: Проверить синтетический ABC и переданные файлы Flex. Вернуть явную ошибку. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const Bytes synthetic = class_movie(Valid);
    const char *const trace[] = {"20 22 17"};
    const char *const flex[] = {
        "static seed", "static start 11 3 23", "static call 23 27 110 30", "static owner 10 80 50",
        "static key 18 50", "static fail once", "static failure failed initializer", "static unpublished true"
    };
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; passed && i < sizeof(modes) / sizeof(*modes); ++i)
    {
        const char *const typed[] = {"23"};
        passed = playback(runtime, modes[i], synthetic, trace, sizeof(trace) / sizeof(*trace), true);
        for (int kind = TypedParameter; passed && kind <= TypedGlobal; ++kind)
        {
            passed = playback(runtime, modes[i], typed_slots_movie(static_cast<ReceiverSource>(kind), false),
                typed, sizeof(typed) / sizeof(*typed), false);
        }
        for (int file = 1; passed && file < argc; ++file)
        {
            passed = playback(runtime, modes[i], read_swf(argv[file]), flex, sizeof(flex) / sizeof(*flex), false);
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
