/* Copyright (c) 2026 bhgv
 * EN: Check independent Loader playback through buffered and incremental VFS paths.
 * RU: Проверить независимые фильмы Loader через полное и потоковое чтение VFS.
 */
#include "../avm2_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;
const size_t ChunkLength = 128; /* Split each encoded fixture across native read turns. */
const unsigned MaxTicks = 32; /* Bound the sequence of three consecutive loads. */


/* EN: Own one immutable asset over all opens and reads within a test.
 * RU: Владеть одним неизменяемым ресурсом на протяжении всех чтений теста. */
struct Asset
{
    const char *name; /* Exact relative URL in the reference SWF. */
    Bytes bytes;     /* Root-owned encoded payload. */
};

typedef std::vector<Asset> Assets; /* All files available to the isolated test provider. */


/* EN: Read a fixture file in binary mode. An absent file yields an empty vector.
 * RU: Прочитать файл проверки в двоичном режиме. Отсутствующий файл даёт пустой буфер. */
Bytes read(const std::string &path)
{
    std::ifstream input(path.c_str(), std::ios::binary);
    const std::istreambuf_iterator<char> start(input);
    return input ? Bytes(start, std::istreambuf_iterator<char>()) : Bytes();
}


/* EN: Resolve an explicitly mounted fixture name from the borrowed table.
 * RU: Найти явно подключённое имя в заимствованной таблице. */
Asset *find_asset(void *state, const char *name)
{
    Assets &assets = *static_cast<Assets *>(state);
    for (size_t i = 0; i < assets.size(); ++i)
    {
        if (!std::strcmp(name, assets[i].name))
        {
            return &assets[i];
        }
    }
    return 0;
}


/* EN: Borrow one complete asset until the VM finishes the request.
 * RU: Выдать заимствованный буфер ресурса до завершения запроса VM. */
FVM_Result buffer_asset(const char *, const char *path, FVM_SWFLibrarySource *source, void *state)
{
    const Asset *asset = find_asset(state, path);
    if (!asset)
    {
        return FVM_NOT_FOUND;
    }
    source->location = asset->name;
    source->bytes = &asset->bytes[0];
    source->size = asset->bytes.size();
    return FVM_OK;
}


/* EN: Copy a bounded chunk from the borrowed asset at the requested offset.
 * RU: Скопировать ограниченную порцию заимствованного ресурса с заданного смещения. */
FVM_Result asset_chunk(void *state, size_t offset, void *output, size_t capacity, size_t *used)
{
    const Asset &asset = *static_cast<const Asset *>(state);
    if (offset >= asset.bytes.size() || !capacity)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *used = std::min(ChunkLength, std::min(capacity, asset.bytes.size() - offset));
    std::memcpy(output, &asset.bytes[offset], *used);
    return FVM_OK;
}


/* EN: Open the mounted asset as a read-only stream with a counted length.
 * RU: Открыть подключённый ресурс как поток для чтения с известной длиной. */
FVM_Result stream_asset(const char *, const char *path, FVM_SWFLibraryStream *source, void *state)
{
    Asset *asset = find_asset(state, path);
    if (!asset)
    {
        return FVM_NOT_FOUND;
    }
    source->location = asset->name;
    source->size = asset->bytes.size();
    source->read = asset_chunk;
    source->state = asset;
    return FVM_OK;
}


/* [GC:] EN: Run the fixture with the selected provider and VM mode. Keep asset bytes
 * and the trace alive until the context and its pending loads have been destroyed.
 * RU: Выполнить фильм с выбранными поставщиком и режимом VM. Удерживать байты
 * и трассу до освобождения контекста и его незавершённых запросов. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &movie,
            Assets &assets, const std::vector<std::string> &expected, bool stream)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = stream ? fvm_swf_set_library_stream_reader(context, stream_asset, &assets) :
            fvm_swf_set_library_reader(context, "/", buffer_asset, &assets);
    }
    if (result == FVM_OK)
    {
        result = first_frame(movie, output, context);
    }
    for (unsigned tick = 1; result == FVM_OK && tick < MaxTicks && output.lines.size() < expected.size(); ++tick)
    {
        result = fvm_movieclip_advance(context, output.root, 1);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = result == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  stats.interpreter_entries && !stats.native_entries);
    if (!passed)
    {
        std::fprintf(stderr, "Loader reference mode %d, status %d\n", mode, result);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Load the reference folder and exercise the selected provider in both engines.
 * RU: Прочитать каталог эталона и проверить выбранного поставщика в обоих движках. */
int main(int argc, char **argv)
{
    if (argc < 4 || (std::strcmp(argv[2], "buffer") && std::strcmp(argv[2], "stream")))
    {
        return EXIT_FAILURE;
    }
    const std::string root = std::string(argv[1]) + "/";
    const Bytes movie = read(root + "Test-v9.swf");
    Assets assets;
    for (int i = 3; i < argc; ++i)
    {
        Asset asset = {argv[i], read(root + argv[i])};
        if (asset.bytes.empty())
        {
            return EXIT_FAILURE;
        }
        assets.push_back(asset);
    }
    std::ifstream oracle((root + "output.txt").c_str());
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(oracle, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (movie.empty() || expected.empty() || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const bool stream = !std::strcmp(argv[2], "stream");
    const bool interpreter = verify(runtime, FVM_EXECUTION_INTERPRETER, movie, assets, expected, stream);
    const bool jit = verify(runtime, FVM_EXECUTION_JIT, movie, assets, expected, stream);
    fvm_runtime_destroy(runtime);
    return interpreter && jit ? EXIT_SUCCESS : EXIT_FAILURE;
}
