/* Copyright (c) 2026 bhgv
 * EN: Verify real Flash Player 9 Loader callbacks and ownership with an in-memory VFS.
 * RU: Проверить обработчики Loader для Flash Player 9 и владение данными с VFS в памяти.
 */
#include "../src/core/runtime.hpp"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
typedef std::vector<unsigned char> Bytes; /* Exact external compiler output. */
typedef std::vector<std::string> Lines;    /* Ordered trace observations. */
const char MainPath[] = "/project/root.swf";    /* Origin of the document loaded by the host. */
const char ChildPath[] = "/project/sub/child.swf"; /* First relative load. */
const char LeafPath[] = "/project/sub/leaf.swf";  /* Load originating in the first child. */
const char InvalidPath[] = "/project/invalid.swf"; /* Rejected requested replacement. */
const char ReplacementPath[] = "/project/replacement.swf"; /* Event-driven retry. */
const unsigned char InvalidSwf[] = {'F', 'W', 'S'}; /* Truncated stream in the memory mount. */
const size_t RunTicks = 5; /* Includes a final tick where no expired callback may run. */


/* EN: Select the relative nested load, content replacement or root replacement.
 * RU: Выбрать вложенную загрузку, замену содержимого либо замену корня. */
enum Scenario
{
    RetainedNested,
    ReplaceContent,
    ReplaceRoot
};


/* EN: One memory mount and trace sink for a fresh VM.
 * RU: Монтирование в памяти и сбор вывода для новой VM. */
struct Fixture
{
    const Bytes &child;       /* SWF that requests another child from its own path. */
    const Bytes &replacement; /* Different document class for the leaf and the retry. */
    Lines requests;          /* Exact opened VFS paths. */
    Lines traces;            /* Script trace order. */
    unsigned int released;   /* Provider lease retirements. */
    bool missing;            /* Exercise absent file instead of malformed bytes. */


    /* EN: Borrow immutable input images for the test. RU: Заимствовать входные образы для теста. */
    Fixture(const Bytes &nested, const Bytes &next, bool no_file)
        : child(nested), replacement(next), released(0), missing(no_file)
    {
    }
};


/* EN: Read unmodified compiler output for the host fixture only.
 * RU: Прочитать исходный вывод компилятора только для подготовки теста. */
Bytes read_swf(const char *path)
{
    std::ifstream file(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}


/* EN: Capture one counted trace without depending on terminators.
 * RU: Записать строку trace с учётом длины. */
FVM_Result trace(FVM_Context *, FVM_Object *, unsigned int count, const FVM_Value *values,
                 FVM_Value *, void *state)
{
    if (count != 1 || values[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    Fixture &fixture = *static_cast<Fixture *>(state);
    fixture.traces.push_back(std::string(values[0].string, fvm_value_string_size(values)));
    return FVM_OK;
}


/* EN: Record cleanup even for a rejected lease. RU: Учесть завершение и для отклонённого ресурса. */
void release(void *state)
{
    ++static_cast<Fixture *>(state)->released;
}


/* EN: Resolve exact expected VFS requests, verifying their originating movie path.
 * RU: Разрешить ожидаемые запросы VFS и проверить путь фильма-источника. */
FVM_Result resolve(const char *base, const char *path, FVM_SWFLibrarySource *out, void *state)
{
    Fixture &fixture = *static_cast<Fixture *>(state);
    out->release = release;
    out->release_userdata = state;
    if (!std::strcmp(base, MainPath) && !std::strcmp(path, "sub/child.swf"))
    {
        out->location = ChildPath;
        out->bytes = &fixture.child[0];
        out->size = fixture.child.size();
    }
    else if (!std::strcmp(base, ChildPath) && !std::strcmp(path, "leaf.swf"))
    {
        out->location = LeafPath;
        out->bytes = &fixture.replacement[0];
        out->size = fixture.replacement.size();
    }
    else if (!std::strcmp(base, MainPath) && !std::strcmp(path, "invalid.swf"))
    {
        out->location = InvalidPath;
        out->bytes = InvalidSwf;
        out->size = sizeof(InvalidSwf);
    }
    else if (!std::strcmp(base, MainPath) && !std::strcmp(path, "replacement.swf"))
    {
        out->location = ReplacementPath;
        out->bytes = &fixture.replacement[0];
        out->size = fixture.replacement.size();
    }
    else
    {
        fixture.requests.push_back(std::string("unexpected: ") + base + " " + path);
        return FVM_NOT_FOUND;
    }
    fixture.requests.push_back(out->location);
    return fixture.missing && out->location == InvalidPath ? FVM_NOT_FOUND : FVM_OK;
}


/* EN: Spell the externally loaded byte count in a trace. RU: Записать длину загруженных байтов. */
std::string count(size_t bytes)
{
    std::ostringstream text;
    text << bytes;
    return text.str();
}


/* EN: Verify replacement during COMPLETE, including cancellation before the nested read.
 * RU: Проверить замену в COMPLETE, включая отмену до чтения вложенного фильма. */
bool verify(const Fixture &fixture)
{
    const char *const paths[] = {ChildPath, InvalidPath, ReplacementPath};
    const Lines requested(paths, paths + sizeof(paths) / sizeof(paths[0]));
    const std::string child = count(fixture.child.size()), replacement = count(fixture.replacement.size());
    const std::string start[] = {
        "listener true", "removed false", "queued 1 null",
        "priority open", "open 0", "progress " + child + " " + child,
        "child constructor", std::string("init 17 ") + ChildPath + " 1", "complete " + child,
        "unload null 0", "former 17 null", "cancel open", "priority open", "open 0"
    };
    Lines expected(start, start + sizeof(start) / sizeof(start[0]));
    if (fixture.missing)
    {
        expected.push_back("ioError Cannot read content from VFS");
    }
    else
    {
        expected.push_back("progress " + count(sizeof(InvalidSwf)) + " " + count(sizeof(InvalidSwf)));
        expected.push_back("ioError Cannot initialize loaded content");
    }
    const std::string end[] = {
        "priority open", "open 0", "progress " + replacement + " " + replacement,
        "class initialized", "document ready 1 7", std::string("init 7 ") + ReplacementPath + " 1",
        "complete " + replacement, "unload null 0"
    };
    expected.insert(expected.end(), end, end + sizeof(end) / sizeof(end[0]));
    return fixture.requests == requested && fixture.released == requested.size() && fixture.traces == expected;
}


/* EN: Check a live owner can finish a load relative to its own directory.
 * RU: Проверить, что живой владелец завершает загрузку относительно своего каталога. */
bool verify_nested(const Fixture &fixture)
{
    const Lines requested(1, LeafPath);
    const std::string events[] = {"child constructor", "class initialized", "document ready 1 7",
        std::string("nested ready ") + LeafPath};
    const Lines expected(events, events + sizeof(events) / sizeof(*events));
    return fixture.requests == requested && fixture.released == 1 && fixture.traces == expected;
}


/* EN: Advance and collect between every tick with no host file in the VM.
 * RU: Продвигать кадры со сборкой между тактами без доступа VM к файлам хоста. */
bool playback(FVM_Context *context, Fixture &fixture, const Bytes &main, Scenario kind)
{
    FVM_Object *root = 0;
    FVM_Result result = fvm_load_memory(context, &main[0], main.size());
    if (result != FVM_OK)
    {
        std::fprintf(stderr, "LoadMain decode returned %d\n", result);
        return false;
    }
    const char *path = kind == RetainedNested ? ChildPath : MainPath;
    if (fvm_standard_install(context) != FVM_OK || fvm_swf_set_library_reader(context, path, resolve, &fixture) != FVM_OK ||
        fvm_avm1_set_trace_rooted(context, trace, &fixture, 0) != FVM_OK ||
        fvm_swf_root(context, &root) != FVM_OK)
    {
        return false;
    }
    for (size_t tick = 0; tick < RunTicks; ++tick)
    {
        result = fvm_movieclip_advance(context, root, 1);
        if (result != FVM_OK || fvm_gc_collect(context, 0) != FVM_OK)
        {
            std::fprintf(stderr, "Loader tick %lu returned %d\n", static_cast<unsigned long>(tick + 1), result);
            return false;
        }
        if (kind == ReplaceRoot)
        {
            if (fixture.requests.size() != 1 ||
                fvm_load_memory(context, &fixture.replacement[0], fixture.replacement.size()) != FVM_OK ||
                fvm_swf_root(context, &root) != FVM_OK || fvm_movieclip_advance(context, root, 1) != FVM_OK ||
                fvm_gc_collect(context, 0) != FVM_OK)
            {
                return false;
            }
            return fixture.requests.size() == 1 && fixture.released == 1 && context->avm2_loads.empty() &&
                context->avm2_domains == 1 && fixture.traces.back() == "document ready 1 7";
        }
    }
    return context->avm2_loads.empty() && (kind == RetainedNested ?
        context->avm2_domains == 2 && verify_nested(fixture) : context->avm2_domains == 1 && verify(fixture));
}


/* EN: Confirm which execution backend ran the real callback methods.
 * RU: Проверить, какой режим исполнил настоящие методы-слушатели. */
bool scenario(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &main, Fixture &fixture, Scenario kind)
{
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const unsigned int entries = kind == RetainedNested ? 2 : 15;
    const unsigned int bodies = kind == RetainedNested ? 2 : 12;
    const bool success = fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK && playback(context, fixture, main, kind) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
            stats.native_entries >= entries && stats.compiled_bodies >= bodies :
            !stats.native_entries && stats.interpreter_entries >= entries);
    if (!success)
    {
        std::fprintf(stderr, "Loader mode %d (%s), %lu paths, %u releases, %lu domains\n", mode,
            fvm_jit_backend_name(), static_cast<unsigned long>(fixture.requests.size()), fixture.released,
            context ? static_cast<unsigned long>(context->avm2_domains) : 0UL);
        for (size_t i = 0; i < fixture.requests.size(); ++i)
        {
            std::fprintf(stderr, "VFS %s\n", fixture.requests[i].c_str());
        }
        for (size_t i = 0; i < fixture.traces.size(); ++i)
        {
            std::fprintf(stderr, "trace %s\n", fixture.traces[i].c_str());
        }
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    return success;
}
}


/* EN: Run malformed, missing and root replacement cases in both execution modes.
 * RU: Проверить повреждённый и отсутствующий файлы и смену корня в обоих режимах. */
int main(int argc, char **argv)
{
    if (argc != 4)
    {
        return EXIT_FAILURE;
    }
    const Bytes main = read_swf(argv[1]), child = read_swf(argv[2]), replacement = read_swf(argv[3]);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (main.empty() || child.empty() || replacement.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool success = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(modes[0]) && success; ++i)
    {
        Fixture nested(child, replacement, false), malformed(child, replacement, false),
            missing(child, replacement, true), reloaded(child, replacement, false);
        success = scenario(runtime, modes[i], child, nested, RetainedNested) &&
            scenario(runtime, modes[i], main, malformed, ReplaceContent) &&
            scenario(runtime, modes[i], main, missing, ReplaceContent) &&
            scenario(runtime, modes[i], main, reloaded, ReplaceRoot);
    }
    fvm_runtime_destroy(runtime);
    if (success)
    {
        std::printf("AVM2 VFS Loader passed on %s%s\n", fvm_jit_backend_name(),
            fvm_jit_available() ? " in the interpreter and emitted code" : " with interpreter fallback");
    }
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
