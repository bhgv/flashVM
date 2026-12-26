/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify bounded local SAVE snapshots and lifecycle with real SWF execution.
 * RU: Проверить ограниченные снимки SAVE и жизненный цикл на настоящем SWF.
 */
#include "avm2_fixture.hpp"
#include "flashvm/avm1_file_reference.h"
#include "flashvm/gc.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;


/* EN: Retain the receiver, copied bytes and complete serial history.
 * RU: Удержать получателя, копии байтов и историю serial. */
struct Host
{
    FVM_Object *receiver; /* Pinned by host / Закреплён хостом. */
    unsigned long serial[4]; /* Accepted requests / Принятые запросы. */
    Bytes bytes[4]; /* Exact copies, independent of script / Точные копии. */
    unsigned int requests; /* Count accepted / Счётчик принятых. */
    bool cancelled; /* Last request fenced / Последний запрос отменён. */

    /* EN: Initialize an empty session. / RU: Инициализировать пустой сеанс. */
    Host() : receiver(0), requests(0), cancelled(false)
    {
    }
};


/* [GC:] EN: Copy the borrowed snapshot inside SAVE, validate its serial and name.
 * RU: Скопировать заимствованный снимок в SAVE, проверить serial и имя. */
FVM_Result request(FVM_Context *context, FVM_Object *receiver, const FVM_AVM1FileRequest *info, void *raw)
{
    Host &host = *static_cast<Host *>(raw);
    if (info->operation == FVM_AVM1_FILE_CANCEL)
    {
        host.cancelled = host.requests == 4 && receiver == host.receiver && info->serial == host.serial[3];
        return host.cancelled ? FVM_OK : FVM_ERROR;
    }
    const char *names[] = {"binary.bin", "text.txt", "tree.xml", "empty.bin"};
    if (info->operation != FVM_AVM1_FILE_SAVE || host.requests >= 4 || !info->serial ||
        info->selection || *info->url || std::strcmp(info->name, names[host.requests]))
    {
        return FVM_ERROR;
    }
    if (!host.receiver)
    {
        if (fvm_gc_pin(context, receiver) != FVM_OK)
        {
            return FVM_ERROR;
        }
        host.receiver = receiver;
    }
    const unsigned char *data = 0;
    size_t count = 0;
    if (host.receiver != receiver ||
        fvm_avm2_file_save_view(context, receiver, info->serial + 1, &data, &count) != FVM_NOT_FOUND ||
        data || count ||
        fvm_avm2_file_save_view(context, receiver, info->serial, &data, &count) != FVM_OK)
    {
        return FVM_ERROR;
    }
    const unsigned char binary[] = {65, 0, 66, 255};
    const unsigned char text[] = {65, 0, 0xD0, 0x91};
    const unsigned char xml[] = {'<', 'x', '>', 0xD1, 0x8F, '<', '/', 'x', '>'};
    const unsigned char *expected[] = {binary, text, xml, 0};
    const size_t sizes[] = {sizeof(binary), sizeof(text), sizeof(xml), 0};
    if (count != sizes[host.requests] || (count ? !data || std::memcmp(data, expected[host.requests], count) : data != 0))
    {
        return FVM_ERROR;
    }
    if (count)
    {
        host.bytes[host.requests].assign(data, data + count);
    }
    host.serial[host.requests++] = info->serial;
    const FVM_AVM1FileUpdate update = {FVM_AVM1_FILE_CANCELLED, 0, 0, 0, 0, 0, 0};
    return fvm_avm1_file_update(context, receiver, info->serial, &update) == FVM_INVALID_ARGUMENT ?
        FVM_OK : FVM_ERROR;
}


/* [GC:] EN: Deliver valid order and exact size, reject early, stale or short updates.
 * RU: Доставить правильный порядок и размер, отклонить ранние, старые и короткие ответы. */
FVM_Result finish(FVM_Context *context, const Host &host, unsigned int i)
{
    if (host.requests != i + 1)
    {
        return FVM_ERROR;
    }
    const size_t size = host.bytes[i].size();
    const unsigned long serial = host.serial[i];
    const char *names[] = {"binary.bin", "text.txt", "tree.xml"};
    const FVM_AVM1FileUpdate open = {FVM_AVM1_FILE_OPENED, 0, 0, 0, 0, 0, 0};
    const FVM_AVM1FileUpdate progress = {FVM_AVM1_FILE_PROGRESS, 0, 0, 0, size, size, 0};
    const FVM_AVM1FileUpdate bad = {FVM_AVM1_FILE_COMPLETED, 0, 0, 0, size - 1, size, 0};
    const FVM_AVM1FileUpdate done = {FVM_AVM1_FILE_COMPLETED, 0, 0, 0, size, size, 0};
    FVM_AVM1FileSelection selection = {91, names[i], 0, 0, size + 1, 0, 0, 0};
    const unsigned char *borrowed = 0;
    size_t count = 0;
    if (fvm_avm2_file_save_view(context, host.receiver, serial, &borrowed, &count) != FVM_NOT_FOUND ||
        fvm_avm1_file_update(context, host.receiver, serial, &open) != FVM_INVALID_ARGUMENT ||
        fvm_avm1_file_select(context, host.receiver, serial, &selection) != FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    selection.size = size;
    if (fvm_avm1_file_select(context, host.receiver, serial, &selection) != FVM_OK ||
        fvm_avm1_file_update(context, host.receiver, serial, &progress) != FVM_INVALID_ARGUMENT ||
        fvm_avm1_file_update(context, host.receiver, serial, &open) != FVM_OK ||
        fvm_avm1_file_update(context, host.receiver, serial, &progress) != FVM_OK ||
        fvm_avm1_file_update(context, host.receiver, serial, &bad) != FVM_INVALID_ARGUMENT ||
        fvm_avm1_file_update(context, host.receiver, serial, &done) != FVM_OK ||
        fvm_avm1_file_update(context, host.receiver, serial, &done) != FVM_NOT_FOUND)
    {
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* [GC:] EN: Execute one real SWF with enabled/legacy host; collect between replies.
 * RU: Выполнить SWF с новым/старым хостом; собрать мусор между ответами. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
    const std::vector<std::string> &expected, bool enabled)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Host host;
    const bool gate = image[3] < 10;
    Trace output;
    output.image = &image;
    output.root = 0;
    FVM_Result result = fvm_load_memory(context, &image[0], image.size());
    if (result == FVM_OK)
    {
        result = fvm_standard_install(context);
    }
    if (result == FVM_OK)
    {
        result = enabled ? fvm_avm1_set_file_host_ex(context, request, &host, FVM_AVM1_FILE_CAP_SAVE) :
            fvm_avm1_set_file_host(context, request, &host);
    }
    if (result == FVM_OK)
    {
        result = fvm_execution_set_mode(context, mode, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_swf_root(context, &output.root);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_trace_rooted(context, trace, &output, 0);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    for (unsigned int i = 0; enabled && !gate && result == FVM_OK && i < 3; ++i)
    {
        result = fvm_gc_collect(context, 0);
        if (result == FVM_OK)
        {
            result = finish(context, host, i);
        }
    }
    const FVM_AVM1FileUpdate cancelled = {FVM_AVM1_FILE_CANCELLED, 0, 0, 0, 0, 0, 0};
    const bool sequence = enabled && !gate ? host.requests == 4 && host.cancelled &&
        fvm_avm1_file_update(context, host.receiver, host.serial[3], &cancelled) == FVM_NOT_FOUND : !host.requests;
    const char *const old[] = {"save member true true", "no host 2038"};
    const std::vector<std::string> legacy(old, old + 2);
    FVM_ExecutionStats stats = {};
    stats.struct_size = sizeof(stats);
    const bool passed = result == FVM_OK && sequence && output.lines == (enabled || gate ? expected : legacy) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
         stats.interpreter_entries && !stats.native_entries && !stats.fallbacks);
    std::printf("File SAVE mode=%d status=%d capability=%d requests=%u native=%lu fallback=%lu\n",
        mode, result, enabled, host.requests, stats.native_entries, stats.fallbacks);
    if (!passed)
    {
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_avm1_set_file_host(context, 0, 0);
    if (host.receiver)
    {
        fvm_gc_unpin(context, host.receiver);
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Load the source-built movie/trace and run both modes with both host profiles.
 * RU: Загрузить собранный SWF и трассу; выполнить оба режима с обоими профилями хоста. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        return 77;
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return EXIT_FAILURE;
    }
    std::ifstream input(argv[2], std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    std::ifstream trace_file(argv[3]);
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace_file, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (!input || image.empty() || expected.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool interpreted = verify(runtime, FVM_EXECUTION_INTERPRETER, image, expected, true) &&
        verify(runtime, FVM_EXECUTION_INTERPRETER, image, expected, false);
    const bool compiled = fvm_jit_available() && verify(runtime, FVM_EXECUTION_JIT, image, expected, true) &&
        verify(runtime, FVM_EXECUTION_JIT, image, expected, false);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? EXIT_SUCCESS : EXIT_FAILURE;
}
