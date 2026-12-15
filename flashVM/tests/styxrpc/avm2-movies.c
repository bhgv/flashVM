/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM1 loadMovie and AS3 Loader with independent domains in a memory Styx filesystem.
 * RU: Проверить AVM1 loadMovie и AS3 Loader с отдельными доменами в VFS Styx в памяти.
 */
#define _POSIX_C_SOURCE 200809L /* Expose setenv for the fixture server's negotiated ceiling. */
#include "movie-assets.h"
#include "../../src/styxrpc/movie_load.h"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOVIE_FIXTURE_LIMIT 32768U              /* Capacity for each checked-in movie. */
#define LOADER_TICKS 360U                        /* Allows the short-reply profile to finish all files. */
#define LOADER_MSIZE_256 256U                    /* Whole-message size for the 256-byte profile. */
#define LOADER_MSIZE_500 500U                    /* Whole-message size for the short-reply profile. */
#define LOADER_MSIZE_128_KIB (128U * 1024U)       /* Whole-message size for the 128 KiB profile. */
#define LOADER_MSIZE_8_MIB (8U * 1024U * 1024U) /* Whole-message size for the 8 MiB profile. */
#define LOADER_MSIZE_16_MIB (16U * 1024U * 1024U) /* Whole-message size for the 16 MiB profile. */
#define LOADER_MSIZE_32_MIB (32U * 1024U * 1024U) /* Client offer for the 16 MiB profile. */
#define LOADER_SMALL_CHILD_SIZE 2048U           /* Encoded child size for the 256-byte profile. */
#define LOADER_MEDIUM_CHILD_SIZE 142000U        /* Encoded child size for the 500-byte and 128 KiB profiles. */
#define LOADER_SHORT_READ 57U                    /* Confirmed bytes in the deliberately short first reply. */
#define LOADER_STYX_HEADER_RESERVE 24U           /* Expected libstyx reserve within the whole message size. */

/* EN: View one fixture and optionally verify the request sizes on its server.
 * RU: Ссылка на тестовый фильм и необязательная проверка размеров запросов на сервере. */
typedef struct Image
{
    const unsigned char *bytes; /* Borrowed immutable SWF content. */
    size_t size;                /* Exact VFS extent, or zero for the mount root. */
    size_t unit;                /* Expected data limit for this fid, or zero for an unobserved file. */
    size_t first_read_limit;    /* Optional shorter reply to the first data request. */
    unsigned int eof_reads;     /* Server's probe count, observed after the server thread joins. */
} Image;

/* EN: Expected inputs and outcome for one mounted Loader scenario.
 * RU: Входные данные и ожидаемый результат одного сценария Loader по Styx. */
typedef struct LoaderProfile
{
    unsigned int msize;            /* Server's whole-message ceiling and expected negotiated size. */
    size_t child_size;             /* Exact encoded size of the first loaded child. */
    size_t first_read_limit;       /* Short first reply size, or zero for an ordinary read. */
    unsigned int nested_completed; /* Number of nested loads expected to finish before replacement. */
    unsigned int client_offer;     /* Client's whole-message proposal, or zero to use msize. */
} LoaderProfile;

static const LoaderProfile profiles[] = {
    {LOADER_MSIZE_256, LOADER_SMALL_CHILD_SIZE, 0, 0, 0},
    {LOADER_MSIZE_500, LOADER_MEDIUM_CHILD_SIZE, LOADER_SHORT_READ, 0, 0},
    {LOADER_MSIZE_128_KIB, LOADER_MEDIUM_CHILD_SIZE, 0, 1, 0},
    {LOADER_MSIZE_8_MIB, LOADER_MSIZE_8_MIB, 0, 1, 0},
    {LOADER_MSIZE_16_MIB, LOADER_MSIZE_16_MIB, 0, 1, LOADER_MSIZE_32_MIB},
}; /* Each child spans at least two data replies at its negotiated size. */

enum MovieNode
{
    MountRoot,   /* Root directory. */
    DomainOne,   /* First AVM1-to-AVM2 fixture. */
    DomainTwo,   /* Alternate ABC layout. */
    Invalid,     /* Truncated data shared by both tests. */
    Subfolder,   /* Relative load directory for AS3. */
    Nested,      /* Initial child of the AS3 Loader. */
    Leaf,        /* Second instance of the same child in a new domain. */
    Replacement  /* Successful recovery from invalid.swf. */
};

static const StyxRpcEntry entries[] = {
    {MountRoot, "/", 0555, 1}, {DomainOne, "one.swf", 0444, 0}, {DomainTwo, "two.swf", 0444, 0},
    {Invalid, "invalid.swf", 0444, 0}, {Subfolder, "sub", 0555, 1}, {Nested, "child.swf", 0444, 0},
    {Leaf, "leaf.swf", 0444, 0}, {Replacement, "replacement.swf", 0444, 0}
}; /* Stable node identities in the in-memory mount. */


/* EN: Return the physical parent of one nonroot fixture node.
 * RU: Вернуть физического родителя одного некорневого узла. */
static uint64_t parent_node(uint64_t id)
{
    return id == Nested || id == Leaf ? Subfolder : MountRoot;
}


/* EN: Enumerate image nodes below the requested directory.
 * RU: Перечислить образы под указанным каталогом. */
static const StyxRpcEntry *list(void *state, uint64_t parent, size_t index)
{
    (void)state;
    for (size_t i = 1; i < sizeof(entries) / sizeof(*entries); ++i)
    {
        if (parent_node(i) != parent)
        {
            continue;
        }
        if (!index)
        {
            return entries + i;
        }
        --index;
    }
    return NULL;
}


/* EN: Resolve a known node's metadata with its exact byte extent.
 * RU: Вернуть метаданные известного узла с точной длиной в байтах. */
static int describe(void *state, uint64_t id, StyxRpcNode *out)
{
    if (id >= sizeof(entries) / sizeof(*entries))
    {
        return 0;
    }
    Image *images = state;
    *out = (StyxRpcNode){.entry = entries[id], .parent = parent_node(id), .length = images[id].size};
    return 1;
}


/* EN: Borrow a stable immutable image for one read-only fid.
 * RU: Заимствовать неизменяемый образ для одного дескриптора на чтение. */
static int open_image(void *state, uint64_t id, unsigned mode, void **cookie)
{
    if (!id || id == Subfolder || id >= sizeof(entries) / sizeof(*entries) || mode != STYXRPC_READ)
    {
        return 0;
    }
    *cookie = (Image *)state + id;
    return 1;
}


/* EN: Fill up to count bytes of buffer from offset on the image in cookie.
 * Report the actual count in used. Reject an unexpected request size on the
 * observed file and count the Loader's one-byte EOF probes on the server thread.
 * RU: Скопировать в buffer до count байтов с offset из образа в cookie.
 * Выдать фактический размер в used. В потоке сервера проверять размер запросов
 * к наблюдаемому файлу и учитывать однобайтовые проверки EOF от Loader. */
static int read_image(void *cookie, uint64_t offset, void *buffer, size_t count, size_t *used)
{
    Image *image = cookie;
    const size_t available = offset < image->size ? image->size - (size_t)offset : 0;
    if (image->unit)
    {
        const size_t chunk = available < image->unit ? available : image->unit;
        const size_t expected = chunk ? chunk : 1;
        if (offset > image->size || count != expected)
        {
            fprintf(stderr, "Loader Tread at %llu requested %zu bytes, expected %zu\n",
                (unsigned long long)offset, count, expected);
            return 0;
        }
        if (!available)
        {
            ++image->eof_reads;
        }
    }
    if (!offset && image->first_read_limit && count > image->first_read_limit)
    {
        count = image->first_read_limit;
    }
    *used = count < available ? count : available;
    if (*used)
    {
        memcpy(buffer, image->bytes + (size_t)offset, *used);
    }
    return 1;
}


/* EN: Copy the SWF at path into the caller's storage and publish its view in
 * image. Return 0 if the file is absent, unreadable or has an invalid extent.
 * RU: Скопировать SWF по path в буфер storage вызывающего и заполнить image.
 * Вернуть 0, если файл отсутствует, недоступен или имеет неверную длину. */
static int read_fixture(Image *image, unsigned char *storage, const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        return 0;
    }
    image->bytes = storage;
    image->size = fread(storage, 1, MOVIE_FIXTURE_LIMIT, file);
    const int valid = !ferror(file) && feof(file) && image->size > 1;
    fclose(file);
    return valid;
}


/* EN: Count a fresh counter value from each successful AVM2 constructor.
 * RU: Подсчитать вывод начального значения каждым успешным конструктором AVM2. */
static FVM_Result trace(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *host)
{
    const char expected[] = "domain value 18";
    (void)context;
    (void)receiver;
    (void)out;
    if (argc != 1 || argv->type != FVM_VALUE_STRING || fvm_value_string_size(argv) != sizeof(expected) - 1 ||
        memcmp(argv->string, expected, sizeof(expected) - 1))
    {
        return FVM_ERROR;
    }
    ++*(unsigned int *)host;
    return FVM_OK;
}


/* EN: Install one AVM1 loadMovie action on a frame, using the URL and the nested clip name.
 * RU: Установить действие AVM1 loadMovie на кадр, передав URL и имя вложенного клипа. */
static FVM_Result load_frame(FVM_Context *context, FVM_Object *root, unsigned int frame, const char *url)
{
    const char target[] = "nested";
    const unsigned char load[] = {0x9a, 1, 0, 0x40, 0}; /* GetURL2 (load target), then End. */
    unsigned char actions[48] = {0x96, 0, 0, 0};  /* Push, counted body, string type. */
    size_t label = strlen(url) + 1;
    size_t size = 4 + label + 1 + sizeof(target);
    if (size + sizeof(load) > sizeof(actions))
    {
        return FVM_INVALID_ARGUMENT;
    }
    actions[1] = (unsigned char)(size - 3);
    memcpy(actions + 4, url, label);
    memcpy(actions + 5 + label, target, sizeof(target));
    memcpy(actions + size, load, sizeof(load));
    return fvm_movieclip_define_frame(context, root, frame, NULL, actions, size + sizeof(load));
}


/* EN: Advance one legacy frame and deliver its one queued request at the safe point.
 * RU: Продвинуть кадр AVM1 и применить его единственный запрос в безопасной точке. */
static int deliver(FVM_StyxRpcMovies *movies, FVM_Result expected)
{
    if (fvm_movieclip_advance(movies->context, movies->root, 1) != FVM_OK || movies->pending != 1)
    {
        return 0;
    }
    fvm_styxrpc_movies_finish(movies, 1);
    return movies->last == expected && !movies->pending;
}


/* EN: Load through real VFS fids, reject a malformed update and continue with the same clip.
 * RU: Загрузить через реальные дескрипторы VFS, отклонить повреждённую замену и сохранить клип. */
static int playback(FVM_Runtime *runtime, StyxClient *session, FVM_ExecutionMode mode)
{
    const unsigned char avm1[] = {'F', 'W', 'S', 8, 24, 0, 0, 0, 8, 0, 0, 12, 4, 0, 64, 0, 64, 0, 64, 0, 64, 0, 0, 0};
    unsigned int traces = 0;
    FVM_StyxRpcMovies movies = {0};
    movies.session = session;
    movies.limit = FVM_SWF_DEFAULT_LIMIT;
    FVM_Value args[2], child, source, ignored;
    fvm_value_string(args, "nested");
    fvm_value_number(args + 1, 1);
    FVM_Context *context = NULL;
    int ok = fvm_context_create(runtime, &context) == FVM_OK;
    if (ok)
    {
        movies.context = context;
        ok = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
            fvm_load_memory(context, avm1, sizeof(avm1)) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
            fvm_swf_root(context, &movies.root) == FVM_OK && fvm_styxrpc_movies_bind(&movies) == FVM_OK &&
            fvm_avm1_set_trace_rooted(context, trace, &traces, NULL) == FVM_OK &&
            fvm_object_call(context, movies.root, "createEmptyMovieClip", 2, args, &child) == FVM_OK &&
            child.type == FVM_VALUE_OBJECT && load_frame(context, movies.root, 1, "one.swf") == FVM_OK &&
            load_frame(context, movies.root, 2, "invalid.swf") == FVM_OK &&
            load_frame(context, movies.root, 3, "two.swf") == FVM_OK &&
            deliver(&movies, FVM_OK) && traces == 0 && deliver(&movies, FVM_INVALID_ARGUMENT) && traces == 1 &&
            fvm_movieclip_get_source(context, child.object, &source) == FVM_OK && !strcmp(source.string, "/one.swf") &&
            deliver(&movies, FVM_OK) && traces == 1 &&
            fvm_movieclip_advance(context, movies.root, 1) == FVM_OK && traces == 2 &&
            movies.loaded == 2 && movies.failed == 1 && fvm_movieclip_unload(context, child.object) == FVM_OK &&
            fvm_object_call(context, movies.root, "stop", 0, NULL, &ignored) == FVM_OK &&
            fvm_movieclip_advance(context, movies.root, 1) == FVM_OK && traces == 2;
        fvm_styxrpc_movies_finish(&movies, 0);
        fvm_context_destroy(context);
    }
    if (!ok)
    {
        fprintf(stderr, "Styx AVM2 playback mode %d: traces=%u, loaded=%lu, failed=%lu, last=%d\n",
            mode, traces, movies.loaded, movies.failed, movies.last);
    }
    return ok;
}


/* EN: Indices of the AS3 trace events checked by the fixture.
 * RU: Индексы событий трассы AS3, которые проверяет сценарий. */
typedef enum LoaderEvent
{
    LoaderComplete, /* A request delivered its complete event. */
    LoaderNested,   /* The loaded child's own request completed. */
    LoaderError,    /* The malformed movie produced ioError. */
    LoaderUnload,   /* The requested movie was removed. */
    LoaderCancel,   /* A separate Loader was closed from its open listener. */
    LoaderProgress, /* A data reply advanced a request. */
    LoaderEvents    /* Number of observed event kinds. */
} LoaderEvent;


/* EN: Track event counts and the first child's byte progress on the owner.
 * RU: Хранить счётчики событий и прогресс чтения первого потомка у владельца. */
typedef struct LoaderTrace
{
    const Image *child;                 /* Borrowed fixture with the expected extent and I/O unit. */
    unsigned int events[LoaderEvents];  /* Counts in the same order as the trace prefixes. */
    size_t loaded;                      /* Last verified byte count of the first child. */
    unsigned int tick;                  /* Current owner tick, starting at one. */
    unsigned int progress_tick;         /* Tick of the first child's most recent progress event. */
} LoaderTrace;


/* EN: Match the first child's progress text to one data reply on this tick.
 * Update output on success and return FVM_ERROR for a different byte count.
 * RU: Сверить текст text о прогрессе первого потомка с одним ответом за такт.
 * При успехе обновить output, при неверном счётчике вернуть FVM_ERROR. */
static FVM_Result check_progress(LoaderTrace *output, const char *text)
{
    const Image *child = output->child;
    const size_t unit = !output->loaded && child->first_read_limit ? child->first_read_limit : child->unit;
    const size_t remaining = child->size - output->loaded;
    const size_t next = output->loaded + (remaining < unit ? remaining : unit);
    size_t loaded, total;
    if (!remaining || output->progress_tick == output->tick ||
        sscanf(text, "%zu %zu", &loaded, &total) != 2 || loaded != next || total != child->size)
    {
        fprintf(stderr, "Loader progress on tick %u: got %s, expected %zu %zu after %zu\n",
            output->tick, text, next, child->size, output->loaded);
        return FVM_ERROR;
    }
    output->loaded = loaded;
    output->progress_tick = output->tick;
    return FVM_OK;
}


/* EN: Capture Loader events in state from the argc values in args and validate
 * the first child's progress. Return FVM_ERROR for an unexpected trace.
 * The owner supplies context and receiver. This callback leaves result unused.
 * RU: Сохранить число событий Loader и первые счётчики байтов из args в state.
 * Вернуть FVM_ERROR при ошибке разбора. Владелец передаёт context и receiver.
 * Обработчик не записывает result. */
static FVM_Result loader_trace(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *args, FVM_Value *result, void *state)
{
    (void)context;
    (void)receiver;
    (void)result;
    static const char *const prefixes[LoaderEvents] = {
        "complete ", "nested ready /sub/leaf.swf", "ioError ", "unload null 0", "cancel open", "progress "
    }; /* AS3 trace prefixes indexed by LoaderEvent. */
    LoaderTrace *output = state;
    if (argc != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    for (size_t i = 0; i < LoaderEvents; ++i)
    {
        size_t length = strlen(prefixes[i]);
        if (fvm_value_string_size(args) >= length && !memcmp(args[0].string, prefixes[i], length))
        {
            ++output->events[i];
            if (i == LoaderProgress && !output->events[LoaderComplete])
            {
                return check_progress(output, args[0].string + length);
            }
        }
    }
    return FVM_OK;
}


/* EN: Run main in runtime and mode, using session for the padded child.
 * Return 1 if profile's expected events and byte counts were observed.
 * Borrow all inputs during playback.
 * RU: Выполнить main в runtime и mode, читая дополненный файл child по session.
 * Вернуть 1 при ожидаемых событиях и счётчиках байтов из profile.
 * Заимствовать входные данные на время воспроизведения. */
static int loader_playback(FVM_Runtime *runtime, StyxClient *session, const Image *main,
    const Image *child, const LoaderProfile *profile, FVM_ExecutionMode mode)
{
    FVM_StyxRpcMovies movies = {0};
    LoaderTrace output = {.child = child};
    const unsigned int expected[] = {2, profile->nested_completed, 1, 2, 1};
    movies.session = session;
    movies.limit = FVM_SWF_DEFAULT_LIMIT;
    int ok = fvm_context_create(runtime, &movies.context) == FVM_OK;
    if (ok)
    {
        FVM_Context *context = movies.context;
        ok = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
            fvm_load_memory(context, main->bytes, main->size) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
            fvm_swf_root(context, &movies.root) == FVM_OK && fvm_styxrpc_movies_bind(&movies) == FVM_OK &&
            fvm_avm1_set_trace_rooted(context, loader_trace, &output, NULL) == FVM_OK;
        for (output.tick = 1; ok && output.tick <= LOADER_TICKS; ++output.tick)
        {
            ok = fvm_movieclip_advance(context, movies.root, 1) == FVM_OK;
        }
        ok = ok && !movies.pending;
        fvm_context_destroy(context);
    }
    if (!ok || memcmp(output.events, expected, sizeof(expected)) || output.loaded != child->size)
    {
        fprintf(stderr, "Styx Loader mode %d msize %u: events %u/%u/%u/%u/%u/%u, child read %zu of %zu bytes\n",
            mode, profile->msize, output.events[LoaderComplete], output.events[LoaderNested], output.events[LoaderError],
            output.events[LoaderUnload], output.events[LoaderCancel], output.events[LoaderProgress], output.loaded, child->size);
        return 0;
    }
    return 1;
}


/* EN: Serve images over a fresh Styx connection using profile's sizes.
 * Run AVM1 and AVM2 in both modes of runtime and return 1 if all checks pass.
 * Borrow images and main until the provider thread stops.
 * RU: Обслужить images по новой сессии Styx с размерами из profile.
 * Выполнить AVM1 и AVM2 в обоих режимах runtime и вернуть 1 при успехе.
 * Заимствовать images и main до остановки потока провайдера. */
static int check_mount(FVM_Runtime *runtime, Image *images, const Image *main, const LoaderProfile *profile)
{
    const Image *original = images + Leaf;
    unsigned char *padded = malloc(profile->child_size);
    if (!padded || !test_movie_assets_pad_metadata(original->bytes, original->size, padded, profile->child_size))
    {
        fprintf(stderr, "Cannot prepare the Loader fixture of %zu bytes\n", profile->child_size);
        free(padded);
        return 0;
    }
    Image *child = images + Nested;
    *child = (Image){.bytes = padded, .size = profile->child_size,
        .unit = profile->msize - LOADER_STYX_HEADER_RESERVE, .first_read_limit = profile->first_read_limit};
    char server_msize[16];
    snprintf(server_msize, sizeof(server_msize), "%u", profile->msize);
    const unsigned int proposal = profile->client_offer ? profile->client_offer : profile->msize;
    const StyxRpcTree tree = {{list, open_image, read_image, NULL, NULL}, describe};
    MovieAssets provider = {0};
    int ok = setenv("STYX_MSIZE", server_msize, 1) == 0 &&
        test_movie_assets_mount(&provider, &tree, images, proposal) &&
        playback(runtime, provider.client, FVM_EXECUTION_INTERPRETER) &&
        playback(runtime, provider.client, FVM_EXECUTION_JIT) &&
        loader_playback(runtime, provider.client, main, child, profile, FVM_EXECUTION_INTERPRETER) &&
        loader_playback(runtime, provider.client, main, child, profile, FVM_EXECUTION_JIT);
    test_movie_assets_stop(&provider);
    if (ok && child->eof_reads != 2U)
    {
        fprintf(stderr, "Styx Loader msize %u: got %u EOF probes across both engines, expected two\n",
            profile->msize, child->eof_reads);
        ok = 0;
    }
    *child = *original;
    free(padded);
    return ok;
}


/* EN: Load the five fixture paths in argv and test the selected Styx
 * sessions. Return EXIT_FAILURE for an invalid argc, fixture or playback.
 * RU: Прочитать пять файлов из argv и проверить выбранные размеры сессий Styx.
 * Вернуть EXIT_FAILURE при неверном argc, ошибке файлов или воспроизведения. */
int main(int argc, char **argv)
{
    Image images[sizeof(entries) / sizeof(*entries)] = {0};
    Image loader_main = {0};
    Image *const fixtures[] = {images + DomainOne, images + DomainTwo, &loader_main, images + Nested, images + Replacement};
    unsigned char storage[sizeof(fixtures) / sizeof(*fixtures)][MOVIE_FIXTURE_LIMIT];
    if (argc != 1 + (int)(sizeof(fixtures) / sizeof(*fixtures)))
    {
        return EXIT_FAILURE;
    }
    for (size_t i = 0; i < sizeof(fixtures) / sizeof(*fixtures); ++i)
    {
        if (!read_fixture(fixtures[i], storage[i], argv[i + 1U]))
        {
            fprintf(stderr, "Cannot read Styx movie fixture %s\n", argv[i + 1U]);
            return EXIT_FAILURE;
        }
    }
    images[Invalid] = images[DomainTwo];
    --images[Invalid].size;
    images[Leaf] = images[Nested];
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    int ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK;
    for (size_t i = 0; ok && i < sizeof(profiles) / sizeof(*profiles); ++i)
    {
        ok = check_mount(runtime, images, &loader_main, profiles + i);
    }
    fvm_runtime_destroy(runtime);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
