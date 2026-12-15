/* Copyright (c) 2026 bhgv
 * EN: Drive an incremental Loader on an owner-thread memory mount.
 * RU: Проверять поэтапную загрузку через VFS в памяти в потоке владельца.
 */
#include "avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace
{
using namespace avm2_test;

const char RootPath[] = "/stream/main.swf"; /* Stable base checked by the memory resolver. */
const size_t PrefixBytes = 7;                /* Deliberately short first provider reply. */
const size_t RunTicks = 10;                  /* Includes idle ticks after unload or replacement. */


/* EN: Track chunk reads, lease ends and script observations.
 * RU: Учитывать чтение порций, завершение ресурсов и вывод скрипта. */
struct Mount
{
    const Bytes &image;             /* Borrowed AS3 child shared by the test paths. */
    std::vector<std::string> opens; /* Canonical names in first-open order. */
    std::vector<size_t> offsets;    /* All read offsets in fixture order. */
    size_t released;                /* Number of finished or cancelled leases. */


    /* EN: Borrow the child for one trial. RU: Заимствовать потомка на один прогон. */
    explicit Mount(const Bytes &child) : image(child), released(0)
    {
    }
};


/* EN: Keep an independent read position and limit for one open request.
 * RU: Хранить независимую позицию и границу чтения открытого запроса. */
struct Lease
{
    Mount *mount;      /* Borrowed until request release. */
    bool short_read;   /* EOF at the end of the first reply. */
    size_t next;       /* Next sequential offset expected from FlashVM. */
};


/* EN: Read one bounded prefix and verify that the VM never rewinds the lease.
 * RU: Прочитать ограниченный префикс и проверить монотонность смещения VM. */
FVM_Result read_chunk(void *state, size_t offset, void *target, size_t capacity, size_t *used)
{
    Lease &lease = *static_cast<Lease *>(state);
    lease.mount->offsets.push_back(offset);
    const Bytes &image = lease.mount->image;
    if (offset != lease.next || offset >= image.size() || !capacity || capacity > image.size() - offset)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *used = !offset ? std::min(capacity, PrefixBytes) : (lease.short_read ? 0 : capacity);
    if (*used)
    {
        std::memcpy(target, &image[offset], *used);
    }
    lease.next += *used;
    return FVM_OK;
}


/* EN: Retire one owned lease and account for its release. RU: Освободить ресурс и учесть закрытие. */
void release_lease(void *state)
{
    Lease *lease = static_cast<Lease *>(state);
    ++lease->mount->released;
    delete lease;
}


/* EN: Open only the three known paths relative to the fixture root.
 * RU: Открыть только три известных пути относительно корня проверки. */
FVM_Result open_stream(const char *base, const char *path, FVM_SWFLibraryStream *source, void *state)
{
    Mount &mount = *static_cast<Mount *>(state);
    const bool short_read = !std::strcmp(path, "short.swf");
    if (std::strcmp(base, RootPath) || (!short_read && std::strcmp(path, "cancel.swf") && std::strcmp(path, "good.swf")))
    {
        return FVM_NOT_FOUND;
    }
    mount.opens.push_back(path);
    Lease *lease = new Lease;
    lease->mount = &mount;
    lease->short_read = short_read;
    lease->next = 0;
    source->location = short_read ? "/stream/short.swf" :
        !std::strcmp(path, "good.swf") ? "/stream/good.swf" : "/stream/cancel.swf";
    source->size = mount.image.size();
    source->read = read_chunk;
    source->release = release_lease;
    source->state = lease;
    return FVM_OK;
}


/* EN: Read an externally compiled fixture. RU: Прочитать скомпилированный тестовый фильм. */
Bytes read_movie(const char *path)
{
    std::ifstream input(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}


/* EN: Spell a byte count as printed by trace. RU: Записать счётчик байтов как trace. */
std::string count(size_t bytes)
{
    std::ostringstream text;
    text << bytes;
    return text.str();
}


/* EN: Compare exact lifecycle, byte snapshots and provider reads after unload.
 * RU: Сверить события, снимки байтов и чтение после выгрузки. */
bool completed(const Mount &mount, const Trace &trace)
{
    const std::string full = count(mount.image.size());
    const std::string partial = count(PrefixBytes) + "/" + full;
    const std::string expected[] = {
        "open cancel 0/0", "progress cancel " + partial, "closed 0/0",
        "open short 0/0", "progress short " + partial, "error short " + partial,
        "open good 0/0", "progress good " + partial, "progress good " + full + "/" + full,
        "child", "init true", "complete true", "unload true"
    };
    const char *const opens[] = {"cancel.swf", "short.swf", "good.swf"};
    const size_t reads[] = {0, 0, PrefixBytes, 0, PrefixBytes};
    return trace.lines == std::vector<std::string>(expected, expected + sizeof(expected) / sizeof(*expected)) &&
        mount.opens == std::vector<std::string>(opens, opens + sizeof(opens) / sizeof(*opens)) &&
        mount.offsets == std::vector<size_t>(reads, reads + sizeof(reads) / sizeof(*reads)) && mount.released == 3;
}


/* EN: Exercise complete recovery or replace the root while a lease is still open.
 * RU: Проверить восстановление после ошибки или заменить корень с открытым потоком. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &main, const Bytes &child, bool replace)
{
    Mount mount(child);
    Trace output;
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = fvm_swf_set_library_stream_reader(context, open_stream, &mount);
    }
    if (result == FVM_OK)
    {
        result = fvm_load_memory(context, &main[0], main.size());
    }
    if (result == FVM_OK)
    {
        result = fvm_standard_install(context);
    }
    output.image = &main;
    output.root = 0;
    if (result == FVM_OK)
    {
        result = fvm_swf_root(context, &output.root);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_set_source(context, output.root, RootPath, sizeof(RootPath) - 1);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_trace_rooted(context, avm2_test::trace, &output, 0);
    }
    size_t tick = 0;
    while (result == FVM_OK && tick++ < RunTicks && (!replace || mount.opens.size() < 2))
    {
        const size_t before = mount.offsets.size();
        result = fvm_movieclip_advance(context, output.root, 1);
        if (result == FVM_OK && mount.offsets.size() - before > 1)
        {
            result = FVM_ERROR;
        }
        if (result == FVM_OK)
        {
            result = fvm_gc_collect(context, 0);
        }
    }
    const bool passed = result == FVM_OK && (replace ?
        mount.opens.size() == 2 && mount.released == 1 &&
        fvm_load_memory(context, &child[0], child.size()) == FVM_OK && mount.released == 2 : completed(mount, output));
    fvm_context_destroy(context);
    if (!passed)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    std::printf("Loader stream mode %d, root replacement %d, status %d, %s\n", mode, replace, result,
                passed ? "PASS" : "FAIL");
    return passed;
}
}


/* EN: Run the real AS3 document and child in each execution mode.
 * RU: Запустить настоящий документ AS3 и потомка в каждом режиме. */
int main(int argc, char **argv)
{
    if (argc != 3)
    {
        return argc == 1 ? 77 : EXIT_FAILURE;
    }
    const Bytes main = read_movie(argv[1]);
    const Bytes child = read_movie(argv[2]);
    FVM_Runtime *runtime = 0;
    FVM_Config config;
    if (main.empty() || child.size() <= PrefixBytes || child.size() > 4096U ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool passed = playback(runtime, FVM_EXECUTION_INTERPRETER, main, child, false) &&
        playback(runtime, FVM_EXECUTION_INTERPRETER, main, child, true) &&
        playback(runtime, FVM_EXECUTION_JIT, main, child, false) && playback(runtime, FVM_EXECUTION_JIT, main, child, true);
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
