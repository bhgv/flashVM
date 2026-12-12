/* Copyright (c) 2026 bhgv
 * EN: Exercise linked MovieClip construction, isolated fields and timeline replacement.
 * RU: Проверить создание связанных MovieClip, независимые поля и замену на таймлайне.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/avm1/display_property_ids.h"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/instance.hpp"
#include "../src/standard/movieclip_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

enum Variant
{
    Valid,          /* Two placements followed by a move and a replacement. */
    MissingClass,   /* A dictionary symbol refers to an undeclared class. */
    Duplicate,      /* The same symbol and class pair occurs twice. */
    MissingSymbol,  /* A class name refers to an undefined character ID. */
    LegacyAction,   /* An AVM1 DoAction appears in an otherwise valid sprite. */
    LegacyEvents    /* A nested PlaceObject2 admits an AVM1 clip-actions flag. */
};

const unsigned int BadgeId = 7; /* Test character linked to demo.Badge. */
const unsigned int InnerId = 8; /* Unlinked child inside each Badge timeline. */


/* EN: Append a little-endian UI16 in the test SWF stream.
 * RU: Дописать UI16 в порядке little-endian в тестовый поток SWF. */
void word(Bytes &bytes, unsigned long value)
{
    bytes.push_back(static_cast<unsigned char>(value));
    bytes.push_back(static_cast<unsigned char>(value >> 8));
}


/* EN: Read a little-endian length or tag ID from an already bounded fixture.
 * RU: Прочитать длину или ID тега из проверенных границ тестового файла. */
unsigned long little(const Bytes &bytes, size_t offset, size_t count)
{
    unsigned long value = 0;
    for (size_t i = 0; i < count; ++i)
    {
        value |= static_cast<unsigned long>(bytes[offset + i]) << (8 * i);
    }
    return value;
}


/* EN: Append value's most significant selected bit first, as required by SWF MATRIX.
 * RU: Дописать выбранные биты value, начиная со старшего, по формату MATRIX. */
void bits(Bytes &bytes, size_t &bit, unsigned long value, unsigned int width)
{
    for (unsigned int i = width; i > 0; --i, ++bit)
    {
        if (!(bit % 8))
        {
            bytes.push_back(0);
        }
        if (value & (1UL << (i - 1)))
        {
            bytes.back() |= static_cast<unsigned char>(1U << (7 - bit % 8));
        }
    }
}


/* EN: Encode one translation and optional named placement. ID zero only moves an existing clip.
 * RU: Закодировать перенос и необязательное имя. Нулевой ID перемещает существующий клип. */
void place(Bytes &swf, unsigned int depth, unsigned int id, unsigned int x, const char *name, bool actions = false)
{
    const unsigned int flags = 0x04U | (id ? 0x02U : 0x01U) | (name ? 0x20U : 0U) | (actions ? 0x80U : 0U);
    Bytes payload(1, static_cast<unsigned char>(flags));
    word(payload, depth);
    if (id)
    {
        word(payload, id);
    }
    size_t bit = 0;
    bits(payload, bit, 0, 2);          /* No scale or rotation in the authored pose. */
    bits(payload, bit, 12, 5);         /* Signed translations occupy twelve bits each. */
    bits(payload, bit, x * 20UL, 12);   /* Convert x pixels to twips. */
    bits(payload, bit, 0, 12);
    if (name)
    {
        payload.insert(payload.end(), name, name + std::strlen(name) + 1);
    }
    tag(swf, 26, &payload[0], payload.size());
}


/* EN: Author the two library symbols, with a nested clip inside each Badge instance.
 * RU: Создать два символа словаря с вложенным клипом внутри каждого экземпляра Badge. */
void define_symbols(Bytes &swf, Variant variant)
{
    Bytes inner;
    word(inner, InnerId);
    word(inner, 0); /* An End-only library symbol still has one effective frame when placed. */
    tag(inner, 0);
    tag(swf, 39, &inner[0], inner.size());

    Bytes badge;
    word(badge, BadgeId);
    word(badge, 2);
    place(badge, 1, InnerId, 2, "inner", variant == LegacyEvents);
    if (variant == LegacyAction)
    {
        const unsigned char code[] = {0};
        tag(badge, 12, code, sizeof(code));
    }
    tag(badge, 1);
    const unsigned char inner_depth[] = {1, 0};
    tag(badge, 28, inner_depth, sizeof(inner_depth));
    tag(badge, 1);
    tag(badge, 0);
    tag(swf, 39, &badge[0], badge.size());
}


/* EN: Insert authored timeline tags around externally compiled ABC and the original root binding.
 * RU: Добавить авторские теги вокруг ABC внешней компиляции и исходной привязки корня. */
Bytes authored(const Bytes &compiled, Variant variant)
{
    if (compiled.size() < 15 || compiled[0] != 'F' || compiled[3] != 9)
    {
        return Bytes();
    }
    const size_t start = 8 + (5 + 4 * (compiled[8] >> 3) + 7) / 8 + 4;
    if (start > compiled.size())
    {
        return Bytes();
    }
    Bytes swf(compiled.begin(), compiled.begin() + start);
    swf[start - 2] = 2;
    size_t pos = start;
    bool linked = false;
    while (compiled.size() - pos >= 2)
    {
        const size_t first = pos;
        const unsigned long header = little(compiled, pos, 2);
        pos += 2;
        const unsigned int type = header >> 6;
        size_t size = header & 63U;
        if (size == 63)
        {
            if (compiled.size() - pos < 4)
            {
                return Bytes();
            }
            size = little(compiled, pos, 4);
            pos += 4;
        }
        if (size > compiled.size() - pos)
        {
            return Bytes();
        }
        if (type == 76 && size > 4 && little(compiled, pos, 2) == 1 && !linked)
        {
            define_symbols(swf, variant);
            Bytes classes(compiled.begin() + pos, compiled.begin() + pos + size);
            classes[0] = variant == Duplicate ? 3 : 2;
            const char *name = variant == MissingClass ? "demo.Other" : "demo.Badge";
            const size_t length = std::strlen(name) + 1;
            for (unsigned int i = 1; i < classes[0]; ++i)
            {
                word(classes, variant == MissingSymbol ? BadgeId + InnerId : BadgeId);
                classes.insert(classes.end(), name, name + length);
            }
            tag(swf, 76, &classes[0], classes.size());
            linked = true;
        }
        else if (type != 1 && type != 0)
        {
            swf.insert(swf.end(), compiled.begin() + first, compiled.begin() + pos + size);
        }
        pos += size;
    }
    if (!linked)
    {
        return Bytes();
    }
    place(swf, 1, BadgeId, 10, "first");
    place(swf, 2, BadgeId, 20, "second");
    tag(swf, 1);
    place(swf, 1, 0, 15, 0);
    const unsigned char second_depth[] = {2, 0};
    tag(swf, 28, second_depth, sizeof(second_depth));
    place(swf, 2, BadgeId, 30, "second");
    tag(swf, 1);
    tag(swf, 0);
    for (size_t i = 0; i < 4; ++i)
    {
        swf[4 + i] = static_cast<unsigned char>(swf.size() >> (8 * i));
    }
    return swf;
}


/* EN: Read one emitted compiler output from its registered test path.
 * RU: Прочитать результат компиляции по зарегистрированному пути теста. */
Bytes read_swf(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}


/* EN: Read the actual native clip object held by a named authored depth.
 * RU: Прочитать нативный клип, удерживаемый именованной авторской глубиной. */
FVM_Object *child(FVM_Context *context, FVM_Object *parent, const char *name)
{
    FVM_Value value;
    if (!parent || fvm_object_get(context, parent, name, &value) != FVM_OK || value.type != FVM_VALUE_OBJECT)
    {
        return 0;
    }
    return value.object;
}


/* [GC:] EN: Verify that a separate, detached object remains reachable through a class field.
 * RU: Проверить достижимость отсоединённого объекта через поле класса. */
bool retained_child(FVM_Context *context, FVM_Object *root, FVM_Object *owner, FVM_Object *expected)
{
    if (std::find(context->objects.begin(), context->objects.end(), expected) == context->objects.end())
    {
        return false;
    }
    const FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    if (!movie)
    {
        return false;
    }
    const fvm_avm2::Instance instance = fvm_avm2::instance(*movie, fvm_movieclip_storage::object(owner));
    if (!instance.storage)
    {
        return false;
    }
    typedef fvm_detail::map<fvm_avm2::TraitKey, fvm_avm2::ClassTraits> Members;
    const Members &members = movie->classes[instance.index].instance.members;
    const char name[] = "descendant";
    for (Members::const_iterator i = members.begin(); i != members.end(); ++i)
    {
        if (i->second.read.binding == fvm_avm2::SlotBinding && i->first.length == sizeof(name) - 1 &&
            !std::memcmp(i->first.text, name, sizeof(name) - 1))
        {
            FVM_Value field;
            return fvm_avm2::read_field(*movie, instance.storage, i->second.read.target, field) == FVM_OK &&
                field.type == FVM_VALUE_OBJECT && field.object == expected;
        }
    }
    return false;
}


/* EN: Verify constructor order, isolated values, the authored child tree and unchanged identity on move.
 * RU: Проверить порядок конструкторов, независимые значения, дерево и идентичность при перемещении. */
bool playback(FVM_Context *context, const Bytes &compiled)
{
    const Bytes valid = authored(compiled, Valid);
    const char *const expected[] = {"badge 10 2 4 3", "badge 20 2 4 3", "placed 15 5", "badge 0 2 4 3", "detached 14 2 5"};
    if (valid.empty())
    {
        return false;
    }
    Trace output;
    const FVM_Result started = first_frame(valid, output, context);
    if (started != FVM_OK || output.lines != std::vector<std::string>(expected, expected + 5))
    {
        std::fprintf(stderr, "Authored class playback returned %d\n", started);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "trace: %s\n", output.lines[i].c_str());
        }
        return false;
    }
    const Variant denied[] = {MissingClass, Duplicate, MissingSymbol, LegacyAction, LegacyEvents};
    const FVM_Result statuses[] = {FVM_INVALID_ARGUMENT, FVM_INVALID_ARGUMENT, FVM_INVALID_ARGUMENT,
                                    FVM_UNSUPPORTED, FVM_UNSUPPORTED};
    for (size_t i = 0; i < sizeof(denied) / sizeof(*denied); ++i)
    {
        const Bytes broken = authored(compiled, denied[i]);
        FVM_Object *active = 0;
        if (broken.empty() || fvm_load_memory(context, &broken[0], broken.size()) != statuses[i] ||
            fvm_swf_root(context, &active) != FVM_OK || active != output.root)
        {
            std::fprintf(stderr, "Invalid symbol case %lu replaced the active movie\n", static_cast<unsigned long>(i));
            return false;
        }
    }
    FVM_Object *first = child(context, output.root, "first"), *second = child(context, output.root, "second");
    FVM_Object *inner = child(context, first, "inner");
    FVM_Object *other = child(context, second, "inner");
    FVM_Value x;
    FVM_MovieClipPlaybackInfo local;
    local.struct_size = sizeof(local);
    return first && second && first != second && inner && other && inner != other &&
        fvm_gc_collect(context, 0) == FVM_OK && fvm_movieclip_advance(context, output.root, 1) == FVM_OK &&
        child(context, output.root, "first") == first && !child(context, first, "inner") &&
        fvm_gc_collect(context, 0) == FVM_OK && retained_child(context, output.root, first, inner) &&
        child(context, output.root, "second") != second &&
        fvm_movieclip_get_action_property(context, first, FVM_AVM1_PROPERTY_X, &x) == FVM_OK && x.number == 15 &&
        fvm_movieclip_get_playback_info(context, first, &local) == FVM_OK && local.frame == 2 &&
        output.lines.size() == 6 && output.lines.back() == "badge 30 2 4 3";
}
}


/* EN: Run both external ABC layouts in fresh contexts with both execution modes.
 * RU: Запустить обе раскладки внешнего ABC в новых контекстах и обоих режимах. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        std::fputs("Expected both Flex SymbolMovie builds\n", stderr);
        return EXIT_FAILURE;
    }
    const Bytes fixtures[] = {read_swf(argv[1]), read_swf(argv[2])};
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
            playback(context, fixtures[0]) && playback(context, fixtures[1]) && fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (modes[i] == FVM_EXECUTION_JIT && fvm_jit_available() ? stats.native_entries >= 20 && stats.compiled_bodies >= 14 :
                !stats.native_entries && stats.interpreter_entries >= 20);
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
            std::fprintf(stderr, "Linked symbols failed in execution mode %d (%s)\n", modes[i], fvm_jit_backend_name());
            return EXIT_FAILURE;
        }
    }
    std::printf("Linked symbols passed on %s%s\n", fvm_jit_backend_name(),
        fvm_jit_available() ? " in the interpreter and emitted code" : " with interpreter fallback");
    return EXIT_SUCCESS;
}
