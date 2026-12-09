/* Copyright (c) 2026 bhgv
 * EN: Test ABC link visibility, original Flex output and independent loaded movie lifetimes.
 * RU: Проверить видимость связей ABC, оригинальные файлы Flex и время жизни загружаемых фильмов.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "../src/core/runtime.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

enum ScriptKind
{
    Consumer,      /* Eager lookup, write and call across ABC blocks. */
    Provider,      /* Lazy provider of a package slot and a method. */
    Dormant,       /* Unreferenced lazy script with its own private slot. */
    PrivateAccess, /* Invalid attempt to read another ABC's private name. */
    CycleStart,    /* Eager script that triggers a provider from its own initializer. */
    CycleProvider  /* Lazy script that reads CycleStart's still-default slot. */
};


enum Layout
{
    SameFrame,       /* All ABC blocks are visible when the consumer runs. */
    LaterFrame,      /* The required declaration is registered one frame too late. */
    DuplicateName,   /* Two ABC blocks declare the same public QName. */
    InternalPackage, /* Public and internal variants with identical spelling coexist. */
    Cycle            /* Two initializers refer to one another. */
};


/* EN: Build an ABC with the supplied role and namespace kind for package demo.
 * RU: Собрать ABC заданной роли и вида пространства пакета demo. */
Bytes abc(ScriptKind kind, unsigned char package)
{
    const unsigned char pools[] = {16, 0, 46, 0, 3, 17, 5, 0, 0};
    Bytes program(pools, pools + sizeof(pools));
    const char *texts[] = {"trace", "void", "int", "demo", "private", "count", "bump", "hidden", "unused", "cycle"};
    u30(program, sizeof(texts) / sizeof(*texts) + 1);
    for (size_t i = 0; i < sizeof(texts) / sizeof(*texts); ++i)
    {
        string(program, texts[i]);
    }
    const unsigned char names[] = {
        4, 0x16, 0, package, 4, 0x05, 5, 0, 9,
        0x07, 1, 1, 0x07, 1, 2, 0x07, 1, 3,
        0x07, 2, 6, 0x07, 2, 7, 0x07, 3, 8, 0x07, 2, 9, 0x07, 2, 10
    };
    program.insert(program.end(), names, names + sizeof(names));
    const bool provider = kind == Provider;
    program.push_back(provider ? 2 : 1);
    const unsigned char signatures[] = {0, 2, 0, 0, 0, 3, 0, 0};
    program.insert(program.end(), signatures, signatures + (provider ? 8 : 4));
    const unsigned char declarations[] = {0, 0, 1, 0}; /* Metadata, classes, script count and initializer. */
    program.insert(program.end(), declarations, declarations + sizeof(declarations));
    if (provider)
    {
        const unsigned char traits[] = {3, 4, 0, 1, 3, 1, 0x03, 6, 0, 2, 3, 2, 0x03, 5, 1, 0, 1};
        program.insert(program.end(), traits, traits + sizeof(traits));
    }
    else if (kind == Dormant)
    {
        const unsigned char traits[] = {2, 6, 0, 1, 3, 1, 0x03, 7, 0, 2, 3, 0};
        program.insert(program.end(), traits, traits + sizeof(traits));
    }
    else if (kind == CycleStart)
    {
        const unsigned char traits[] = {1, 8, 0, 1, 3, 0}; /* cycle:int starts at zero. */
        program.insert(program.end(), traits, traits + sizeof(traits));
    }
    else if (kind == CycleProvider)
    {
        const unsigned char traits[] = {1, 4, 0, 1, 3, 1, 0x03}; /* count:int starts at 17. */
        program.insert(program.end(), traits, traits + sizeof(traits));
    }
    else
    {
        program.push_back(0);
    }
    program.push_back(provider ? 2 : 1);
    if (kind == Consumer)
    {
        const unsigned char code[] = {
            0xd0, 0x30, 0x5f, 4, 0x24, 40, 0x61, 4,       /* finddef count, then set count = 40. */
            0x5d, 1, 0x5d, 5, 0x46, 5, 0, 0x4f, 1, 1,  /* trace(bump()). */
            0x47
        };
        body(program, 0, 2, 1, 0, 1, code, sizeof(code));
    }
    else if (kind == CycleStart)
    {
        const unsigned char code[] = {0xd0, 0x30, 0x60, 4, 0x6f, 1, 0x5d, 1, 0x6e, 1, 0x4f, 1, 1, 0x47};
        body(program, 0, 2, 1, 0, 1, code, sizeof(code));
    }
    else
    {
        const unsigned char name = kind == CycleProvider ? 8 : 6;
        const unsigned char code[] = {0xd0, 0x30, 0x5d, 1, 0x60, name, 0x4f, 1, 1, 0x47};
        body(program, 0, 2, 1, 0, 1, code, sizeof(code));
    }
    if (provider)
    {
        const unsigned char code[] = {0x6e, 1, 0x6e, 2, 0xc5, 0x48}; /* Return own count plus own hidden slot. */
        body(program, 1, 2, 1, 1, 1, code, sizeof(code));
    }
    return program;
}


/* EN: Append one eager or lazy DoABC and let the caller supply frame boundaries.
 * RU: Добавить один немедленный или ленивый DoABC и оставить границы кадра вызывающему. */
void block(Bytes &swf, ScriptKind kind, bool lazy, unsigned char package = 0x16)
{
    Bytes source = abc(kind, package);
    Bytes payload(5, 0);
    payload[0] = lazy ? 1 : 0;
    payload.insert(payload.end(), source.begin(), source.end());
    tag(swf, 82, &payload[0], payload.size());
}


/* EN: Finish the fixture with an End tag and its counted wire length.
 * RU: Завершить образ тегом End и заполнить полную длину контейнера. */
void finish(Bytes &swf)
{
    tag(swf, 0);
    for (size_t i = 0; i < 4; ++i)
    {
        swf[4 + i] = static_cast<unsigned char>(swf.size() >> (8 * i));
    }
}


/* EN: Combine independent declarations and choose whether the provider is found in time.
 * RU: Соединить отдельные объявления и выбрать, доступен ли поставщик во время поиска. */
Bytes linkage(ScriptKind kind, Layout layout)
{
    const unsigned char header[] = {'F', 'W', 'S', 9, 0, 0, 0, 0, 8, 0, 0, 12, 1, 0};
    Bytes swf(header, header + sizeof(header));
    const unsigned char attrs[] = {8, 0, 0, 0};
    tag(swf, 69, attrs, sizeof(attrs));
    if (layout == LaterFrame)
    {
        swf[12] = 2;
        block(swf, kind, false);
        tag(swf, 1);
    }
    if (layout == Cycle)
    {
        block(swf, CycleProvider, true);
        block(swf, CycleStart, false);
    }
    else if (layout == InternalPackage)
    {
        block(swf, Provider, true);
        block(swf, Provider, true, 0x17); /* Same URI and name under PackageInternalNs. */
        block(swf, Consumer, false, 0x17);
    }
    else
    {
        block(swf, Provider, true);
        block(swf, layout == DuplicateName ? Provider : Dormant, true);
        if (layout != LaterFrame)
        {
            block(swf, kind, false);
        }
    }
    tag(swf, 1);
    finish(swf);
    return swf;
}


/* EN: Verify lazy side effects, precise private names and admission of same-frame definitions.
 * RU: Проверить ленивые эффекты, идентичность закрытых имён и доступ объявлений кадра. */
bool scripts(FVM_Context *context)
{
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    const Bytes valid = linkage(Consumer, SameFrame);
    const Bytes future = linkage(Consumer, LaterFrame);
    const Bytes private_access = linkage(PrivateAccess, SameFrame);
    const Bytes duplicate = linkage(Consumer, DuplicateName);
    const Bytes internal = linkage(Consumer, InternalPackage);
    const Bytes cycle = linkage(CycleStart, Cycle);
    Trace output;
    return fvm_swf_inspect(&private_access[0], private_access.size(), &info) == FVM_UNSUPPORTED &&
        fvm_swf_inspect(&duplicate[0], duplicate.size(), &info) == FVM_INVALID_ARGUMENT &&
        first_frame(valid, output, context) == FVM_OK && output.lines.size() == 2 &&
        output.lines[0] == "5" && output.lines[1] == "45" &&
        first_frame(internal, output, context) == FVM_OK && output.lines.size() == 4 &&
        output.lines[2] == "5" && output.lines[3] == "45" &&
        first_frame(cycle, output, context) == FVM_OK && output.lines.size() == 6 &&
        output.lines[4] == "0" && output.lines[5] == "17" &&
        first_frame(future, output, context) == FVM_NOT_FOUND && output.lines.size() == 6 &&
        fvm_movieclip_advance(context, output.root, 1) == FVM_NOT_FOUND && output.lines.size() == 6;
}


/* EN: Read one original compiler output into caller-owned test storage.
 * RU: Прочитать неизменённый результат компилятора в память проверки. */
Bytes read_swf(const char *path)
{
    std::ifstream file(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}


/* EN: Record trace messages from both VMs without calling back into the player.
 * RU: Сохранить сообщения trace обеих VM без повторного входа в проигрыватель. */
FVM_Result capture(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *argv, FVM_Value *, void *host)
{
    if (argc != 1 || argv->type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    std::vector<std::string> &lines = *static_cast<std::vector<std::string> *>(host);
    lines.push_back(std::string(argv->string, fvm_value_string_size(argv)));
    return FVM_OK;
}


/* [GC:] EN: Run an AVM1 root with two independently initialized AVM2 descendants, then
 * exercise a failed update, a replacement at the same identity and subtree collection.
 * RU: Запустить корень AVM1 с двумя независимыми потомками AVM2, проверить отказ,
 * замену без смены идентичности и сборку выгруженного поддерева. */
bool loaded_movies(FVM_Context *context, const Bytes &one, const Bytes &two)
{
    const unsigned char header[] = {'F', 'W', 'S', 8, 0, 0, 0, 0, 8, 0, 0, 12, 1, 0};
    const unsigned char code[] = {0x96, 8, 0, 0, 'l', 'e', 'g', 'a', 'c', 'y', 0, 0x26, 0};
    Bytes swf(header, header + sizeof(header));
    tag(swf, 12, code, sizeof(code));
    tag(swf, 1);
    finish(swf);
    std::vector<std::string> lines;
    FVM_Object *root = 0, *child = 0, *leaf = 0;
    unsigned long collected = 0;
    const char location[] = "/movies/next.swf";
    if (fvm_load_memory(context, &swf[0], swf.size()) != FVM_OK || fvm_standard_install(context) != FVM_OK ||
        fvm_swf_root(context, &root) != FVM_OK || fvm_gc_collect(context, &collected) != FVM_OK || context->avm2_domains ||
        fvm_avm1_set_trace_rooted(context, capture, &lines, 0) != FVM_OK)
    {
        std::fprintf(stderr, "Cannot prepare AVM1 root (%lu remaining domains)\n",
            static_cast<unsigned long>(context->avm2_domains));
        return false;
    }
    {
        const Bytes source_one = one;
        const Bytes source_two = two;
        if (fvm_movieclip_load_child_swf(context, root, &source_one[0], source_one.size(), "/movies/first.swf", &child) != FVM_OK ||
            fvm_movieclip_load_child_swf(context, child, &source_two[0], source_two.size(), location, &leaf) != FVM_OK)
        {
            std::fputs("Cannot import the two AVM2 children\n", stderr);
            return false;
        }
    }
    const char *const expected[] = {"legacy", "domain value 18", "domain value 18"};
    int attached = 0;
    if (context->avm2_domains != 2 || fvm_gc_collect(context, &collected) != FVM_OK || context->avm2_domains != 2 ||
        fvm_movieclip_advance(context, root, 1) != FVM_OK || lines != std::vector<std::string>(expected, expected + 3))
    {
        std::fprintf(stderr, "Mixed timeline has %lu domains and %lu trace lines\n",
            static_cast<unsigned long>(context->avm2_domains), static_cast<unsigned long>(lines.size()));
        for (size_t i = 0; i < lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", lines[i].c_str());
        }
        return false;
    }
    const bool replaced = fvm_movieclip_replace_swf(context, leaf, &two[0], two.size() - 1, location, sizeof(location) - 1) == FVM_INVALID_ARGUMENT &&
        fvm_movieclip_advance(context, root, 1) == FVM_OK && lines.size() == 3 &&
        fvm_movieclip_replace_swf(context, leaf, &one[0], one.size(), location, sizeof(location) - 1) == FVM_OK &&
        fvm_movieclip_stage_attached(context, leaf, root, &attached) == FVM_OK && attached &&
        fvm_gc_collect(context, &collected) == FVM_OK && context->avm2_domains == 2 &&
        fvm_movieclip_advance(context, root, 1) == FVM_OK && lines.size() == 4 && lines.back() == "domain value 18";
    if (!replaced)
    {
        std::fprintf(stderr, "Replacement left %lu domains, attached=%d, traces=%lu\n",
            static_cast<unsigned long>(context->avm2_domains), attached, static_cast<unsigned long>(lines.size()));
        return false;
    }
    const FVM_Result removed = fvm_movieclip_unload(context, child);
    const FVM_Result swept = fvm_gc_collect(context, &collected);
    const FVM_Result advanced = fvm_movieclip_advance(context, root, 1);
    const bool unloaded = removed == FVM_OK && swept == FVM_OK && context->avm2_domains == 0 &&
        advanced == FVM_OK && lines.size() == 4;
    if (!unloaded)
    {
        std::fprintf(stderr, "Unload=%d, GC=%d, advance=%d, domains=%lu, traces=%lu\n", removed, swept, advanced,
            static_cast<unsigned long>(context->avm2_domains), static_cast<unsigned long>(lines.size()));
    }
    return unloaded;
}


/* EN: Run the two real Flex builds directly and as nested content in one execution mode.
 * RU: Проверить обе сборки Flex напрямую и как вложенный контент в одном режиме исполнения. */
bool playback(FVM_Context *context, FVM_ExecutionMode mode, const Bytes &one, const Bytes &two)
{
    Trace output;
    if (fvm_execution_set_mode(context, mode, 0) != FVM_OK || !scripts(context))
    {
        std::fputs("Incorrect ABC visibility, private names or lazy initialization\n", stderr);
        return false;
    }
    if (first_frame(one, output, context) != FVM_OK || first_frame(two, output, context) != FVM_OK ||
        output.lines.size() != 2 || output.lines[0] != "domain value 18" || output.lines[1] != output.lines[0])
    {
        std::fputs("Could not resolve both original Flex layouts\n", stderr);
        return false;
    }
    if (!loaded_movies(context, one, two))
    {
        std::fputs("Nested domains were not isolated, replaced or collected\n", stderr);
        return false;
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    return fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ? stats.native_entries >= 24 && stats.compiled_bodies >= 20 :
            stats.native_entries == 0 && stats.interpreter_entries >= 24);
}
}


/* EN: Verify both execution modes in fresh contexts with two unchanged compiler artifacts.
 * RU: Проверить оба режима в новых контекстах с двумя неизменёнными результатами компиляции. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        std::fputs("Expected DomainMain.swf and DomainSeparate.swf\n", stderr);
        return EXIT_FAILURE;
    }
    const Bytes one = read_swf(argv[1]);
    const Bytes two = read_swf(argv[2]);
    if (one.empty() || two.empty())
    {
        std::fputs("Could not read the Flex fixtures\n", stderr);
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes); ++i)
    {
        FVM_Config config;
        FVM_Runtime *runtime = 0;
        FVM_Context *context = 0;
        const bool passed = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
            fvm_context_create(runtime, &context) == FVM_OK && playback(context, modes[i], one, two);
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
            std::fprintf(stderr, "Movie domain test failed in mode %d (%s)\n", modes[i], fvm_jit_backend_name());
            return EXIT_FAILURE;
        }
    }
    std::printf("Movie domains passed on %s%s\n", fvm_jit_backend_name(),
        fvm_jit_available() ? " in the interpreter and native code" : " with interpreter fallback");
    return EXIT_SUCCESS;
}
