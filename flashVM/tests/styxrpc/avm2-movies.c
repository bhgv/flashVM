/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM1 loadMovie of independent AVM2 movies from a memory Styx filesystem.
 * RU: Проверить AVM1 loadMovie двух независимых фильмов AVM2 из VFS Styx в памяти.
 */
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

#define MOVIE_LIMIT 4096U /* Per-file bound shared by the test reader and playback client. */

typedef struct Image
{
    unsigned char bytes[MOVIE_LIMIT]; /* Immutable SWF content borrowed by open fids. */
    size_t size;                      /* Exact VFS extent, or zero for the mount root. */
} Image;

static const StyxRpcEntry entries[] = {
    {0, "/", 0555, 1}, {1, "one.swf", 0444, 0}, {2, "two.swf", 0444, 0}, {3, "invalid.swf", 0444, 0}
}; /* Stable node identities in the in-memory mount. */


/* EN: Enumerate image nodes below the mount root.
 * RU: Перечислить файлы образов под корнем монтирования. */
static const StyxRpcEntry *list(void *state, uint64_t parent, size_t index)
{
    (void)state;
    return !parent && index < sizeof(entries) / sizeof(*entries) - 1 ? entries + index + 1 : NULL;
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
    *out = (StyxRpcNode){.entry = entries[id], .parent = 0, .length = images[id].size};
    return 1;
}


/* EN: Borrow a stable immutable image for one read-only fid.
 * RU: Заимствовать неизменяемый образ для одного дескриптора на чтение. */
static int open_image(void *state, uint64_t id, unsigned mode, void **cookie)
{
    if (!id || id >= sizeof(entries) / sizeof(*entries) || mode != STYXRPC_READ)
    {
        return 0;
    }
    *cookie = (Image *)state + id;
    return 1;
}


/* EN: Copy a counted read at offset, returning zero bytes at EOF or later.
 * RU: Скопировать данные с offset и вернуть нулевую длину от EOF. */
static int read_image(void *cookie, uint64_t offset, void *buffer, size_t count, size_t *used)
{
    const Image *image = cookie;
    *used = 0;
    if (offset < image->size)
    {
        size_t available = image->size - (size_t)offset;
        *used = count < available ? count : available;
        memcpy(buffer, image->bytes + (size_t)offset, *used);
    }
    return 1;
}


/* EN: Populate the memory filesystem before mounting it. The VM receives no host path.
 * RU: Заполнить файловую систему до монтирования. VM не получает путь хоста. */
static int read_fixture(Image *image, const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        return 0;
    }
    image->size = fread(image->bytes, 1, sizeof(image->bytes), file);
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
    movies.limit = MOVIE_LIMIT;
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


/* EN: Mount one in-memory Styx provider and reuse it in both execution modes.
 * RU: Смонтировать VFS Styx в памяти и использовать её в обоих режимах исполнения. */
int main(int argc, char **argv)
{
    Image images[sizeof(entries) / sizeof(*entries)] = {0};
    if (argc != 3 || !read_fixture(images + 1, argv[1]) || !read_fixture(images + 2, argv[2]))
    {
        return EXIT_FAILURE;
    }
    images[3] = images[2];
    --images[3].size;
    const StyxRpcTree tree = {{list, open_image, read_image, NULL, NULL}, describe};
    MovieAssets provider = {0};
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    const int ok = test_movie_assets_mount(&provider, &tree, images) && fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK && playback(runtime, provider.client, FVM_EXECUTION_INTERPRETER) &&
        playback(runtime, provider.client, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    test_movie_assets_stop(&provider);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
