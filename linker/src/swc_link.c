/* Copyright (c) 2026 bhgv
 * EN: Merge SWC dictionaries and ABC into one authored SWF 9 project.
 * RU: Связывать словари и ABC библиотек SWC с авторским проектом SWF 9.
 */
#include "swc_internal.h"
#include "swc_tags.h"
#include <stdlib.h>
#include <string.h>

#define SWL_CHARACTER_RESERVED 1U /* Output ID assigned to a definition. */
#define SWL_CHARACTER_BOUND 2U     /* Output ID assigned and bound to a class. */


/* EN: Retain the output dictionary and mappings for one input library at a time.
 * RU: Хранить словарь фильма и таблицы перенумерации текущей библиотеки. */
typedef struct
{
    unsigned char *used;   /* Character IDs retained by the output movie. */
    uint16_t *map;          /* From one library ID to its new movie ID. */
    unsigned char *types;  /* Original definition tag for each library ID. */
    unsigned next;         /* Next free output ID search start. */
    unsigned bindings;     /* Number of copied SymbolClass entries. */
    Buffer assets;         /* Owned relocated dictionary records. */
    Buffer classes;        /* Owned merged SymbolClass payload. */
} Dictionary;


/* EN: Locate the library prelude insertion points and reserve authored IDs.
 * RU: Найти позиции вклейки библиотеки и занять авторские ID. */
static int inspect_movie(const Buffer *movie, Dictionary *dictionary, size_t library_blocks,
    size_t *assets, size_t *classes)
{
    if (movie->size < 8)
    {
        return 0;
    }
    const unsigned char *body = movie->data + 8;
    const size_t size = movie->size - 8;
    size_t cursor;
    if (!swl_wire_start(body, size, &cursor))
    {
        return 0;
    }
    SwlWireTag record;
    size_t blocks = 0;
    while (swl_wire_tag(body, size, &cursor, &record))
    {
        if (swl_wire_definition(record.code))
        {
            if (record.size < 2)
            {
                return 0;
            }
            dictionary->used[swl_wire_word(record.data)] = SWL_CHARACTER_RESERVED;
        }
        if (record.code == WireAbc)
        {
            if (!blocks)
            {
                *assets = 8U + record.start;
                if (!library_blocks)
                {
                    *classes = *assets;
                }
            }
            if (++blocks == library_blocks)
            {
                *classes = 8U + cursor;
            }
        }
        if (record.code == WireEnd)
        {
            return *assets && *classes && cursor == size && !record.size;
        }
    }
    return 0;
}


/* EN: Give each definition in the selected library a globally unused UI16 ID.
 * RU: Назначить определениям библиотеки свободные ID UI16 фильма. */
static int assign_ids(Dictionary *dictionary, const SwlSwc *library)
{
    memset(dictionary->map, 0, SWL_CHARACTER_COUNT * sizeof(*dictionary->map));
    memset(dictionary->types, 0, SWL_CHARACTER_COUNT);
    size_t cursor;
    if (!swl_wire_start(library->storage, library->storage_size, &cursor))
    {
        return 0;
    }
    SwlWireTag record;
    while (swl_wire_tag(library->storage, library->storage_size, &cursor, &record))
    {
        if (!swl_wire_definition(record.code))
        {
            continue;
        }
        if (record.size < 2)
        {
            return 0;
        }
        const unsigned id = swl_wire_word(record.data);
        while (dictionary->next < SWL_CHARACTER_COUNT && dictionary->used[dictionary->next])
        {
            ++dictionary->next;
        }
        if (!id || dictionary->map[id] || dictionary->next == SWL_CHARACTER_COUNT)
        {
            return 0;
        }
        dictionary->map[id] = (uint16_t)dictionary->next;
        dictionary->types[id] = (unsigned char)record.code;
        dictionary->used[dictionary->next++] = SWL_CHARACTER_RESERVED;
    }
    return cursor == library->storage_size;
}


/* EN: Locate a PlaceObject2/3 character field and relocate it when supplied.
 * RU: Найти поле символа PlaceObject2/3 и заменить его при наличии. */
static int placement(unsigned code, unsigned char *data, size_t size, const uint16_t *map)
{
    const int extended = code == WirePlace3;
    size_t offset = extended ? 4U : 3U;
    if (size < offset || (data[0] & 0x80U))
    {
        return 0;
    }
    if (!(data[0] & 0x02U))
    {
        return 1; /* A move or property edit keeps the character already at this depth. */
    }
    if (extended && (data[1] & 0x18U)) /* Class name or an image with a character. */
    {
        const unsigned char *end = memchr(data + offset, 0, size - offset);
        if (!end)
        {
            return 0;
        }
        offset = (size_t)(end - data) + 1U;
    }
    return swl_wire_relocate(data + offset, size - offset, map);
}


/* EN: Relocate character references in an isolated sprite's frame stream.
 * RU: Перенумеровать ссылки на символы в собственных кадрах спрайта. */
static int sprite(unsigned char *data, size_t size, const uint16_t *map)
{
    size_t cursor = 4;
    unsigned frames = 0;
    SwlWireTag tag;
    while (swl_wire_tag(data, size, &cursor, &tag))
    {
        /* The record borrows from the output copy, so these bytes are mutable. */
        unsigned char *payload = data + (tag.data - data);
        switch (tag.code)
        {
        case WireEnd:
            return !tag.size && cursor == size && (!frames || frames == swl_wire_word(data + 2));
        case WireFrame:
            if (tag.size)
            {
                return 0;
            }
            ++frames;
            break;
        case WirePlace:
        case WireRemove:
        case WireStartSound:
        case WireVideoFrame:
            if (!swl_wire_relocate(payload, tag.size, map))
            {
                return 0;
            }
            break;
        case WirePlace2:
        case WirePlace3:
            if (!placement(tag.code, payload, tag.size, map))
            {
                return 0;
            }
            break;
        case WireRemove2: case WireLabel:
        case 18: case 19: case 45: case 66: /* Audio stream and tab order. */
            break;
        default:
            return 0;
        }
    }
    return 0;
}


/* EN: Copy a dictionary record and patch its ID and internal references.
 * RU: Скопировать ресурс и заменить его ID и вложенные ссылки. */
static int append_asset(Dictionary *dictionary, const SwlWireTag *record)
{
    Buffer *assets = &dictionary->assets;
    swl_tag(assets, record->code, record->data, record->size);
    if (assets->failed)
    {
        return 0;
    }
    unsigned char *payload = assets->data + assets->size - record->size;
    const uint16_t *map = dictionary->map;
    const unsigned original = record->size >= 2 ? dictionary->types[swl_wire_word(payload)] : 0;
    if (((record->code == WireFontInfo || record->code == WireFontInfo2) && original != WireFont) ||
        (record->code == WireFontZones && original != WireFont3) ||
        (record->code == WireTextSettings && original != WireText && original != WireText2 && original != WireEditText))
    {
        return 0;
    }
    if (!swl_wire_relocate(payload, record->size, map))
    {
        return 0;
    }
    switch (record->code)
    {
    case WireSprite:
        return sprite(payload, record->size, map);
    case WireButton2:
        return swl_wire_button2(payload, record->size, map);
    case WireButtonSound:
        return original == WireButton2 && swl_wire_button_sound(payload, record->size, map, dictionary->types);
    case WireShape: case WireShape2: case WireShape3: case WireShape4:
        return swl_wire_shape(record->code, payload, record->size, map);
    case WireMorph: case WireMorph2:
        return swl_wire_morph(record->code, payload, record->size, map);
    case WireText: case WireText2: case WireEditText:
        return swl_wire_text(record->code, payload, record->size, map, dictionary->types);
    default:
        return 1;
    }
}


/* EN: Keep linked sprite and button classes and omit the library movie's root binding.
 * RU: Сохранить привязки классов спрайтов и кнопок, пропуская корень библиотеки. */
static int append_bindings(Dictionary *dictionary, const SwlWireTag *record)
{
    if (record->size < 2)
    {
        return 0;
    }
    const unsigned count = swl_wire_word(record->data);
    size_t cursor = 2;
    for (unsigned i = 0; i < count; ++i)
    {
        unsigned id;
        const char *name;
        if (!swl_wire_symbol(record, &cursor, &id, &name))
        {
            return 0;
        }
        if (!id)
        {
            continue;
        }
        const unsigned int type = dictionary->types[id];
        const uint16_t mapped = dictionary->map[id];
        if ((type != WireSprite && type != WireButton2) || dictionary->used[mapped] == SWL_CHARACTER_BOUND ||
            dictionary->bindings == SWL_CHARACTER_COUNT - 1U)
        {
            return 0;
        }
        dictionary->used[mapped] = SWL_CHARACTER_BOUND;
        ++dictionary->bindings;
        swl_word(&dictionary->classes, mapped);
        swl_bytes(&dictionary->classes, name, strlen(name) + 1U);
    }
    return !dictionary->classes.failed && cursor == record->size;
}


/* EN: Stage the validated resources and symbol bindings of one open library.
 * RU: Подготовить ресурсы и привязки одной открытой библиотеки. */
static int append_library(Dictionary *dictionary, const SwlSwc *library)
{
    size_t cursor;
    if (!assign_ids(dictionary, library) || !swl_wire_start(library->storage, library->storage_size, &cursor))
    {
        return 0;
    }
    SwlWireTag record;
    while (swl_wire_tag(library->storage, library->storage_size, &cursor, &record))
    {
        if ((swl_wire_resource(record.code) && !append_asset(dictionary, &record)) ||
            (record.code == WireSymbolClass && !append_bindings(dictionary, &record)))
        {
            return 0;
        }
    }
    return cursor == library->storage_size;
}


/* EN: Sort borrowed class names without changing the order of the output tags.
 * RU: Сравнить заимствованные имена, сохраняя порядок выходных тегов. */
static int compare_names(const void *left, const void *right)
{
    return strcmp(*(const char *const *)left, *(const char *const *)right);
}


/* EN: Reject multiple output characters bound to one class name.
 * RU: Отклонить привязку одного имени класса к нескольким символам. */
static int binding_names(const Dictionary *dictionary, const char *root_class)
{
    const unsigned count = dictionary->bindings;
    if (!count)
    {
        return 1;
    }
    const char **names = malloc(count * sizeof(*names));
    if (!names)
    {
        return 0;
    }
    const SwlWireTag record = {0, dictionary->classes.data, dictionary->classes.size, WireSymbolClass};
    size_t cursor = 2;
    int ok = 1;
    for (unsigned i = 0; ok && i < count; ++i)
    {
        unsigned id;
        ok = swl_wire_symbol(&record, &cursor, &id, &names[i]) &&
            (!root_class || strcmp(root_class, names[i]) != 0);
    }
    if (ok)
    {
        qsort(names, count, sizeof(*names), compare_names);
        for (unsigned i = 1; ok && i < count; ++i)
        {
            ok = strcmp(names[i - 1], names[i]) != 0;
        }
    }
    free(names);
    return ok;
}


/* EN: Insert definitions before ABC and bindings between library and authored code.
 * RU: Вставить определения перед ABC и привязки между кодом библиотек и проекта. */
static int link_assets(const SwlAbcProject *project, const Buffer *movie, size_t library_blocks, Buffer *output)
{
    Dictionary dictionary = {0};
    dictionary.used = calloc(SWL_CHARACTER_COUNT, 1);
    dictionary.map = calloc(SWL_CHARACTER_COUNT, sizeof(*dictionary.map));
    dictionary.types = calloc(SWL_CHARACTER_COUNT, 1);
    dictionary.next = 1;
    size_t assets = 0, classes = 0;
    swl_word(&dictionary.classes, 0);
    int ok = dictionary.used && dictionary.map && dictionary.types &&
        inspect_movie(movie, &dictionary, library_blocks, &assets, &classes);
    for (size_t i = 0; ok && i < project->library_count; ++i)
    {
        if (project->libraries[i].has_resources)
        {
            ok = append_library(&dictionary, &project->libraries[i]);
        }
    }
    ok = ok && !dictionary.classes.failed && binding_names(&dictionary, project->document_class);
    if (ok)
    {
        swl_bytes(output, movie->data, assets);
        if (dictionary.assets.size)
        {
            swl_bytes(output, dictionary.assets.data, dictionary.assets.size);
        }
        swl_bytes(output, movie->data + assets, classes - assets);
        if (dictionary.bindings)
        {
            dictionary.classes.data[0] = (unsigned char)dictionary.bindings;
            dictionary.classes.data[1] = (unsigned char)(dictionary.bindings >> 8);
            swl_tag(output, WireSymbolClass, dictionary.classes.data, dictionary.classes.size);
        }
        swl_bytes(output, movie->data + classes, movie->size - classes);
    }
    ok = ok && !output->failed;
    free(dictionary.used);
    free(dictionary.map);
    free(dictionary.types);
    free(dictionary.assets.data);
    free(dictionary.classes.data);
    return ok;
}


/* EN: Capture the authored FWS for a dictionary merge without retaining writer input.
 * RU: Скопировать авторский FWS для связывания словарей. */
static int capture(void *user, const unsigned char *bytes, size_t size)
{
    Buffer *movie = user;
    swl_bytes(movie, bytes, size);
    return !movie->failed;
}


/* EN: Package the combined ABC and optional authored timeline through existing entry points.
 * RU: Упаковать общий ABC и необязательный таймлайн штатными функциями. */
static int assemble(const SwlOptions *options, const SwlAbcProject *project, const SwlAbcBlock *blocks,
    size_t count, unsigned target, int compressed, SwlWriter writer, void *user, char *error, size_t capacity)
{
    if (target)
    {
        const SwlAbcEncoding encoding = (SwlAbcEncoding)compressed;
        return project->scene ?
            swl_link_abc_scene_ex(project->scene, project->scene_size, blocks, count,
                project->document_class, target, encoding, writer, user, error, capacity) :
            swl_link_abc_movie_ex(options, blocks, count, project->document_class,
                target, encoding, writer, user, error, capacity);
    }
    return project->scene ? swl_link_abc_scene(project->scene, project->scene_size, blocks, count,
        project->document_class, compressed, writer, user, error, capacity) :
        swl_link_abc_movie(options, blocks, count, project->document_class, compressed, writer, user, error, capacity);
}


/* EN: Link the project with either whole archives or a conservative block selection.
 * RU: Связать проект со всеми архивами или с безопасным отбором блоков. */
static int link_project(const SwlOptions *options, const SwlAbcProject *project, unsigned target, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity, int reachable)
{
    if (!project || !writer || !project->blocks || !project->block_count ||
        project->block_count > SWL_OBJECT_LIMIT || project->library_count > SWL_OBJECT_LIMIT ||
        (project->library_count && !project->libraries) || (!project->scene && project->scene_size) ||
        (!target && compressed != 0 && compressed != 1))
    {
        return swl_fail(error, capacity, "invalid SWC project options");
    }
    if (target && !swl_validate_abc_target(target, (SwlAbcEncoding)compressed, error, capacity))
    {
        return 0;
    }
    if (!project->library_count)
    {
        return assemble(options, project, project->blocks, project->block_count, target, compressed, writer, user,
            error, capacity);
    }
    int has_resources = 0;
    size_t count = project->block_count;
    for (size_t i = 0; i < project->library_count; ++i)
    {
        const SwlSwc *library = &project->libraries[i];
        if (!library->storage || !library->blocks || !library->block_count ||
            library->block_count > SWL_OBJECT_LIMIT - count)
        {
            return swl_fail(error, capacity, "invalid or excessive SWC blocks");
        }
        count += library->block_count;
        has_resources |= library->has_resources;
    }
    SwlAbcBlock *blocks = malloc(count * sizeof(*blocks));
    if (!blocks)
    {
        return swl_fail(error, capacity, "cannot allocate SWC project blocks");
    }
    unsigned char selected[SWL_OBJECT_LIMIT] = {0};
    const int filtered = reachable && swl_swc_select(project, count - project->block_count, selected);
    size_t used = 0, input = 0;
    for (size_t i = 0; i < project->library_count; ++i)
    {
        const SwlSwc *library = &project->libraries[i];
        for (size_t j = 0; j < library->block_count; ++j, ++input)
        {
            if (!filtered || selected[input])
            {
                blocks[used++] = library->blocks[j];
            }
        }
    }
    memcpy(blocks + used, project->blocks, project->block_count * sizeof(*blocks));
    count = used + project->block_count;
    Buffer movie = {0};
    int ok = has_resources ?
        assemble(options, project, blocks, count, target, 0, capture, &movie, error, capacity) :
        assemble(options, project, blocks, count, target, compressed, writer, user, error, capacity);
    free(blocks);
    if (ok && has_resources)
    {
        Buffer merged = {0};
        if (link_assets(project, &movie, used, &merged))
        {
            ok = swl_finish_movie(&merged, compressed, writer, user, error, capacity);
        }
        else
        {
            free(merged.data);
            ok = swl_fail(error, capacity, "invalid SWC character reference, resource or class binding");
        }
    }
    free(movie.data);
    return ok;
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_link_swc_project(const SwlOptions *options, const SwlAbcProject *project, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity)
{
    return link_project(options, project, 0, compressed, writer, user, error, capacity, 0);
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_link_swc_reachable(const SwlOptions *options, const SwlAbcProject *project, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity)
{
    return link_project(options, project, 0, compressed, writer, user, error, capacity, 1);
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_link_swc_project_ex(const SwlOptions *options, const SwlAbcProject *project,
    unsigned swf_version, SwlAbcEncoding encoding, SwlWriter writer, void *user,
    char *error, size_t capacity)
{
    if (!swf_version)
    {
        return swl_fail(error, capacity, "invalid ABC movie target or options");
    }
    return link_project(options, project, swf_version, encoding, writer, user, error, capacity, 0);
}


/* EN/RU: See swl_swc.h. / См. swl_swc.h. */
int swl_link_swc_reachable_ex(const SwlOptions *options, const SwlAbcProject *project,
    unsigned swf_version, SwlAbcEncoding encoding, SwlWriter writer, void *user,
    char *error, size_t capacity)
{
    if (!swf_version)
    {
        return swl_fail(error, capacity, "invalid ABC movie target or options");
    }
    return link_project(options, project, swf_version, encoding, writer, user, error, capacity, 1);
}
