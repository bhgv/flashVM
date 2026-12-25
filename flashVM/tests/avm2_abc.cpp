/* Copyright (c) 2026 bhgv
 * EN: Verify bounded ABC inspection through standalone and SWF inputs.
 * RU: Проверить чтение ABC отдельно и в пределах тегов SWF.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc.hpp"
#include "../src/swf/document.hpp"
#include "flashvm/swf.h"
#include "flashvm/stage.h"
#include "flashvm/standard.h"
#include "flashvm/movieclip.h"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "zlib.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <string>

namespace
{
using namespace avm2_test;

/* EN: One script initializer containing AVM2 returnvoid.
 * RU: Один инициализатор скрипта с инструкцией returnvoid AVM2. */
const unsigned char program[] = {
    16, 0, 46, 0,             /* ABC version 46.16. */
    0, 0, 0, 0, 0, 0, 0,     /* Empty constant pools. */
    1, 0, 0, 0, 0,           /* One method with no parameters. */
    0, 0,                    /* No metadata or classes. */
    1, 0, 0,                 /* One script with method zero and no traits. */
    1, 0, 1, 1, 0, 1, 1, 0x47, 0, 0 /* One body with no exceptions or traits. */
};


/* EN: Embed count bytes of ABC in a SWF9 tag, then return the inspection result.
 * RU: Вложить count байтов ABC в тег SWF9 и вернуть результат проверки. */
FVM_Result inspect(unsigned int code, unsigned char attributes, unsigned char flags, size_t count,
                   const unsigned char *symbols = 0, size_t symbol_size = 0)
{
    const unsigned char header[] = {
        'F', 'W', 'S', 9, 0, 0, 0, 0, 8, 0, 0, 12, 1, 0,
        0x44, 0x11, attributes, 0, 0, 0
    };
    std::vector<unsigned char> swf(header, header + sizeof(header));
    const unsigned int size = static_cast<unsigned int>(count) + (code == 82 ? 6 : 0);
    const unsigned int tag = (code << 6) | size;
    swf.push_back(static_cast<unsigned char>(tag));
    swf.push_back(static_cast<unsigned char>(tag >> 8));
    if (code == 82)
    {
        const unsigned char prefix[] = {flags, 0, 0, 0, 'x', 0};
        swf.insert(swf.end(), prefix, prefix + sizeof(prefix));
    }
    swf.insert(swf.end(), program, program + count);
    if (symbols)
    {
        const unsigned int symbol_tag = (FVM_SWF_TAG_SYMBOL_CLASS << 6) | static_cast<unsigned int>(symbol_size);
        swf.push_back(static_cast<unsigned char>(symbol_tag));
        swf.push_back(static_cast<unsigned char>(symbol_tag >> 8));
        swf.insert(swf.end(), symbols, symbols + symbol_size);
    }
    const unsigned char end[] = {0x40, 0, 0, 0};
    swf.insert(swf.end(), end, end + sizeof(end));
    swf[4] = static_cast<unsigned char>(swf.size());
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    return fvm_swf_inspect(&swf[0], swf.size(), &info);
}


/* EN: Build one ABC with scalar constants and a public trace multiname.
 * If dormant is true, add a script before the entry point with no exported traits.
 * Flags initializes the method flags. Slot and activation add slot 1 to their respective layouts.
 * Typed declares the added slot as Number.
 * RU: Собрать ABC со скалярами и публичным именем trace. При dormant добавить
 * перед точкой входа скрипт без экспорта. Flags задаёт флаги метода, slot объявляет
 * слот скрипта 1, activation объявляет локальный слот 1. Typed задаёт ему тип Number. */
Bytes initializer_abc(const unsigned char *code, size_t size, bool dormant, unsigned char flags = 0,
                      bool slot = false, bool activation = false, bool typed = false)
{
    const unsigned char pools[] = {
        16, 0, 46, 0, 2, 42, 2, 150, 1, 2, 0, 0, 0, 0, 0, 0, 0xf8, 0x3f,
        6, 5, 't', 'r', 'a', 'c', 'e', 4, 'v', 'o', 'i', 'd', 7, 'i', 'g', 'n', 'o', 'r', 'e', 'd',
        3, 'a', 0, 'b', 6, 'N', 'u', 'm', 'b', 'e', 'r',
        3, 0x16, 0, 0x08, 3, 2, 1, 1, 6, 0x09, 1, 1, 0x07, 1, 2, 0x11, 0x07, 1, 3, 0x07, 1, 5
    };
    Bytes abc(pools, pools + sizeof(pools));
    const unsigned char methods = dormant ? 2 : 1;
    const unsigned char signature[] = {0, 2, 0, flags};
    abc.push_back(methods);
    for (unsigned int i = 0; i < methods; ++i)
    {
        abc.insert(abc.end(), signature, signature + sizeof(signature));
    }
    const unsigned char script[] = {0, 0, methods, 0, static_cast<unsigned char>(slot)};
    const unsigned char trait[] = {4, 0, 1, static_cast<unsigned char>(typed ? 5 : 0), 0};
    abc.insert(abc.end(), script, script + sizeof(script));
    if (slot)
    {
        abc.insert(abc.end(), trait, trait + sizeof(trait));
    }
    if (dormant)
    {
        abc.push_back(1);
        abc.push_back(0);
    }
    abc.push_back(methods);
    if (dormant)
    {
        const unsigned char ignored[] = {0, 2, 1, 0, 0, 8, 0x5d, 1, 0x2c, 3, 0x4f, 1, 1, 0x47, 0, 0};
        abc.insert(abc.end(), ignored, ignored + sizeof(ignored));
    }
    const unsigned char body[] = {static_cast<unsigned char>(methods - 1), 3, 2, 0, 1,
                                  static_cast<unsigned char>(size)};
    abc.insert(abc.end(), body, body + sizeof(body));
    abc.insert(abc.end(), code, code + size);
    abc.push_back(0);
    abc.push_back(static_cast<unsigned char>(activation));
    if (activation)
    {
        abc.insert(abc.end(), trait, trait + sizeof(trait));
    }
    return abc;
}


/* EN: Execute through real SWF frame advance and verify reload, budget and unsupported isolation.
 * RU: Исполнить ABC на реальных кадрах, проверить замену, лимит и изоляцию режимов. */
bool playback(unsigned char version)
{
    const unsigned char loop[] = {
        0xd0, 0x30, 0x24, 0, 0xd5,
        0xd1, 0x24, 1, 0xa0, 0xd5, 0xd1, 0x24, 3, 0xad, 0x11, 0xf3, 0xff, 0xff,
        0x5d, 1, 0xd1, 0x2d, 1, 0xa0, 0x4f, 1, 1,
        0x5d, 1, 0x2c, 4, 0x4f, 1, 1, 0x47
    };
    const unsigned char next[] = {
        0xf1, 3, 0xf0, 1, 0x5d, 1, 0x2e, 1, 0x2f, 1, 0x4f, 1, 2, 0x47
    };
    const unsigned char underflow[] = {0x29, 0x47};
    const unsigned char bad_target[] = {0x10, 1, 0, 0, 0x24, 0, 0x47};
    const unsigned char bad_merge[] = {0x26, 0x11, 2, 0, 0, 0x24, 1, 0x47};
    const unsigned char scope_join[] = {
        0x26, 0x11, 6, 0, 0, 0xd0, 0x30, 0x10, 2, 0, 0,
        0xd0, 0x1c, 0x1d, 0x47
    }; /* Same height at popscope, incompatible dynamic flags. */
    const unsigned char slot_join[] = {
        0x26, 0x11, 6, 0, 0, 0x24, 1, 0x10, 2, 0, 0, 0x24, 2, 0x6c, 1, 0x29, 0x47
    }; /* Equal stack heights, but both paths supply a slotless number. */
    const unsigned char mixed_slot_join[] = {
        0x26, 0x11, 6, 0, 0, 0x24, 1, 0x10, 2, 0, 0, 0xd0, 0x02, 0x6c, 1, 0x29, 0x47
    }; /* One path supplies the script's verified global slot. */
    const unsigned char global_scope_join[] = {
        0x26, 0x11, 7, 0, 0, 0x55, 0, 0x30, 0x10, 3, 0, 0, 0x56, 0, 0x30,
        0x64, 0x6c, 1, 0x29, 0x47
    }; /* getglobalscope joins slotless Object and Array literals. */
    const unsigned char slotless_object[] = {0x55, 0, 0x6c, 1, 0x29, 0x47};
    const unsigned char activation_slot[] = {0x57, 0xd5, 0xd1, 0x6c, 1, 0x29, 0x47};
    const unsigned char wrong_activation_slot[] = {0x57, 0xd5, 0xd1, 0x6c, 2, 0x29, 0x47};
    const unsigned char global_scalar_receiver[] = {0xd0, 0x30, 0x6e, 1, 0x6c, 1, 0x29, 0x47};
    const unsigned char script_scalar_receiver[] = {0xd0, 0x6c, 1, 0x6c, 1, 0x29, 0x47};
    const unsigned char activation_scalar_receiver[] = {0x57, 0x6c, 1, 0x6c, 1, 0x29, 0x47};
    const unsigned char bad_local[] = {0xd3, 0x29, 0x47};
    const unsigned char bad_constant[] = {0x2c, 6, 0x29, 0x47};
    const unsigned char bad_class[] = {0xd0, 0x58, 0, 0x29, 0x47}; /* newclass without a class declaration. */
    const unsigned char empty_literals[] = {0x56, 0, 0x29, 0x55, 0, 0x29, 0x47};
    const unsigned char unsupported[] = {0x43, 1, 0, 0x47}; /* Unimplemented callmethod. */
    const unsigned char missing_namespace[] = {0xd0, 0x66, 3, 0x29, 0x47}; /* RTQNameL needs two extra operands. */
    const unsigned char xml_default[] = {0x06, 3, 0x47}; /* dxns requires SETS_DXNS. */
    const unsigned char namespace_literal[] = {0xd0, 0x30, 0x5d, 1, 0x31, 2, 0x70, 0x4f, 1, 1, 0x47};
    const unsigned char runaway[] = {0x10, 0xfc, 0xff, 0xff};
    const Bytes entry = initializer_abc(loop, sizeof(loop), true);
    const Bytes second = initializer_abc(next, sizeof(next), false);
    const Bytes image = movie(entry, &second, false, version);
    const Bytes invalid[] = {
        movie(initializer_abc(underflow, sizeof(underflow), false), 0, false, version),
        movie(initializer_abc(bad_target, sizeof(bad_target), false), 0, false, version),
        movie(initializer_abc(bad_merge, sizeof(bad_merge), false), 0, false, version),
        movie(initializer_abc(scope_join, sizeof(scope_join), false), 0, false, version),
        movie(initializer_abc(bad_local, sizeof(bad_local), false), 0, false, version),
        movie(initializer_abc(bad_constant, sizeof(bad_constant), false), 0, false, version),
        movie(initializer_abc(bad_class, sizeof(bad_class), false), 0, false, version),
        movie(initializer_abc(missing_namespace, sizeof(missing_namespace), false), 0, false, version),
        movie(initializer_abc(xml_default, sizeof(xml_default), false), 0, false, version),
        movie(initializer_abc(slot_join, sizeof(slot_join), false, 0, true), 0, false, version),
        movie(initializer_abc(global_scope_join, sizeof(global_scope_join), false, 0, true), 0, false, version),
        movie(initializer_abc(slotless_object, sizeof(slotless_object), false, 0, true), 0, false, version),
        movie(initializer_abc(wrong_activation_slot, sizeof(wrong_activation_slot), false, 2, false, true), 0, false, version),
        movie(initializer_abc(global_scalar_receiver, sizeof(global_scalar_receiver), false, 0, true, false, true), 0, false, version),
        movie(initializer_abc(script_scalar_receiver, sizeof(script_scalar_receiver), false, 0, true, false, true), 0, false, version),
        movie(initializer_abc(activation_scalar_receiver, sizeof(activation_scalar_receiver), false, 2, false, true, true), 0, false, version)
    };
    const Bytes wrong = movie(initializer_abc(unsupported, sizeof(unsupported), false), 0, false, version);
    const Bytes mixed_slot_types = movie(initializer_abc(mixed_slot_join, sizeof(mixed_slot_join), false, 0, true), 0, false, version);
    const Bytes valid_activation = movie(initializer_abc(activation_slot, sizeof(activation_slot), false, 2, false, true), 0, false, version);
    const Bytes empty = movie(initializer_abc(empty_literals, sizeof(empty_literals), false), 0, false, version);
    const Bytes default_namespace = movie(initializer_abc(xml_default, sizeof(xml_default), false, 0x40), 0, false, version);
    const Bytes namespace_value = movie(initializer_abc(namespace_literal, sizeof(namespace_literal), false), 0, false, version);
    const Bytes mixed = movie(entry, 0, true, version);
    const Bytes infinite = movie(initializer_abc(runaway, sizeof(runaway), false), 0, false, version);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
    {
        if (fvm_swf_inspect(&invalid[i][0], invalid[i].size(), &info) != FVM_INVALID_ARGUMENT)
        {
            std::fprintf(stderr, "Accepted invalid bytecode case %lu\n", static_cast<unsigned long>(i));
            return false;
        }
    }
    if (fvm_swf_inspect(&wrong[0], wrong.size(), &info) != FVM_UNSUPPORTED ||
        fvm_swf_inspect(&mixed[0], mixed.size(), &info) != FVM_UNSUPPORTED ||
        fvm_swf_inspect(&empty[0], empty.size(), &info) != FVM_OK ||
        fvm_swf_inspect(&mixed_slot_types[0], mixed_slot_types.size(), &info) != FVM_OK ||
        fvm_swf_inspect(&valid_activation[0], valid_activation.size(), &info) != FVM_OK ||
        fvm_swf_inspect(&image[0], image.size(), &info) != FVM_OK ||
        fvm_swf_inspect(&default_namespace[0], default_namespace.size(), &info) != FVM_OK)
    {
        std::fputs("Wrong ABC admission result\n", stderr);
        return false;
    }

    uLongf payload = compressBound(image.size() - 8);
    Bytes compressed(payload + 8);
    std::memcpy(&compressed[0], &image[0], 8);
    compressed[0] = 'C';
    if (compress2(&compressed[8], &payload, &image[8], image.size() - 8, Z_BEST_COMPRESSION) != Z_OK)
    {
        return false;
    }
    compressed.resize(payload + 8);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    Trace output;
    output.image = &image;
    output.root = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return false;
    }
    config.instruction_limit = 512;
    if (fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return false;
    }
    FVM_Object *detached = 0;
    FVM_RasterColor background;
    const bool success =
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_load_memory(context, &compressed[0], compressed.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context, &output.root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, trace, &output, 0) == FVM_OK &&
        fvm_swf_execute_actions(context) == FVM_UNSUPPORTED &&
        fvm_movieclip_load_swf(context, &image[0], image.size(), "detached", &detached) == FVM_OK && detached &&
        output.lines.empty() &&
        fvm_advance(context, 84) == FVM_OK &&
        fvm_stage_get_background(context, &background) == FVM_OK &&
        background.r == 17 && background.g == 34 && background.b == 51 &&
        output.lines.size() == 2 && output.lines[0] == "45" && output.lines[1] == std::string("a\0b", 3) &&
        fvm_load_memory(context, &invalid[0][0], invalid[0].size()) == FVM_INVALID_ARGUMENT &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_OK &&
        output.lines.size() == 3 && output.lines[2] == "150 1.5" &&
        fvm_movieclip_advance(context, output.root, 2) == FVM_OK && output.lines.size() == 3 &&
        fvm_load_memory(context, &image[0], image.size()) == FVM_OK &&
        fvm_swf_root(context, &output.root) == FVM_OK &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_OK && output.lines.size() == 5 &&
        fvm_load_memory(context, &infinite[0], infinite.size()) == FVM_OK &&
        fvm_swf_root(context, &output.root) == FVM_OK &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_ERROR &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_ERROR && output.lines.size() == 5 &&
        first_frame(namespace_value, output, context) == FVM_OK &&
        output.lines.size() == 6 && output.lines.back() == "ignored";
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!success)
    {
        std::fprintf(stderr, "AVM2 frame playback failed after recording %lu trace lines\n",
                     static_cast<unsigned long>(output.lines.size()));
    }
    return success;
}


/* EN: Build a script calling an ABC-local method with one wildcard argument.
 * RU: Собрать скрипт, вызывающий метод этого ABC с одним параметром *. */
Bytes method_abc(const unsigned char *method, size_t method_size, const unsigned char *script, size_t script_size,
                 unsigned char locals = 2)
{
    const unsigned char header[] = {
        16, 0, 46, 0, 0, 0, 0, 2, 5, 't', 'r', 'a', 'c', 'e',
        2, 0x16, 0, 0, 2, 0x07, 1, 1,
        2, 1, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 1, 1, 0, 2
    };
    Bytes abc(header, header + sizeof(header));
    const unsigned char entry[] = {1, 3, 1, 0, 1, static_cast<unsigned char>(script_size)};
    abc.insert(abc.end(), entry, entry + sizeof(entry));
    abc.insert(abc.end(), script, script + script_size);
    abc.push_back(0);
    abc.push_back(0);
    const unsigned char callee[] = {0, 4, locals, 0, 0, static_cast<unsigned char>(method_size)};
    abc.insert(abc.end(), callee, callee + sizeof(callee));
    abc.insert(abc.end(), method, method + method_size);
    abc.push_back(0);
    abc.push_back(0);
    return abc;
}


/* EN: Exercise return values, recursive frames, block-local resolution and invalid call sites.
 * RU: Проверить результаты, рекурсию, разрешение методов в блоке и неверные вызовы. */
bool method_calls(FVM_ExecutionMode mode)
{
    const unsigned char factorial[] = {
        0xd1, 0x24, 2, 0xad, 0x11, 11, 0, 0, 0xd1, 0xd0, 0xd1, 0x24, 1, 0xa1, 0x44, 0, 1, 0xa2, 0x48,
        0x24, 1, 0x48
    };
    const unsigned char echo[] = {0xd1, 0x48};
    const unsigned char no_result[] = {0x47};
    const unsigned char recursive[] = {0xd0, 0xd1, 0x44, 0, 1, 0x48};
    const unsigned char code[] = {0xd0, 0x30, 0x5d, 1, 0x65, 0, 0x24, 5, 0x44, 0, 1, 0x46, 1, 1, 0x29, 0x47};
    const unsigned char unknown[] = {0xd0, 0x24, 5, 0x44, 2, 1, 0x29, 0x47};
    const unsigned char missing[] = {0xd0, 0x44, 0, 0, 0x29, 0x47};
    const unsigned char scope[] = {0x65, 0, 0x29, 0x47};
    const unsigned char missing_elements[] = {0x56, 1, 0x29, 0x47};
    const unsigned char excessive_pairs[] = {0x55, 3, 0x29, 0x47};
    const Bytes compute = method_abc(factorial, sizeof(factorial), code, sizeof(code));
    const Bytes second = method_abc(echo, sizeof(echo), code, sizeof(code));
    const Bytes image = movie(compute, &second);
    const Bytes plain_void = movie(method_abc(no_result, sizeof(no_result), code, sizeof(code)), 0);
    const Bytes looping = movie(method_abc(recursive, sizeof(recursive), code, sizeof(code)), 0);
    const Bytes invalid[] = {
        movie(method_abc(echo, sizeof(echo), unknown, sizeof(unknown)), 0),
        movie(method_abc(echo, sizeof(echo), missing, sizeof(missing)), 0),
        movie(method_abc(echo, sizeof(echo), scope, sizeof(scope)), 0),
        movie(method_abc(echo, sizeof(echo), missing_elements, sizeof(missing_elements)), 0),
        movie(method_abc(echo, sizeof(echo), excessive_pairs, sizeof(excessive_pairs)), 0),
        movie(method_abc(echo, sizeof(echo), code, sizeof(code), 1), 0)
    };
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
    {
        if (fvm_swf_inspect(&invalid[i][0], invalid[i].size(), &info) != FVM_INVALID_ARGUMENT)
        {
            std::fprintf(stderr, "Accepted invalid ABC call case %lu\n", static_cast<unsigned long>(i));
            return false;
        }
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    Trace output;
    output.image = &image;
    output.root = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return false;
    }
    const bool success =
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_load_memory(context, &image[0], image.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context, &output.root) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, trace, &output, 0) == FVM_OK &&
        fvm_movieclip_advance(context, output.root, 2) == FVM_OK &&
        output.lines.size() == 2 && output.lines[0] == "120" && output.lines[1] == "5" &&
        fvm_load_memory(context, &plain_void[0], plain_void.size()) == FVM_OK &&
        fvm_swf_root(context, &output.root) == FVM_OK &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_OK &&
        output.lines.size() == 3 && output.lines[2] == "undefined" &&
        fvm_load_memory(context, &looping[0], looping.size()) == FVM_OK &&
        fvm_swf_root(context, &output.root) == FVM_OK &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_ERROR && output.lines.size() == 3;
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!success)
    {
        std::fprintf(stderr, "ABC method playback failed after recording %lu trace lines\n",
                     static_cast<unsigned long>(output.lines.size()));
    }
    return success;
}


/* EN: In mode, access a global slot through the bottom of two joined local scope paths.
 * RU: В режиме mode обратиться к глобальному слоту через объединение двух локальных областей. */
bool global_scope_slots(FVM_ExecutionMode mode)
{
    const unsigned char code[] = {
        0x26, 0x11, 7, 0, 0,        /* Choose the script global instead of a slotless literal. */
        0x55, 0, 0x30, 0x10, 2, 0, 0,
        0xd0, 0x30,
        0x64, 0x24, 37, 0x6d, 1,  /* getglobalscope; pushbyte 37; setslot 1. */
        0x5d, 1, 0x64, 0x6c, 1, 0x4f, 1, 1, 0x47
    };
    const Bytes image = movie(initializer_abc(code, sizeof(code), false, 0, true, false, true), 0);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    Trace output;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return false;
    }
    const bool success =
        fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        first_frame(image, output, context) == FVM_OK &&
        output.lines.size() == 1 && output.lines[0] == "37";
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (!success)
    {
        std::fputs("ABC slot access through a joined global scope failed\n", stderr);
    }
    return success;
}

}


/* EN: Require complete spans and distinguish malformed ABC from unsupported execution.
 * RU: Проверить полные диапазоны и различие повреждённого ABC и недоступного исполнения. */
int main()
{
    FVM_ABCLayout layout;
    if (fvm_abc_read(program, sizeof(program), layout) != FVM_OK ||
        layout.method_count != 1 || layout.script_count != 1 || layout.body_count != 1 ||
        layout.scripts != 19 || layout.bodies != 22)
    {
        std::fputs("ABC table offsets did not match the initializer\n", stderr);
        return EXIT_FAILURE;
    }
    size_t script_offset = layout.scripts;
    unsigned long initializer = 99;
    size_t body_offset = layout.bodies;
    FVM_ABCBody body;
    if (fvm_abc_read_script(program, sizeof(program), layout.method_count, script_offset, initializer) != FVM_OK ||
        initializer != 0 || script_offset != layout.bodies - 1 ||
        fvm_abc_read_body(program, sizeof(program), layout.method_count, body_offset, body) != FVM_OK ||
        body_offset != sizeof(program) || body.method != initializer || body.max_stack != 1 || body.local_count != 1 ||
        body.initial_scope != 0 || body.max_scope != 1 || body.code_size != 1 || body.code != program + 28 ||
        body.code[0] != 0x47)
    {
        std::fputs("Could not read the initializer and its method body\n", stderr);
        return EXIT_FAILURE;
    }
    body_offset = layout.bodies;
    script_offset = layout.scripts;
    if (fvm_abc_read_body(program, sizeof(program) - 1, layout.method_count, body_offset, body) != FVM_INVALID_ARGUMENT ||
        body_offset != layout.bodies || body.code != program + 28 ||
        fvm_abc_read_script(program, layout.scripts + 1, layout.method_count, script_offset, initializer) !=
            FVM_INVALID_ARGUMENT ||
        script_offset != layout.scripts || initializer != 0)
    {
        std::fputs("Failed record reads changed the result or offset\n", stderr);
        return EXIT_FAILURE;
    }
    for (size_t size = 0; size < sizeof(program); ++size)
    {
        if (fvm_abc_read(program, size, layout) != FVM_INVALID_ARGUMENT)
        {
            std::fprintf(stderr, "Accepted a truncated ABC of %lu bytes\n", static_cast<unsigned long>(size));
            return EXIT_FAILURE;
        }
    }
    const unsigned char bad_count[] = {16, 0, 46, 0, 0xff, 0xff, 0xff, 0xff, 0x04};
    if (fvm_abc_read(bad_count, sizeof(bad_count), layout) != FVM_INVALID_ARGUMENT ||
        inspect(82, 8, 1, sizeof(program)) != FVM_OK ||
        inspect(72, 8, 0, sizeof(program)) != FVM_OK ||
        inspect(82, 8, 0, sizeof(program)) != FVM_OK ||
        inspect(82, 8, 1, sizeof(program) - 1) != FVM_INVALID_ARGUMENT ||
        inspect(82, 8, 2, sizeof(program)) != FVM_INVALID_ARGUMENT ||
        inspect(82, 0, 1, sizeof(program)) != FVM_INVALID_ARGUMENT)
    {
        std::fputs("Incorrect ABC or SWF admission result\n", stderr);
        return EXIT_FAILURE;
    }
    const unsigned char symbols[] = {2, 0, 0, 0, 'd', 'e', 'm', 'o', '.', 'M', 0, 4, 0, 'S', 0};
    FVM_SWFDocument document;
    if (fvm_swf_document_tag(FVM_SWF_TAG_SYMBOL_CLASS, 9, symbols, sizeof(symbols), true, document) != FVM_INVALID_ARGUMENT ||
        fvm_swf_symbol_classes(symbols, sizeof(symbols) - 1, document) != FVM_INVALID_ARGUMENT ||
        document.root_class ||
        fvm_swf_symbol_classes(symbols, sizeof(symbols), document) != FVM_OK ||
        !document.root_class || std::strcmp(document.root_class, "demo.M") != 0 ||
        inspect(82, 8, 1, sizeof(program), symbols, sizeof(symbols)) != FVM_INVALID_ARGUMENT ||
        inspect(82, 8, 1, sizeof(program), symbols, sizeof(symbols) - 1) != FVM_INVALID_ARGUMENT)
    {
        std::fputs("Incorrect SymbolClass parsing or SWF admission result\n", stderr);
        return EXIT_FAILURE;
    }
    return playback(9) && playback(10) && method_calls(FVM_EXECUTION_INTERPRETER) && method_calls(FVM_EXECUTION_JIT) &&
        global_scope_slots(FVM_EXECUTION_INTERPRETER) && global_scope_slots(FVM_EXECUTION_JIT) ?
        EXIT_SUCCESS : EXIT_FAILURE;
}
