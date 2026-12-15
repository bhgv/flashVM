/* Copyright (c) 2026 bhgv
 * EN: Exercise AVM1 loadMovie and AS3 Loader with independent domains in a memory Styx filesystem.
 * RU: Проверить AVM1 loadMovie и AS3 Loader с отдельными доменами в VFS Styx в памяти.
 */
#include "movie-assets.h"
#include "../../src/styxrpc/movie_load.h"
#include "../../src/swf/format_constants.h"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOVIE_LIMIT 32768U /* Per-file bound shared by the test reader and playback client. */
#define LOADER_METADATA_PADDING 20000U /* Make the first child span multiple Loader turns. */
#define LOADER_TICKS 48U /* Leaves time for all child prefixes and one nested load. */

typedef struct Image
{
    unsigned char bytes[MOVIE_LIMIT]; /* Immutable SWF content borrowed by open fids. */
    size_t size;                      /* Exact VFS extent, or zero for the mount root. */
} Image;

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


/* EN: Replace a little-endian 32-bit extent in the mutable fixture copy.
 * RU: Заменить 32-битную длину little-endian в изменяемой копии фильма. */
static void put_extent(unsigned char *bytes, size_t extent)
{
    for (unsigned int i = 0; i < 4; ++i)
    {
        bytes[i] = (unsigned char)(extent >> (i * 8));
    }
}


/* EN: Add trailing XML whitespace to the existing long Metadata tag. The
 * uncompressed image grew only in the test mount and retains its SWF code.
 * RU: Дописать пробелы в существующий длинный тег Metadata. Растёт только
 * несжатый образ внутри тестовой VFS, код SWF остаётся прежним. */
static int extend_metadata(Image *image)
{
    unsigned char *bytes = image->bytes;
    if (image->size < 9 || memcmp(bytes, "FWS", 3) || image->size > MOVIE_LIMIT - LOADER_METADATA_PADDING)
    {
        return 0;
    }
    size_t at = 8U + (5U + 4U * (bytes[8] >> 3) + 7U) / 8U + 4U;
    while (at + 2U <= image->size)
    {
        unsigned int header = bytes[at] | ((unsigned int)bytes[at + 1U] << 8);
        size_t length = header & 63U;
        const int extended = length == 63U;
        at += 2U;
        if (extended)
        {
            if (at + 4U > image->size)
            {
                return 0;
            }
            length = bytes[at] | ((size_t)bytes[at + 1U] << 8) | ((size_t)bytes[at + 2U] << 16) |
                ((size_t)bytes[at + 3U] << 24);
            at += 4U;
        }
        if (length > image->size - at)
        {
            return 0;
        }
        if ((header >> 6) == FVM_SWF_TAG_METADATA && extended && length && !bytes[at + length - 1U])
        {
            const size_t end = at + length - 1U;
            memmove(bytes + end + LOADER_METADATA_PADDING, bytes + end, image->size - end);
            memset(bytes + end, ' ', LOADER_METADATA_PADDING);
            image->size += LOADER_METADATA_PADDING;
            put_extent(bytes + at - 4U, length + LOADER_METADATA_PADDING);
            put_extent(bytes + 4U, image->size);
            return 1;
        }
        at += length;
    }
    return 0;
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


/* EN: Count complete, nested, I/O error, unload and cancel events from AS3.
 * RU: Подсчитать complete, вложенную загрузку, ошибку, выгрузку и отмену из AS3. */
static FVM_Result loader_trace(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *args, FVM_Value *result, void *state)
{
    (void)context;
    (void)receiver;
    (void)result;
    static const char *const prefixes[] = {"complete ", "nested ready /sub/leaf.swf", "ioError ", "unload null 0", "cancel open", "progress "};
    unsigned int *events = state;
    if (argc != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    for (size_t i = 0; i < sizeof(prefixes) / sizeof(*prefixes); ++i)
    {
        size_t length = strlen(prefixes[i]);
        if (fvm_value_string_size(args) >= length && !memcmp(args[0].string, prefixes[i], length))
        {
            ++events[i];
        }
    }
    return FVM_OK;
}


/* EN: Run the compiled Loader document on the attached Styx session.
 * RU: Запустить скомпилированный документ Loader в подключённой сессии Styx. */
static int loader_playback(FVM_Runtime *runtime, StyxClient *session, const Image *main, FVM_ExecutionMode mode)
{
    FVM_StyxRpcMovies movies = {0};
    unsigned int events[6] = {0};
    const unsigned int expected[] = {2, 1, 1, 2, 1};
    movies.session = session;
    movies.limit = MOVIE_LIMIT;
    int ok = fvm_context_create(runtime, &movies.context) == FVM_OK;
    if (ok)
    {
        FVM_Context *context = movies.context;
        ok = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
            fvm_load_memory(context, main->bytes, main->size) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
            fvm_swf_root(context, &movies.root) == FVM_OK && fvm_styxrpc_movies_bind(&movies) == FVM_OK &&
            fvm_avm1_set_trace_rooted(context, loader_trace, events, NULL) == FVM_OK;
        for (size_t i = 0; ok && i < LOADER_TICKS; ++i)
        {
            ok = fvm_movieclip_advance(context, movies.root, 1) == FVM_OK;
        }
        ok = ok && !movies.pending;
        fvm_context_destroy(context);
    }
    if (!ok || memcmp(events, expected, sizeof(expected)) || events[5] <= 3)
    {
        fprintf(stderr, "Styx Loader mode %d: complete=%u nested=%u error=%u unload=%u cancel=%u progress=%u\n",
            mode, events[0], events[1], events[2], events[3], events[4], events[5]);
        return 0;
    }
    return 1;
}


/* EN: Mount one in-memory Styx provider and reuse it in both execution modes.
 * RU: Смонтировать VFS Styx в памяти и использовать её в обоих режимах исполнения. */
int main(int argc, char **argv)
{
    Image images[sizeof(entries) / sizeof(*entries)] = {0};
    Image loader_main = {0};
    if (argc != 6 || !read_fixture(images + DomainOne, argv[1]) || !read_fixture(images + DomainTwo, argv[2]) ||
        !read_fixture(&loader_main, argv[3]) || !read_fixture(images + Nested, argv[4]) ||
        !read_fixture(images + Replacement, argv[5]))
    {
        return EXIT_FAILURE;
    }
    images[Invalid] = images[DomainTwo];
    --images[Invalid].size;
    images[Leaf] = images[Nested];
    if (!extend_metadata(images + Nested))
    {
        return EXIT_FAILURE;
    }
    const StyxRpcTree tree = {{list, open_image, read_image, NULL, NULL}, describe};
    MovieAssets provider = {0};
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    const int ok = test_movie_assets_mount(&provider, &tree, images) && fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK && playback(runtime, provider.client, FVM_EXECUTION_INTERPRETER) &&
        playback(runtime, provider.client, FVM_EXECUTION_JIT) &&
        loader_playback(runtime, provider.client, &loader_main, FVM_EXECUTION_INTERPRETER) &&
        loader_playback(runtime, provider.client, &loader_main, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    test_movie_assets_stop(&provider);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
