/* Copyright (c) 2026 bhgv
 * EN: Play independent Flex SWF 9 interface films and reject malformed ABC graphs.
 * RU: Запускать независимые фильмы SWF 9 с интерфейсами Flex и отклонять повреждённые графы ABC.
 */
#include "avm2_fixture.hpp"
#include "flashvm/jit.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "../src/avm2/abc.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/reader.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

enum Variant
{
    InterfaceCycle,    /* An interface extends itself. */
    ClassAsInterface,  /* A class lists a class in its implements table. */
    InterfaceAsBase,   /* A concrete class extends an interface. */
    ZeroInterface,     /* A declared interface is the reserved name zero. */
    WrongSignature     /* The declared result disagrees with the implementation. */
};


/* EN: Read copied Flex fixture bytes from an ordinary file path.
 * RU: Прочитать тестовый файл Flex по обычному пути. */
Bytes read_swf(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}


/* EN: Find the first DoABC payload in the uncompressed fixture.
 * RU: Найти первый блок DoABC в несжатом тестовом фильме. */
bool abc_payload(const Bytes &swf, size_t &first, size_t &size)
{
    if (swf.size() < 15 || std::memcmp(&swf[0], "FWS", 3))
    {
        return false;
    }
    size_t cursor = 12 + (5 + 4 * (swf[8] >> 3) + 7) / 8;
    while (cursor + 2 <= swf.size())
    {
        const unsigned int tag = swf[cursor] | (swf[cursor + 1] << 8);
        cursor += 2;
        size_t length = tag & 63;
        if (length == 63)
        {
            if (swf.size() - cursor < 4)
            {
                return false;
            }
            length = 0;
            for (unsigned int i = 0; i < 4; ++i)
            {
                length |= static_cast<size_t>(swf[cursor++]) << (8 * i);
            }
        }
        if (length > swf.size() - cursor)
        {
            return false;
        }
        if (tag >> 6 == 82 && length > 4)
        {
            const size_t end = cursor + length;
            first = cursor + 4;
            while (first < end && swf[first])
            {
                ++first;
            }
            if (first < end)
            {
                size = end - ++first;
                return true;
            }
            return false;
        }
        cursor += length;
    }
    return false;
}


/* EN: Overwrite a U30 without changing the layout of the compiled fixture.
 * RU: Перезаписать U30, сохраняя раскладку скомпилированного фильма. */
bool replace_number(unsigned char *data, size_t size, size_t offset, unsigned long replacement)
{
    unsigned long original;
    FVM_ABCReader reader(data, size, offset);
    Bytes value;
    u30(value, replacement);
    if (!reader.number(original) || reader.offset() - offset != value.size() || original == replacement)
    {
        return false;
    }
    std::memcpy(data + offset, &value[0], value.size());
    return true;
}


/* EN: Break one selected interface invariant in the optimized Flex output.
 * RU: Нарушить одно свойство интерфейса в оптимизированном выводе Flex. */
bool corrupt(Bytes &swf, Variant variant)
{
    size_t first, size;
    if (!abc_payload(swf, first, size))
    {
        return false;
    }
    unsigned char *data = &swf[first];
    FVM_ABCLayout layout;
    if (fvm_abc_read(data, size, layout) != FVM_OK)
    {
        return false;
    }
    size_t cursor = layout.instances;
    unsigned long interface_name = 0;
    for (unsigned long i = 0; i < layout.class_count; ++i)
    {
        const size_t start = cursor;
        FVM_ABCInstance instance;
        if (fvm_abc_read_instance(data, size, cursor, instance) != FVM_OK)
        {
            return false;
        }
        const bool interface_type = (instance.flags & FVM_ABC_INSTANCE_INTERFACE) != 0;
        if (interface_type)
        {
            interface_name = instance.name;
        }
        if (variant == InterfaceCycle && interface_type && instance.interfaces)
        {
            return replace_number(data, size, instance.interface_names, instance.name);
        }
        if (!interface_type && instance.interfaces)
        {
            if (variant == ClassAsInterface || variant == ZeroInterface)
            {
                return replace_number(data, size, instance.interface_names, variant == ZeroInterface ? 0 : instance.name);
            }
            if (variant == InterfaceAsBase)
            {
                FVM_ABCReader base(data, size, start);
                unsigned long ignored;
                return interface_name && base.number(ignored) && replace_number(data, size, base.offset(), interface_name);
            }
        }
        if (variant == WrongSignature && interface_type && !instance.interfaces && instance.trait_count)
        {
            size_t trait_at = instance.traits;
            FVM_ABCTrait trait;
            if (fvm_abc_read_trait(data, size, trait_at, trait) != FVM_OK || trait.target >= layout.method_count)
            {
                return false;
            }
            size_t method_at = layout.methods;
            for (unsigned long j = 0; j < trait.target; ++j)
            {
                FVM_ABCMethod skipped;
                if (fvm_abc_read_method(data, size, method_at, skipped) != FVM_OK)
                {
                    return false;
                }
            }
            FVM_ABCReader types(data, size, method_at);
            unsigned long parameters;
            return types.number(parameters) && replace_number(data, size, types.offset(), 0);
        }
    }
    return false;
}


/* EN: Verify exact trace and that rejected ABC leaves the current movie in place.
 * RU: Сверить точный вывод и проверить, что отклонённый ABC сохраняет текущий фильм. */
bool playback(FVM_Context *context, const Bytes &swf, bool negative)
{
    Trace output;
    const FVM_Result result = first_frame(swf, output, context);
    if (result != FVM_OK || output.lines.size() != 1 ||
        output.lines[0] != "interface 46 28 true true true false true true")
    {
        std::fprintf(stderr, "Interface playback returned %d\n", result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
        return false;
    }
    if (negative)
    {
        const Variant variants[] = {InterfaceCycle, ClassAsInterface, InterfaceAsBase, ZeroInterface, WrongSignature};
        for (size_t i = 0; i < sizeof(variants) / sizeof(*variants); ++i)
        {
            Bytes broken(swf);
            FVM_Object *root = 0;
            if (!corrupt(broken, variants[i]) ||
                fvm_load_memory(context, &broken[0], broken.size()) != FVM_INVALID_ARGUMENT ||
                fvm_swf_root(context, &root) != FVM_OK || root != output.root)
            {
                std::fprintf(stderr, "Invalid interface variant %lu changed the movie\n", static_cast<unsigned long>(i));
                return false;
            }
        }
    }
    return fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_OK && output.lines.size() == 1;
}


/* EN: Run both external layouts in mode and require actual interpreter or native entries.
 * RU: Запустить обе внешние раскладки в mode и проверить фактические входы нужного исполнителя. */
bool run(const Bytes &together, const Bytes &separate, FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        playback(context, together, true) && playback(context, separate, false) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries >= 24 && stats.compiled_bodies >= 20 :
            stats.native_entries == 0 && stats.interpreter_entries >= 24);
    if (context)
    {
        fvm_context_destroy(context);
    }
    if (runtime)
    {
        fvm_runtime_destroy(runtime);
    }
    if (!ok)
    {
        std::fprintf(stderr, "Interface test failed in mode %d (%s)\n", mode, fvm_jit_backend_name());
    }
    return ok;
}
}


/* EN: Compare both compiler layouts and execution modes, including rejected movies.
 * RU: Сравнить обе раскладки компилятора и режимы исполнения, включая отклонённые фильмы. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        return EXIT_FAILURE;
    }
    const Bytes together = read_swf(argv[1]);
    const Bytes separate = read_swf(argv[2]);
    if (together.empty() || separate.empty() || !run(together, separate, FVM_EXECUTION_INTERPRETER) ||
        !run(together, separate, FVM_EXECUTION_JIT))
    {
        return EXIT_FAILURE;
    }
    std::printf("AVM2 interfaces passed on %s%s\n", fvm_jit_backend_name(),
        fvm_jit_available() ? " in the interpreter and emitted code" : " with interpreter fallback");
    return EXIT_SUCCESS;
}
