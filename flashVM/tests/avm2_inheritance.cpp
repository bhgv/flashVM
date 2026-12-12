/* Copyright (c) 2026 bhgv
 * EN: Verify authored inheritance, protected dispatch, accessors and typed references with Flex.
 * RU: Проверить наследование, защищённые методы, аксессоры и ссылочные типы на фильмах Flex.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc.hpp"
#include "../src/avm2/class_layout.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/instance.hpp"
#include "../src/avm2/reader.hpp"
#include "../src/core/runtime.hpp"
#include "../src/standard/movieclip_storage.hpp"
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
    Cycle,           /* A class names itself as its base. */
    FinalBase,       /* Another class already inherits from this final class. */
    MissingOverride, /* A method claims an inherited name without override. */
    WrongSuperArity  /* The derived constructor passes too many arguments. */
};

struct ABC
{
    size_t start;         /* First byte after the DoABC flags and name. */
    size_t size;          /* Exact ABC size within the SWF tag. */
    FVM_ABCLayout layout;  /* Structural ABC offsets. */
};


/* EN: Read exact Flex output as a fixture. RU: Прочитать исходный вывод Flex для проверки. */
Bytes read_swf(const char *path)
{
    std::ifstream file(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}


/* EN: Decode the SWF little-endian tag length from a bounded range.
 * RU: Прочитать длину тега SWF little-endian из проверенного диапазона. */
unsigned long little(const Bytes &image, size_t offset, size_t width)
{
    unsigned long value = 0;
    for (size_t i = 0; i < width; ++i)
    {
        value |= static_cast<unsigned long>(image[offset + i]) << (8 * i);
    }
    return value;
}


/* EN: Return the first tag position in an uncompressed test SWF.
 * RU: Вернуть положение первого тега несжатого тестового SWF. */
size_t tags_start(const Bytes &image)
{
    return image.size() >= 15 && image[0] == 'F' && image[3] == 9 ?
        8 + (5 + 4 * (image[8] >> 3) + 7) / 8 + 4 : image.size();
}


/* EN: Read one bounded SWF tag and advance at to its next boundary.
 * RU: Прочитать ограниченный тег SWF и продвинуть at к следующей границе. */
bool take_tag(const Bytes &image, size_t &at, unsigned long &id, size_t &start)
{
    if (at > image.size() || image.size() - at < 2)
    {
        return false;
    }
    const unsigned long tag = little(image, at, 2);
    at += 2;
    unsigned long length = tag & 63U;
    if (length == 63)
    {
        if (image.size() - at < 4)
        {
            return false;
        }
        length = little(image, at, 4);
        at += 4;
    }
    if (length > image.size() - at)
    {
        return false;
    }
    id = tag >> 6;
    start = at;
    at += length;
    return true;
}


/* EN: Locate the single optimized DoABC that declares the authored hierarchy.
 * RU: Найти оптимизированный DoABC с объявлениями авторской иерархии. */
bool locate_abc(const Bytes &image, ABC &abc)
{
    size_t at = tags_start(image), start;
    unsigned long id;
    while (take_tag(image, at, id, start))
    {
        if (id == 82 && at - start > 4)
        {
            size_t code = start + 4;
            while (code < at && image[code])
            {
                ++code;
            }
            if (code < at)
            {
                abc.start = code + 1;
                abc.size = at - abc.start;
                if (fvm_abc_read(&image[abc.start], abc.size, abc.layout) == FVM_OK && abc.layout.class_count >= 5)
                {
                    return true;
                }
            }
        }
    }
    return false;
}


/* EN: Place a two-frame sprite bound to the existing derived class in the compiled film.
 * RU: Разместить двухкадровый спрайт с производным классом в скомпилированном фильме. */
Bytes with_placement(const Bytes &original)
{
    const size_t first = tags_start(original);
    if (first >= original.size())
    {
        return Bytes();
    }
    size_t at = first, start;
    unsigned long id;
    Bytes image(original.begin(), original.begin() + first);
    bool placed = false;
    while (take_tag(original, at, id, start))
    {
        if (id != 76)
        {
            tag(image, static_cast<unsigned int>(id), &original[0] + start, at - start);
            continue;
        }
        if (placed || at - start < 2 || little(original, start, 2) != 1)
        {
            return Bytes();
        }
        const unsigned char sprite_header[] = {7, 0, 2, 0}; /* Character 7 with two ShowFrame tags. */
        Bytes sprite(sprite_header, sprite_header + sizeof(sprite_header));
        tag(sprite, 1);
        tag(sprite, 1);
        tag(sprite, 0);
        tag(image, 39, &sprite[0], sprite.size());
        Bytes symbols(original.begin() + start, original.begin() + at);
        symbols[0] = 2;
        symbols.push_back(7);
        symbols.push_back(0);
        const char class_name[] = "demo.TunedGauge";
        symbols.insert(symbols.end(), class_name, class_name + sizeof(class_name));
        tag(image, 76, &symbols[0], symbols.size());
        const unsigned char placement[] = {0x26, 1, 0, 7, 0, 0, 'g', 'a', 'u', 'g', 'e', 0};
        tag(image, 26, placement, sizeof(placement));
        placed = true;
    }
    if (!placed || at != original.size())
    {
        return Bytes();
    }
    for (unsigned int i = 0; i < 4; ++i)
    {
        image[4 + i] = static_cast<unsigned char>(image.size() >> (8 * i));
    }
    return image;
}


/* EN: Mutate one existing trait flag without changing the ABC record width.
 * RU: Изменить флаг существующего члена с сохранением ширины записи ABC. */
bool clear_override(Bytes &image, const ABC &abc, const FVM_ABCInstance &instance)
{
    const unsigned char *data = &image[abc.start];
    size_t at = instance.traits;
    for (unsigned long i = 0; i < instance.trait_count; ++i)
    {
        FVM_ABCReader prefix(data, abc.size, at);
        FVM_ABCTrait trait;
        unsigned long name;
        if (!prefix.number(name) || fvm_abc_read_trait(data, abc.size, at, trait) != FVM_OK)
        {
            return false;
        }
        if (trait.flags & FVM_ABC_TRAIT_OVERRIDE)
        {
            image[abc.start + prefix.offset()] &= static_cast<unsigned char>(~FVM_ABC_TRAIT_OVERRIDE);
            return true;
        }
    }
    return false;
}


/* EN: Change the count immediately following the compiled constructor's super opcode.
 * RU: Изменить число аргументов за инструкцией super в скомпилированном конструкторе. */
bool corrupt_super(Bytes &image, const ABC &abc, unsigned long method)
{
    const unsigned char *data = &image[abc.start];
    size_t at = abc.layout.bodies;
    for (unsigned long i = 0; i < abc.layout.body_count; ++i)
    {
        FVM_ABCBody body;
        if (fvm_abc_read_body(data, abc.size, abc.layout.method_count, at, body) != FVM_OK)
        {
            return false;
        }
        if (body.method != method)
        {
            continue;
        }
        for (size_t code = 0; code + 1 < body.code_size; ++code)
        {
            if (body.code[code] == fvm_avm2::ConstructSuper && body.code[code + 1] == 1)
            {
                image[abc.start + (body.code - data) + code + 1] = 2;
                return true;
            }
        }
    }
    return false;
}


/* EN: Derive one structurally intact, semantically invalid film from the original output.
 * RU: Получить структурно целый SWF с ошибочной семантикой из исходного фильма. */
Bytes malformed(const Bytes &original, Variant variant)
{
    ABC abc;
    if (!locate_abc(original, abc))
    {
        return Bytes();
    }
    Bytes image(original);
    const unsigned char *data = &image[abc.start];
    std::vector<FVM_ABCInstance> classes;
    std::vector<size_t> offsets;
    size_t at = abc.layout.instances;
    for (unsigned long i = 0; i < abc.layout.class_count; ++i)
    {
        FVM_ABCInstance instance;
        offsets.push_back(at);
        if (fvm_abc_read_instance(data, abc.size, at, instance) != FVM_OK)
        {
            return Bytes();
        }
        classes.push_back(instance);
    }
    for (size_t derived = 0; derived < classes.size(); ++derived)
    {
        for (size_t base = 0; base < classes.size(); ++base)
        {
            if (classes[derived].base != classes[base].name)
            {
                continue;
            }
            if (variant == MissingOverride && clear_override(image, abc, classes[derived]))
            {
                return image;
            }
            if (variant == WrongSuperArity && corrupt_super(image, abc, classes[derived].initializer))
            {
                return image;
            }
            FVM_ABCReader reader(data, abc.size, offsets[base]);
            unsigned long name, previous;
            if (!reader.number(name))
            {
                return Bytes();
            }
            const size_t start = reader.offset();
            if (!reader.number(previous))
            {
                return Bytes();
            }
            if (variant == Cycle)
            {
                Bytes encoded;
                u30(encoded, name);
                if (encoded.size() == reader.offset() - start)
                {
                    for (size_t i = 0; i < encoded.size(); ++i)
                    {
                        image[abc.start + start + i] = encoded[i];
                    }
                    return image;
                }
            }
            else if (variant == FinalBase)
            {
                image[abc.start + reader.offset()] |= FVM_ABC_INSTANCE_FINAL;
                return image;
            }
        }
    }
    return Bytes();
}


/* EN: Verify a reference held by the document even after an explicit collection.
 * RU: Проверить удерживаемую документом ссылку после явной сборки мусора. */
bool retained_after_collection(FVM_Context *context, FVM_Object *root)
{
    if (fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    FVM_Object *content = root->resource_result.object;
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2_bound_domain(content));
    if (!movie)
    {
        return false;
    }
    const fvm_avm2::Instance document = fvm_avm2::instance(*movie, fvm_movieclip_storage::object(root));
    if (!document.storage || document.index != movie->document_class)
    {
        return false;
    }
    const fvm_avm2::Class &klass = movie->classes[document.index];
    if (klass.hierarchy_depth != 3 || klass.instance.field_count != 1)
    {
        return false;
    }
    FVM_Value saved;
    if (fvm_avm2::read_field(*movie, document.storage, klass.instance.first_field, saved) != FVM_OK)
    {
        return false;
    }
    const fvm_avm2::Instance child = fvm_avm2::instance(*movie, saved);
    return child.storage && child.index == klass.base_class && saved.object != root;
}


/* EN: Verify constructor order, virtual calls and base access on both kinds of instance.
 * RU: Проверить порядок конструкторов, виртуальные вызовы и базовый доступ на обоих видах экземпляра. */
bool playback(FVM_Context *context, const Bytes &image, bool negative, bool placed = false)
{
    const char *const expected[] = {
        "base 6 8", "derived 20", "base 11 13", "derived 20", "base 31 33", "derived 20",
        "document 6 35 28 8", "first 11 42 29", "second 31 87 53", "typed true false", "plain 112 22 true null"
    };
    std::vector<std::string> lines(expected, expected + sizeof(expected) / sizeof(*expected));
    if (placed)
    {
        lines.insert(lines.begin(), "derived 20");
        lines.insert(lines.begin(), "base 5 7");
    }
    Trace output;
    const FVM_Result result = first_frame(image, output, context);
    if (result != FVM_OK || output.lines != lines)
    {
        std::fprintf(stderr, "Inherited movie returned %d\n", result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "trace: %s\n", output.lines[i].c_str());
        }
        return false;
    }
    if (placed)
    {
        FVM_Value child;
        FVM_MovieClipPlaybackInfo playback;
        playback.struct_size = sizeof(playback);
        if (fvm_object_get(context, output.root, "gauge", &child) != FVM_OK || child.type != FVM_VALUE_OBJECT ||
            fvm_movieclip_get_playback_info(context, child.object, &playback) != FVM_OK || playback.total_frames != 2)
        {
            return false;
        }
    }
    if (negative)
    {
        const Variant cases[] = {Cycle, FinalBase, MissingOverride, WrongSuperArity};
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
        {
            const Bytes broken = malformed(image, cases[i]);
            FVM_Object *root = 0;
            if (broken.empty() || fvm_load_memory(context, &broken[0], broken.size()) != FVM_INVALID_ARGUMENT ||
                fvm_swf_root(context, &root) != FVM_OK || root != output.root)
            {
                std::fprintf(stderr, "Inheritance negative case %lu did not reject before replacing the root\n",
                             static_cast<unsigned long>(i));
                return false;
            }
        }
    }
    const size_t seen = output.lines.size();
    return retained_after_collection(context, output.root) &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_OK && output.lines.size() == seen;
}
}


/* EN: Run both external ABC layouts and confirm interpreter and native entries.
 * RU: Запустить обе раскладки ABC и проверить входы интерпретатора и машинного кода. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        return EXIT_FAILURE;
    }
    const Bytes together = read_swf(argv[1]), separate = read_swf(argv[2]);
    const Bytes placed = with_placement(together);
    if (together.empty() || separate.empty() || placed.empty())
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes); ++i)
    {
        FVM_Config config;
        FVM_Runtime *runtime = 0;
        FVM_Context *context = 0;
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
            fvm_context_create(runtime, &context) == FVM_OK && fvm_execution_set_mode(context, modes[i], 0) == FVM_OK &&
            playback(context, together, true) && playback(context, separate, false) &&
            playback(context, placed, false, true) &&
            fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (modes[i] == FVM_EXECUTION_JIT && fvm_jit_available() ?
                stats.native_entries >= 45 && stats.compiled_bodies >= 30 : !stats.native_entries && stats.interpreter_entries >= 45);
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
            std::fprintf(stderr, "AVM2 inheritance failed in mode %d (%s)\n", modes[i], fvm_jit_backend_name());
            return EXIT_FAILURE;
        }
    }
    std::printf("AVM2 inheritance passed on %s%s\n", fvm_jit_backend_name(),
        fvm_jit_available() ? " in the interpreter and emitted code" : " with interpreter fallback");
    return EXIT_SUCCESS;
}
