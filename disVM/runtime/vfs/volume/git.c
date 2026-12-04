/* Copyright (c) 2026 bhgv
 * EN: Read a pinned Git tree and its blobs through the native object database.
 * RU: Читать закреплённое дерево Git и его файлы через нативную базу объектов.
 */
#include <git2.h>
#include "tree.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct GitVolume
{
    int initialized; /* Owns one libgit2 initialization reference. */
    git_repository *repository; /* Owned local repository. */
    git_odb *odb; /* Owned object database for metadata scans. */
    git_object *root; /* Owned tree resolved once on mount. */
} GitVolume;

typedef struct GitReader
{
    git_object *blob; /* Owned blob keeps its raw bytes live. */
    const unsigned char *bytes; /* Borrowed from blob, NULL for an empty file. */
} GitReader;


/* EN: Free the owned blob reader before the outer provider reference is retired.
 * RU: Освободить дескриптор объекта до снятия внешней ссылки на провайдер. */
static void git_reader_close(void *state)
{
    GitReader *reader = state;
    git_object_free(reader->blob);
    free(reader);
}


/* EN: Open only the chosen blob, borrowing the already resolved tree.
 * RU: Открыть только выбранный файл из уже разрешённого дерева. */
static void *git_reader_open(void *state, const DVM_VolumeEntry *entry)
{
    GitVolume *volume = state;
    git_tree_entry *record = NULL;
    git_object *blob = NULL;
    if (git_tree_entry_bypath(&record, (const git_tree *)volume->root, entry->path) < 0)
    {
        return NULL;
    }
    int status = dvm_volume_cancelled() ? -1 : git_tree_entry_to_object(&blob, volume->repository, record);
    git_tree_entry_free(record);
    if (status < 0)
    {
        return NULL;
    }
    GitReader *reader = NULL;
    if (!dvm_volume_cancelled() && git_blob_rawsize((const git_blob *)blob) == entry->size)
    {
        reader = malloc(sizeof(*reader));
    }
    if (!reader)
    {
        git_object_free(blob);
        return NULL;
    }
    *reader = (GitReader){.blob = blob, .bytes = git_blob_rawcontent((const git_blob *)blob)};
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
        git_object_free(volume->root);
        git_odb_free(volume->odb);
        git_repository_free(volume->repository);
        git_libgit2_shutdown();
    }
    free(volume);
}


/* EN: Add a directory or blob from borrowed walk metadata, without loading file contents.
 * RU: Добавить каталог или файл из метаданных обхода без загрузки его содержимого. */
static int index_tree_entry(const char *parent, const git_tree_entry *record, void *context)
{
    DVM_VolumeTree *tree = context;
    GitVolume *volume = tree->state;
    git_filemode_t mode = git_tree_entry_filemode(record);
    if (mode != GIT_FILEMODE_TREE && mode != GIT_FILEMODE_BLOB && mode != GIT_FILEMODE_BLOB_EXECUTABLE)
    {
        return 0;
    }
    size_t size = 0;
    git_object_t kind = GIT_OBJECT_INVALID;
    const char *name = git_tree_entry_name(record);
    char original[DVM_NS_PATH_LIMIT], path[DVM_NS_PATH_LIMIT];
    size_t prefix = strlen(parent), length = strlen(name);
    if (prefix + length >= sizeof(original))
    {
        return -1;
    }
    memcpy(original, parent, prefix);
    memcpy(original + prefix, name, length + 1);
    if (!dvm_volume_path(original, path) || strcmp(path, original) ||
        (mode != GIT_FILEMODE_TREE && (git_odb_read_header(&size, &kind, volume->odb,
            git_tree_entry_id(record)) < 0 || kind != GIT_OBJECT_BLOB || size > LONG_MAX)))
    {
        return -1;
    }
    return dvm_volume_tree_add(tree, path, size, 0, (unsigned)mode, mode == GIT_FILEMODE_TREE, 1) ? 0 : -1;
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
    *error = "cannot initialize libgit2";
    if (git_libgit2_init() < 0)
    {
        git_destroy(volume);
        return NULL;
    }
    volume->initialized = 1;
    *error = "cannot open local Git repository";
    if (git_repository_open_ext(&volume->repository, repository, GIT_REPOSITORY_OPEN_NO_SEARCH, NULL) < 0 ||
        git_repository_odb(&volume->odb, volume->repository) < 0)
    {
        git_destroy(volume);
        return NULL;
    }
    git_object *selected = NULL;
    *error = "Git revision does not resolve to a tree";
    if (git_revparse_single(&selected, volume->repository, revision) < 0)
    {
        git_destroy(volume);
        return NULL;
    }
    int status = git_object_peel(&volume->root, selected, GIT_OBJECT_TREE);
    git_object_free(selected);
    DVM_VolumeTree *tree = status == 0 ? dvm_volume_tree_new(&reader, volume) : NULL;
    if (!tree)
    {
        git_destroy(volume);
        return NULL;
    }
    *error = "cannot index Git tree or one of its objects";
    DVM_Provider *provider = NULL;
    if (!git_tree_walk((const git_tree *)volume->root, GIT_TREEWALK_PRE, index_tree_entry, tree))
    {
        provider = dvm_volume_tree_publish(tree, 1);
    }
    if (!provider)
    {
        dvm_volume_tree_destroy(tree);
    }
    return provider;
}
