/* Copyright (c) 2026 bhgv
 * EN: Build one compact path index for a read-only container without extracting its files.
 * RU: Создать компактный индекс путей контейнера без извлечения файлов.
 */
#include "tree.h"
#include <stdlib.h>
#include <string.h>


/* EN: Allocate an empty tree; adopt the backend only on success.
 * RU: Выделить пустое дерево; принять backend только при успехе. */
DVM_VolumeTree *dvm_volume_tree_new(const DVM_VolumeReader *reader, void *state)
{
    DVM_VolumeTree *tree = calloc(1, sizeof(*tree));
    if (tree)
    {
        tree->reader = reader;
        tree->state = state;
    }
    return tree;
}


/* EN: Consume the owned index, names and backend.
 * RU: Освободить индекс, имена и принадлежащий дереву backend. */
void dvm_volume_tree_destroy(void *state)
{
    DVM_VolumeTree *tree = state;
    for (size_t i = 0; i < tree->count; i++)
    {
        free(tree->entries[i].path);
    }
    free(tree->entries);
    tree->reader->destroy(tree->state);
    free(tree);
}


/* EN: Append metadata with its own name copy to the unpublished tree.
 * RU: Добавить метаданные с копией имени в неопубликованное дерево. */
int dvm_volume_tree_add(DVM_VolumeTree *tree, const char *path, uint64_t size, uint64_t modified,
    unsigned mode, int directory, size_t ordinal)
{
    if (tree->count == tree->capacity)
    {
        size_t capacity = tree->capacity ? tree->capacity * 2 : 64;
        if (capacity < tree->capacity || capacity > SIZE_MAX / sizeof(*tree->entries))
        {
            return 0;
        }
        DVM_VolumeEntry *entries = realloc(tree->entries, capacity * sizeof(*entries));
        if (!entries)
        {
            return 0;
        }
        tree->entries = entries;
        tree->capacity = capacity;
    }
    char *copy = strdup(path);
    if (!copy)
    {
        return 0;
    }
    DVM_VolumeEntry *entry = &tree->entries[tree->count++];
    *entry = (DVM_VolumeEntry){.path = copy, .size = size, .modified = modified,
        .mode = dvm_volume_mode(path, mode, directory, 0), .directory = directory,
        .ordinal = ordinal, .children = SIZE_MAX, .next = SIZE_MAX};
    return 1;
}


/* EN: Sort borrowed entry records by path, with explicit metadata before inferred metadata.
 * RU: Сортировать записи по путям, ставя явные метаданные перед выведенными. */
static int compare_entry(const void *left, const void *right)
{
    const DVM_VolumeEntry *a = left, *b = right;
    int order = strcmp(a->path, b->path);
    if (order)
    {
        return order;
    }
    return (a->ordinal < b->ordinal) - (a->ordinal > b->ordinal);
}


/* EN: Find a canonical path in the sorted tree; SIZE_MAX means missing.
 * RU: Найти канонический путь в отсортированном дереве; SIZE_MAX означает отсутствие. */
size_t dvm_volume_tree_find(const DVM_VolumeTree *tree, const char *path)
{
    size_t first = 0, last = tree->count;
    while (first < last)
    {
        size_t middle = first + (last - first) / 2;
        int order = strcmp(path, tree->entries[middle].path);
        if (!order)
        {
            return middle;
        }
        if (order < 0)
        {
            last = middle;
        }
        else
        {
            first = middle + 1;
        }
    }
    return SIZE_MAX;
}


/* EN: Add each parent prefix once in sorted order, including the volume root.
 * RU: Добавить каждый родительский префикс один раз в порядке сортировки, включая корень. */
static int infer_parents(DVM_VolumeTree *tree)
{
    size_t originals = tree->count;
    const char *previous = "";
    if (!dvm_volume_tree_add(tree, ".", 0, 0, 0555, 1, 0))
    {
        return 0;
    }
    qsort(tree->entries, originals, sizeof(*tree->entries), compare_entry);
    for (size_t i = 0; i < originals; i++)
    {
        char parent[DVM_NS_PATH_LIMIT];
        const char *path = tree->entries[i].path;
        size_t shared = 0;
        while (path[shared] && path[shared] == previous[shared])
        {
            shared++;
        }
        for (const char *slash = strchr(path + shared, '/'); slash; slash = strchr(slash + 1, '/'))
        {
            size_t length = (size_t)(slash - path);
            memcpy(parent, path, length);
            parent[length] = '\0';
            if (!dvm_volume_tree_add(tree, parent, 0, 0, 0555, 1, 0))
            {
                return 0;
            }
        }
        previous = path;
    }
    return 1;
}


/* EN: Merge repeated directories and reject every ambiguous regular-file path.
 * RU: Объединить повторные каталоги и отклонить неоднозначные пути обычных файлов. */
static int merge_entries(DVM_VolumeTree *tree)
{
    size_t count = 0;
    qsort(tree->entries, tree->count, sizeof(*tree->entries), compare_entry);
    for (size_t i = 0; i < tree->count; i++)
    {
        DVM_VolumeEntry *entry = &tree->entries[i];
        if (count && !strcmp(tree->entries[count - 1].path, entry->path))
        {
            if (!entry->directory || !tree->entries[count - 1].directory)
            {
                return 0;
            }
            free(entry->path);
            entry->path = NULL;
            continue;
        }
        if (count != i)
        {
            tree->entries[count] = *entry;
            entry->path = NULL;
        }
        count++;
    }
    tree->count = count;
    return 1;
}


/* EN: Complete the borrowed index and link children in UTF-8 byte order.
 * RU: Завершить заимствованный индекс и связать детей в порядке байтов UTF-8. */
int dvm_volume_tree_index(DVM_VolumeTree *tree)
{
    if (!infer_parents(tree) || !merge_entries(tree))
    {
        return 0;
    }
    for (size_t i = tree->count; i > 0; i--)
    {
        DVM_VolumeEntry *entry = &tree->entries[i - 1];
        char parent[DVM_NS_PATH_LIMIT] = ".";
        const char *slash = strrchr(entry->path, '/');
        if (!strcmp(entry->path, "."))
        {
            continue;
        }
        if (slash)
        {
            size_t length = (size_t)(slash - entry->path);
            memcpy(parent, entry->path, length);
            parent[length] = '\0';
        }
        size_t index = dvm_volume_tree_find(tree, parent);
        if (index == SIZE_MAX || !tree->entries[index].directory)
        {
            return 0;
        }
        entry->next = tree->entries[index].children;
        tree->entries[index].children = i - 1;
    }
    return 1;
}
