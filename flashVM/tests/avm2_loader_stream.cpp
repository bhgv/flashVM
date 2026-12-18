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
const size_t HeaderReply = 2;                /* Completes the SWF header and starts its body. */
const size_t RunTicks = 10;                  /* Includes idle ticks after unload or replacement. */


/* EN: Select the malformed source reported for short.swf.
 * RU: Выбрать дефект входных данных short.swf. */
enum Fault
{
    ValidData,  /* Keep the second lease active until root replacement. */
    Foreign,    /* Resolved child location is outside the main movie's sandbox. */
    EarlyEOF,   /* Provider returns zero before its promised extent. */
    BadLength,  /* Canonical FileLength in the header is zero. */
    BadTrailer, /* CWS checksum or FWS End tag is corrupted. */
    TrailingData /* The transmitted movie ends before its announced wire length. */
};


/* EN: Track chunk reads, lease ends and script observations.
 * RU: Учитывать чтение порций, завершение ресурсов и вывод скрипта. */
struct Mount
{
    const Bytes &image;             /* Borrowed AS3 child shared by the test paths. */
    std::vector<std::string> opens; /* Canonical names in first-open order. */
    std::vector<size_t> offsets;    /* All read offsets in fixture order. */
    size_t released;                /* Number of finished or cancelled leases. */
    Fault fault;                    /* Failure applied only to short.swf. */


    /* EN: Borrow the child for one trial. RU: Заимствовать потомка на один прогон. */
    Mount(const Bytes &child, Fault failure) : image(child), released(0), fault(failure)
    {
    }
};


/* EN: Keep an independent read position and limit for one open request.
 * RU: Хранить независимую позицию и границу чтения открытого запроса. */
struct Lease
{
    Mount *mount;      /* Borrowed until request release. */
    bool short_read;   /* This lease carries the configured short.swf failure. */
    size_t next;       /* Next sequential offset expected from FlashVM. */
    size_t extent;     /* Announced size of this lease in bytes. */
};


/* EN: Read one bounded prefix and verify that the VM never rewinds the lease.
 * RU: Прочитать ограниченный префикс и проверить монотонность смещения VM. */
FVM_Result read_chunk(void *state, size_t offset, void *target, size_t capacity, size_t *used)
{
    Lease &lease = *static_cast<Lease *>(state);
    lease.mount->offsets.push_back(offset);
    const Bytes &image = lease.mount->image;
    if (offset != lease.next || offset >= lease.extent || !capacity || capacity > lease.extent - offset)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!offset)
    {
        *used = std::min(capacity, PrefixBytes);
    }
    else if (lease.short_read && lease.mount->fault != ValidData)
    {
        *used = lease.mount->fault == EarlyEOF || lease.mount->fault == Foreign ? 0 : capacity;
    }
    else if (offset == PrefixBytes)
    {
        *used = std::min(capacity, HeaderReply);
    }
    else
    {
        *used = capacity > 1 ? capacity - 1 : capacity;
    }
    if (*used)
    {
        unsigned char *bytes = static_cast<unsigned char *>(target);
        const size_t copied = offset < image.size() ? std::min(*used, image.size() - offset) : 0;
        if (copied)
        {
            std::memcpy(bytes, &image[offset], copied);
        }
        if (copied < *used)
        {
            bytes[copied] = 0;
        }
        if (lease.short_read && lease.mount->fault == BadLength)
        {
            std::memset(bytes + (offset ? 0 : 4), 0, offset ? 1 : PrefixBytes - 4);
        }
        if (offset && lease.short_read && lease.mount->fault == BadTrailer)
        {
            bytes[*used - 1] ^= 0x40; /* Break the Adler checksum or zero-length End tag. */
        }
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
    lease->extent = mount.image.size() + (short_read && mount.fault == TrailingData ? 1 : 0);
    source->location = short_read ? "/stream/short.swf" :
        !std::strcmp(path, "cancel.swf") ? "/stream/cancel.swf" :
        mount.fault == Foreign ? "https://foreign.example/good.swf" : "/stream/good.swf";
    source->size = lease->extent;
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


/* EN: Compare exact lifecycle, byte snapshots including the root's encoded size,
 * and provider reads after unload. RU: Сверить события, снимки байтов, включая
 * размер входного файла корня, и чтение после выгрузки. */
bool completed(const Mount &mount, const Trace &trace, size_t root_size)
{
    const std::string full = count(mount.image.size());
    const std::string partial = count(PrefixBytes) + "/" + full;
    const std::string short_total = count(mount.image.size() + (mount.fault == TrailingData ? 1 : 0));
    const std::string short_partial = count(PrefixBytes) + "/" + short_total;
    const std::string header = count(PrefixBytes + HeaderReply) + "/" + full;
    const std::string before_tail = count(mount.image.size() - 1) + "/" + full;
    const std::string source = count(root_size);
    const std::string expected[] = {
        "root true /stream/main.swf /stream/main.swf 366 210 18 9 3 application/x-shockwave-flash " +
            source + "/" + source,
        "root bytes 0 FWS 0", "root life true true true",
        "open cancel 0/0 /stream/main.swf", "progress cancel " + partial, "closed 0/0",
        "open short 0/0 /stream/main.swf", "progress short " + short_partial, "error short " + short_partial,
        "open good 0/0 /stream/main.swf", "progress good " + partial, "progress good " + header,
        "progress good " + before_tail, "progress good " + full + "/" + full,
        "child", mount.fault == Foreign ? "content denied 2121" : "", mount.fault == Foreign ? "denied 2122" :
            mount.image[0] == 'C' ? "child bytes CWS 0 true true" : "child bytes FWS 0 true true",
        mount.fault == Foreign ? "init true false true false" : "init true true true true", "complete true", "unload true"
    };
    const char *const opens[] = {"cancel.swf", "short.swf", "good.swf"};
    const size_t reads[] = {0, 0, PrefixBytes, 0, PrefixBytes, PrefixBytes + HeaderReply, mount.image.size() - 1};
    std::vector<std::string> lines;
    for (size_t i = 0; i < sizeof(expected) / sizeof(*expected); ++i)
    {
        if (!expected[i].empty())
        {
            lines.push_back(expected[i]);
        }
    }
    return trace.lines == lines &&
        mount.opens == std::vector<std::string>(opens, opens + sizeof(opens) / sizeof(*opens)) &&
        mount.offsets == std::vector<size_t>(reads, reads + sizeof(reads) / sizeof(*reads)) && mount.released == 3;
}


/* EN: Exercise complete recovery or replace the root while a lease is still open.
 * RU: Проверить восстановление после ошибки или заменить корень с открытым потоком. */
bool playback(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &main, const Bytes &child,
              bool replace, Fault fault)
{
    Mount mount(child, fault);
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
    while (result == FVM_OK && tick++ < RunTicks && (!replace || mount.offsets.size() < 3))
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
        mount.opens.size() == 2 && mount.offsets.size() == 3 && mount.released == 1 &&
        fvm_load_memory(context, &child[0], child.size()) == FVM_OK && mount.released == 2 :
        completed(mount, output, main.size()));
    fvm_context_destroy(context);
    if (!passed)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    std::printf("Loader stream mode %d, root replacement %d, fault %d, status %d, %s\n", mode, replace, fault, result,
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
    if (main.empty() || child.size() <= PrefixBytes + HeaderReply + 1 || child.size() > 4096U ||
        fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    bool passed = true;
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes); ++i)
    {
        passed = playback(runtime, modes[i], main, child, false, EarlyEOF) &&
            playback(runtime, modes[i], main, child, false, BadLength) &&
            playback(runtime, modes[i], main, child, false, BadTrailer) &&
            playback(runtime, modes[i], main, child, false, TrailingData) &&
            playback(runtime, modes[i], main, child, false, Foreign) &&
            playback(runtime, modes[i], main, child, true, ValidData) && passed;
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
