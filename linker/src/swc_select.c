/* Copyright (c) 2026 bhgv
 * EN: Select lazy ABC blocks through fixed package names and named resources.
 * RU: Отбирать ленивые блоки ABC по фиксированным именам пакетов и ресурсов.
 */
#include "swc_pool.h"
#include "swc_tags.h"
#include <stdlib.h>
#include <string.h>

typedef struct
{
    Slice package; /* Borrowed package URI. / URI пакета. */
    Slice local;   /* Borrowed local name. / Локальное имя. */
    size_t block;  /* Index in original library order. / Исходный индекс блока. */
} Export;

typedef struct
{
    Export *exports;                 /* Owned sorted name index. / Индекс имён. */
    size_t export_count;             /* Initialized name entries. / Число имён. */
    const SwlAbcBlock **blocks;      /* Borrowed ABC blocks in input order. / Блоки ABC. */
    size_t *pending;                 /* Owned queue of new blocks. / Очередь блоков. */
    size_t length;                   /* Occupied queue entries. / Число записей очереди. */
    unsigned char *selected;         /* Caller-owned bitmap. / Карта выбранных блоков. */
    size_t remaining;                /* Bound on matching duplicate names. / Лимит совпадений. */
    int exhausted;                   /* Name matching reached the cap. / Лимит исчерпан. */
} Selection;


/* EN: Compare two counted byte strings. / RU: Сравнить две строки с длинами. */
static int compare_slice(Slice a, Slice b)
{
    const size_t common = a.size < b.size ? a.size : b.size;
    const int prefix = common ? memcmp(a.data, b.data, common) : 0;
    return prefix ? prefix : (a.size > b.size) - (a.size < b.size);
}


/* EN: Sort the borrowed public names by package and local name.
 * RU: Упорядочить заимствованные имена по пакету и локальной части. */
static int compare(const void *left, const void *right)
{
    const Export *a = left;
    const Export *b = right;
    const int package = compare_slice(a->package, b->package);
    return package ? package : compare_slice(a->local, b->local);
}


/* EN: Put a valid block index on the queue once. / RU: Поставить индекс блока в очередь один раз. */
static void enqueue(Selection *selection, size_t index)
{
    if (!selection->selected[index])
    {
        selection->selected[index] = 1;
        selection->pending[selection->length++] = index;
    }
}


/* EN: Visit every block declaring the borrowed package and local name.
 * RU: Отметить все блоки с данным пакетом и локальным именем. */
static int match(Selection *selection, Slice package, Slice local)
{
    if (selection->exhausted || !selection->export_count)
    {
        return 0;
    }
    const Export key = {package, local, 0};
    size_t first = 0, last = selection->export_count;
    while (first < last)
    {
        const size_t middle = first + (last - first) / 2;
        if (compare(&selection->exports[middle], &key) < 0)
        {
            first = middle + 1U;
        }
        else
        {
            last = middle;
        }
    }
    const size_t begin = first;
    for (; first < selection->export_count && !compare(&selection->exports[first], &key); ++first)
    {
        if (!selection->remaining)
        {
            selection->exhausted = 1;
            return 0;
        }
        --selection->remaining;
        enqueue(selection, selection->exports[first].block);
    }
    return first != begin;
}


/* EN: Forward a pool name to the current selection. / RU: Передать имя пула текущему отбору. */
static void reference(void *user, Slice package, Slice local)
{
    match(user, package, local);
}


/* EN: Mark the class named by a borrowed SymbolClass string.
 * RU: Отметить класс по заимствованному имени SymbolClass. */
static int named_class(Selection *selection, const char *name)
{
    const char *dot = strrchr(name, '.');
    const char *part = dot ? dot + 1 : name;
    const Slice package = {(const unsigned char *)name, dot ? (size_t)(dot - name) : 0};
    const Slice local = {(const unsigned char *)part, strlen(part)};
    return match(selection, package, local);
}


/* EN: Keep every SWC class bound to a non-root symbol. Unknown bindings require fallback.
 * RU: Сохранить классы ресурсов SWC. Неизвестная привязка требует сохранить все блоки. */
static int resource_roots(Selection *selection, const SwlSwc *library)
{
    const unsigned char *bytes = library->storage;
    const size_t size = library->storage_size;
    size_t cursor;
    SwlWireTag record;
    if (!swl_wire_start(bytes, size, &cursor))
    {
        return 0;
    }
    while (swl_wire_tag(bytes, size, &cursor, &record))
    {
        if (record.code != WireSymbolClass)
        {
            continue;
        }
        size_t at = 2;
        if (record.size < at)
        {
            return 0;
        }
        const unsigned count = swl_wire_word(record.data);
        for (unsigned i = 0; i < count; ++i)
        {
            unsigned id;
            const char *name;
            if (!swl_wire_symbol(&record, &at, &id, &name) || (id && !named_class(selection, name)))
            {
                return 0;
            }
        }
    }
    return cursor == size;
}


/* EN: Index archive blocks and names, including roots with private traits.
 * RU: Индексировать блоки и имена архивов, включая скрипты с закрытыми объявлениями. */
static int index_exports(Selection *selection, const SwlAbcProject *project, size_t block_count)
{
    size_t definitions = 0, offset = 0;
    for (size_t i = 0; i < project->library_count; ++i)
    {
        const SwlSwc *library = &project->libraries[i];
        if (!library->retained || !library->definitions ||
            library->definition_count > SWL_LIMIT / sizeof(Export) - definitions)
        {
            return 0;
        }
        definitions += library->definition_count;
    }
    selection->exports = malloc(definitions * sizeof(*selection->exports));
    if (!selection->exports || !definitions)
    {
        return 0;
    }
    for (size_t i = 0; i < project->library_count; ++i)
    {
        const SwlSwc *library = &project->libraries[i];
        for (size_t j = 0; j < library->block_count; ++j)
        {
            selection->blocks[offset + j] = &library->blocks[j];
            if (library->retained[j])
            {
                enqueue(selection, offset + j);
            }
        }
        for (size_t j = 0; j < library->definition_count; ++j)
        {
            const SwlSwcDefinition *definition = &library->definitions[j];
            if (definition->block_index >= library->block_count ||
                !definition->package || !definition->name || !definition->name_size)
            {
                return 0;
            }
            const Export item = {
                {definition->package, definition->package_size},
                {definition->name, definition->name_size},
                offset + definition->block_index
            };
            selection->exports[selection->export_count++] = item;
        }
        offset += library->block_count;
    }
    qsort(selection->exports, selection->export_count, sizeof(*selection->exports), compare);
    return offset == block_count;
}


/* EN: Expand resource and project dependencies until the queue stops growing.
 * RU: Раскрывать зависимости проекта и ресурсов до конца очереди. */
static int closure(Selection *selection, const SwlAbcProject *project)
{
    if (project->document_class)
    {
        named_class(selection, project->document_class);
    }
    for (size_t i = 0; i < project->library_count; ++i)
    {
        const SwlSwc *library = &project->libraries[i];
        if (library->has_resources && !resource_roots(selection, library))
        {
            return 0;
        }
    }
    for (size_t i = 0; i < project->block_count; ++i)
    {
        if (!swl_abc_references(&project->blocks[i], reference, selection) || selection->exhausted)
        {
            return 0;
        }
    }
    for (size_t i = 0; i < selection->length; ++i)
    {
        if (!swl_abc_references(selection->blocks[selection->pending[i]], reference, selection) ||
            selection->exhausted)
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See swc_internal.h. / См. swc_internal.h. */
int swl_swc_select(const SwlAbcProject *project, size_t block_count, unsigned char *selected)
{
    Selection selection = {0};
    selection.selected = selected;
    selection.remaining = SWL_LIMIT / sizeof(Export); /* Bound repeated name matches. */
    selection.blocks = malloc(block_count * sizeof(*selection.blocks));
    selection.pending = malloc(block_count * sizeof(*selection.pending));
    const int ok = selection.blocks && selection.pending &&
        index_exports(&selection, project, block_count) && closure(&selection, project);
    free(selection.pending);
    free(selection.blocks);
    free(selection.exports);
    return ok;
}
