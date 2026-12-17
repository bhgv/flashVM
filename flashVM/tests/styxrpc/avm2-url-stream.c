/* Copyright (c) 2026 bhgv
 * EN: Observe AVM2 data progress on sequential and multiplexed Styx mounts.
 * RU: Контролировать прогресс загрузки данных AVM2 на последовательном и мультиплексном Styx.
 */
#define _POSIX_C_SOURCE 200809L /* Expose setenv and nanosleep. */
#include "avm2-movies.h"
#include "../../src/styxrpc/movie_load.h"
#include "flashvm/avm1.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static const StyxRpcEntry files[] = {
    {0, "/", 0555, 1}, {1, "data.bin", 0444, 0}, {2, "empty.txt", 0444, 0}
}; /* Fixture node identities in the mounted directory. */

typedef struct Transfer
{
    size_t size;     /* Announced size of data.bin. */
    size_t unit;     /* Expected byte window for every full request. */
    unsigned reads;  /* Positive data reads made on the server. */
    unsigned ends;   /* Server-observed EOF probes for both files. */
} Transfer;

typedef struct Progress
{
    size_t unit;      /* Expected script chunk size except on the final reply. */
    size_t total;     /* Size of data.bin from the provider. */
    size_t received;  /* Last confirmed script count. */
    unsigned phase;   /* Ordinal of the next lifecycle event. */
    unsigned chunks;  /* Confirmed nonempty progress calls. */
} Progress;


/* EN: Enumerate the two fixture files under the root.
 * RU: Перечислить два файла проверки в корне. */
static const StyxRpcEntry *list(void *state, uint64_t parent, size_t index)
{
    (void)state;
    return !parent && index < 2 ? files + 1 + index : NULL;
}


/* EN: Return the current extent for a known node.
 * RU: Вернуть длину существующего узла. */
static int describe(void *state, uint64_t id, StyxRpcNode *out)
{
    const Transfer *transfers = state;
    if (id > 2)
    {
        return 0;
    }
    *out = (StyxRpcNode){.entry = files[id], .length = id ? transfers[id - 1].size : 0};
    return 1;
}


/* EN: Borrow the transfer state in the fid for data or the zero-length file.
 * RU: Заимствовать в fid состояние для данных или пустого файла. */
static int open_file(void *state, uint64_t id, unsigned mode, void **cookie)
{
    if (!id || id > 2 || mode != STYXRPC_READ)
    {
        return 0;
    }
    *cookie = (Transfer *)state + (id - 1);
    return 1;
}


/* EN: Generate bytes for the data fid and require exact Tread capacity.
 * RU: Сгенерировать байты для fid данных и проверить точную ёмкость Tread. */
static int read_file(void *cookie, uint64_t offset, void *bytes, size_t count, size_t *used)
{
    Transfer *transfer = cookie;
    *used = 0;
    if (offset > transfer->size)
    {
        return 0;
    }
    const size_t remaining = transfer->size - (size_t)offset;
    const size_t expected = remaining < transfer->unit ? remaining : transfer->unit;
    if (count != (expected ? expected : 1))
    {
        return 0;
    }
    if (!expected)
    {
        ++transfer->ends;
        return 1;
    }
    ++transfer->reads;
    for (size_t i = 0; i < count; ++i)
    {
        ((unsigned char *)bytes)[i] = (unsigned char)((offset + i) % 251U);
    }
    *used = count;
    return 1;
}


/* EN: Check the script's confirmed count against the negotiated data unit.
 * RU: Сверить подтверждённый счётчик скрипта с согласованным размером данных. */
static FVM_Result trace(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)context;
    (void)self;
    (void)out;
    static const char *const order[] = {"queued false 0", "open true 0", "completed false 0", "empty true 0 0"};
    Progress *progress = state;
    if (argc != 1 || args[0].type != FVM_VALUE_STRING || progress->phase >= 4)
    {
        return FVM_ERROR;
    }
    const char *message = args[0].string;
    if (progress->phase == 2 && !strncmp(message, "bytes ", 6))
    {
        const size_t remaining = progress->total - progress->received;
        const size_t expected = remaining < progress->unit ? remaining : progress->unit;
        size_t used, loaded, total;
        if (!expected || sscanf(message + 6, "%zu %zu %zu", &used, &loaded, &total) != 3 ||
            used != expected || loaded != progress->received + used || total != progress->total)
        {
            return FVM_ERROR;
        }
        progress->received = loaded;
        ++progress->chunks;
        return FVM_OK;
    }
    if (strcmp(message, order[progress->phase]) ||
        (progress->phase == 2 && progress->received != progress->total))
    {
        return FVM_ERROR;
    }
    ++progress->phase;
    return FVM_OK;
}


/* EN: Tick both engines separately against the mounted source and verify EOF.
 * RU: Продвинуть каждый движок со своим контекстом по смонтированному источнику и проверить EOF. */
static int playback(FVM_Runtime *runtime, StyxClient *session, const Image *movie, const Transfer *transfer,
                    FVM_ExecutionMode mode)
{
    FVM_StyxRpcMovies movies = {0};
    Progress progress = {.unit = transfer->unit, .total = transfer->size};
    movies.session = session;
    movies.limit = FVM_SWF_DEFAULT_LIMIT;
    if (fvm_context_create(runtime, &movies.context) != FVM_OK)
    {
        return 0;
    }
    FVM_Context *context = movies.context;
    int passed = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_load_memory(context, movie->bytes, movie->size) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &movies.root) == FVM_OK &&
        fvm_styxrpc_movies_bind(&movies) == FVM_OK &&
        fvm_avm1_set_trace_rooted(context, trace, &progress, NULL) == FVM_OK;
    for (unsigned tick = 0; passed && progress.phase < 4 && tick < LOADER_TICKS; ++tick)
    {
        static const struct timespec delay = {0, 1000000L};
        passed = fvm_movieclip_advance(context, movies.root, 1) == FVM_OK;
        nanosleep(&delay, NULL);
    }
    fvm_context_destroy(context);
    return passed && progress.phase == 4 &&
        progress.chunks == (transfer->size + transfer->unit - 1) / transfer->unit;
}


/* EN: Mount one msize profile and compare wire requests with both engines' progress.
 * RU: Подключить профиль msize и сопоставить запросы сети с прогрессом обоих движков. */
static int exercise(FVM_Runtime *runtime, const Image *movie, unsigned msize, int serial)
{
    static const StyxRpcTree tree = {{list, open_file, read_file, NULL, NULL}, describe};
    MovieAssets provider = {0};
    Transfer transfers[] = {{.size = msize + 37U, .unit = msize - LOADER_STYX_HEADER_RESERVE}, {0}};
    const Transfer *data = transfers;
    char ceiling[16];
    snprintf(ceiling, sizeof(ceiling), "%u", msize);
    int passed = setenv("STYX_MSIZE", ceiling, 1) == 0 &&
        test_movie_assets_mount_deferred(&provider, &tree, transfers, msize, NULL, serial) &&
        playback(runtime, provider.client, movie, data, FVM_EXECUTION_INTERPRETER) &&
        playback(runtime, provider.client, movie, data, FVM_EXECUTION_JIT);
    test_movie_assets_stop(&provider);
    const unsigned reads = (unsigned)((data->size + data->unit - 1) / data->unit);
    passed = passed && data->reads == 2U * reads && data->ends == 2 && transfers[1].ends == 2;
    if (passed)
    {
        printf("URLStream msize %u, %s: %zu + %zu bytes per movie\n",
            msize, serial ? "sequential" : "multiplexed", data->unit, data->size - data->unit);
    }
    else
    {
        fprintf(stderr, "URLStream msize %u serial %d: reads %u, EOF %u, empty EOF %u\n",
            msize, serial, data->reads, data->ends, transfers[1].ends);
    }
    return passed;
}


/* EN: Read the compiled SWF and execute both negotiated profiles.
 * RU: Прочитать собранный SWF и выполнить оба согласованных профиля. */
int main(int argc, char **argv)
{
    unsigned char bytes[MOVIE_FIXTURE_LIMIT];
    FILE *input = argc == 2 ? fopen(argv[1], "rb") : NULL;
    if (!input)
    {
        return EXIT_FAILURE;
    }
    Image movie = {.bytes = bytes, .size = fread(bytes, 1, sizeof(bytes), input)};
    const int read_ok = feof(input) && !ferror(input);
    fclose(input);
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    int passed = read_ok && fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK;
    for (int serial = 0; passed && serial < 2; ++serial)
    {
        passed = exercise(runtime, &movie, LOADER_MSIZE_256, serial) &&
            exercise(runtime, &movie, LOADER_MSIZE_8_MIB, serial);
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
