/* Copyright (c) 2026 bhgv
 * EN: Read a pinned Git tree and its blobs through the native object database.
 * RU: Читать закреплённое дерево Git и его файлы через нативную базу объектов.
 */
#include "git_api.h"
#include "tree.h"
#include <dlfcn.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

enum
{
    GitTree = 2, /* libgit2 tree object kind. */
    GitBlob = 3, /* libgit2 blob object kind. */
    GitWalkPreorder = 0, /* Directory callback precedes children. */
    GitNoSearch = 1, /* Resolve only the host-selected repository path. */
    GitDirectory = 0040000,
    GitFile = 0100644,
    GitExecutable = 0100755
};

typedef struct GitVolume
{
    void *library; /* Owned loader reference. */
    GitApi api; /* Bound public entry points. */
    int initialized; /* Owns one libgit2 initialization reference. */
    git_repository *repository; /* Owned local repository. */
    git_odb *odb; /* Owned object database for metadata scans. */
    git_object *root; /* Owned tree resolved once on mount. */
} GitVolume;

typedef struct GitReader
{
    GitVolume *volume; /* Borrowed under the provider reference. */
    git_object *blob; /* Owned blob keeps its raw bytes live. */
    const unsigned char *bytes; /* Borrowed from blob, NULL for an empty file. */
} GitReader;


/* EN: Bind the public API from a compatible shared library without a development SDK.
 * RU: Связать публичный API совместимой динамической библиотеки без SDK. */
static int load_git_api(GitVolume *volume)
{
    static const char *const names[] = {"libgit2.so.1.9", "libgit2.so.1.8", "libgit2.so.1.7",
        "libgit2.so.1.6", "libgit2.so.1.5", "libgit2.so.1.4", "libgit2.so.1.3", "libgit2.so.1.2",
        "libgit2.so.1.1", "libgit2.so.1.0", "libgit2.so", NULL};
    volume->library = dvm_volume_library(names);
    if (!volume->library)
    {
        return 0;
    }
#define DVM_GIT_BIND(result, name, args) \
    if (!dvm_volume_symbol(volume->library, #name, &volume->api.name, sizeof(volume->api.name))) return 0;
    DVM_GIT_FUNCTIONS(DVM_GIT_BIND)
#undef DVM_GIT_BIND
    volume->initialized = volume->api.git_libgit2_init() > 0;
    return volume->initialized;
}


/* EN: Free the owned blob reader before the outer provider reference is retired.
 * RU: Освободить дескриптор объекта до снятия внешней ссылки на провайдер. */
static void git_reader_close(void *state)
{
    GitReader *reader = state;
    reader->volume->api.git_object_free(reader->blob);
    free(reader);
}


/* EN: Open only the chosen blob, borrowing the already resolved tree.
 * RU: Открыть только выбранный файл из уже разрешённого дерева. */
static void *git_reader_open(void *state, const DVM_VolumeEntry *entry)
{
    GitVolume *volume = state;
    GitApi *api = &volume->api;
    git_tree_entry *record = NULL;
    git_object *blob = NULL;
    if (api->git_tree_entry_bypath(&record, (const git_tree *)volume->root, entry->path) < 0)
    {
        return NULL;
    }
    int status = dvm_volume_cancelled() ? -1 : api->git_tree_entry_to_object(&blob, volume->repository, record);
    api->git_tree_entry_free(record);
    if (status < 0)
    {
        return NULL;
    }
    GitReader *reader = NULL;
    if (!dvm_volume_cancelled() && api->git_blob_rawsize((const git_blob *)blob) == entry->size)
    {
        reader = malloc(sizeof(*reader));
    }
    if (!reader)
    {
        api->git_object_free(blob);
        return NULL;
    }
    *reader = (GitReader){.volume = volume, .blob = blob, .bytes = api->git_blob_rawcontent((const git_blob *)blob)};
    return reader;
}


/* EN: Copy a range already bounded by the generic tree stream; borrow reader and output.
 * RU: Скопировать диапазон, уже ограниченный дескриптором дерева; считыватель и выход заимствуются. */
static FVM_Result git_reader_read(void *state, long position, void *bytes, size_t count, size_t *received)
{
    const GitReader *reader = state;
    memcpy(bytes, reader->bytes + position, count);
    *received = count;
    return FVM_OK;
}


/* EN: Consume the owned repository, objects and library reference after the last open handle.
 * RU: Освободить репозиторий, объекты и ссылку на библиотеку после последнего дескриптора. */
static void git_destroy(void *state)
{
    GitVolume *volume = state;
    if (volume->initialized)
    {
        GitApi *api = &volume->api;
        api->git_object_free(volume->root);
        api->git_odb_free(volume->odb);
        api->git_repository_free(volume->repository);
        api->git_libgit2_shutdown();
    }
    if (volume->library)
    {
        dlclose(volume->library);
    }
    free(volume);
}


/* EN: Add a directory or blob from borrowed walk metadata, without loading file contents.
 * RU: Добавить каталог или файл из метаданных обхода без загрузки его содержимого. */
static int git_index_entry(const char *parent, const git_tree_entry *record, void *context)
{
    DVM_VolumeTree *tree = context;
    GitVolume *volume = tree->state;
    GitApi *api = &volume->api;
    int mode = api->git_tree_entry_filemode(record);
    if (mode != GitDirectory && mode != GitFile && mode != GitExecutable)
    {
        return 0;
    }
    size_t size = 0;
    int kind = 0;
    const char *name = api->git_tree_entry_name(record);
    char original[DVM_NS_PATH_LIMIT], path[DVM_NS_PATH_LIMIT];
    size_t prefix = strlen(parent), length = strlen(name);
    if (prefix + length >= sizeof(original))
    {
        return -1;
    }
    memcpy(original, parent, prefix);
    memcpy(original + prefix, name, length + 1);
    if (!dvm_volume_path(original, path) || strcmp(path, original) ||
        (mode != GitDirectory && (api->git_odb_read_header(&size, &kind, volume->odb,
            api->git_tree_entry_id(record)) < 0 || kind != GitBlob || size > LONG_MAX)))
    {
        return -1;
    }
    return dvm_volume_tree_add(tree, path, size, 0, (unsigned)mode, mode == GitDirectory, 1) ? 0 : -1;
}


/* EN: Resolve one host-selected tree and return an owned VFS provider or a static error message.
 * RU: Разрешить выбранное дерево Git и вернуть провайдер VFS либо статическое сообщение об ошибке. */
DVM_Provider *dvm_volume_git(const char *repository, const char *revision, const char **error)
{
    static const DVM_VolumeReader reader = {
        .open = git_reader_open, .read = git_reader_read, .close = git_reader_close, .destroy = git_destroy,
    };
    GitVolume *volume = calloc(1, sizeof(*volume));
    *error = "cannot allocate Git volume";
    if (!volume)
    {
        return NULL;
    }
    *error = "cannot load libgit2 1.x";
    if (!load_git_api(volume))
    {
        git_destroy(volume);
        return NULL;
    }
    GitApi *api = &volume->api;
    *error = "cannot open local Git repository";
    if (api->git_repository_open_ext(&volume->repository, repository, GitNoSearch, NULL) < 0 ||
        api->git_repository_odb(&volume->odb, volume->repository) < 0)
    {
        git_destroy(volume);
        return NULL;
    }
    git_object *selected = NULL;
    *error = "Git revision does not resolve to a tree";
    if (api->git_revparse_single(&selected, volume->repository, revision) < 0)
    {
        git_destroy(volume);
        return NULL;
    }
    int status = api->git_object_peel(&volume->root, selected, GitTree);
    api->git_object_free(selected);
    DVM_VolumeTree *tree = status == 0 ? dvm_volume_tree_new(&reader, volume) : NULL;
    if (!tree)
    {
        git_destroy(volume);
        return NULL;
    }
    *error = "cannot index Git tree or one of its objects";
    DVM_Provider *provider = NULL;
    if (!api->git_tree_walk((const git_tree *)volume->root, GitWalkPreorder, git_index_entry, tree))
    {
        provider = dvm_volume_tree_publish(tree, 1);
    }
    if (!provider)
    {
        dvm_volume_tree_destroy(tree);
    }
    return provider;
}
