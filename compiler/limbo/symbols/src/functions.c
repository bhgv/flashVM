/* Copyright (c) 2026 bhgv
 * EN: Retain the function directory from standard Limbo .sbl 2.1 symbols.
 * RU: Извлечение таблицы функций из стандартных символов Limbo .sbl 2.1.
 */
#include "map.h"
#include <stdlib.h>
#include <string.h>

#define SYMBOL_DEPTH 256U /* Bound nested type traversal when reading optional names. */


/* EN: Advance the borrowed cursor over LF or CRLF and report success.
 * RU: Пропустить LF или CRLF по заимствованному указателю и вернуть успех. */
static int eol(const char **cursor)
{
    if (**cursor == '\r' && (*cursor)[1] == '\n')
    {
        ++*cursor;
    }
    if (**cursor != '\n')
    {
        return 0;
    }
    ++*cursor;
    return 1;
}


/* EN: Skip through delimiter on the current borrowed line. Stop at
 * a terminator or NUL and report failure if the delimiter is absent.
 * RU: Пропустить данные до delimiter включительно. Остановиться на
 * конце строки или NUL и сообщить об отсутствии разделителя. */
static int field(const char **cursor, char delimiter)
{
    while (**cursor && **cursor != '\n' && **cursor != '\r')
    {
        if (*(*cursor)++ == delimiter)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Skip the rest of a borrowed line including its terminator.
 * RU: Пропустить остаток заимствованной строки и её перевод. */
static int line(const char **cursor)
{
    const char *end = strchr(*cursor, '\n');
    if (!end)
    {
        return 0;
    }
    *cursor = end + 1;
    return 1;
}


static int read_type(const char **cursor, const char *end, unsigned depth, SblType **out); /* Recursive declaration/type grammar below. */


/* EN: Copy an exact name from a borrowed delimited span.
 * RU: Скопировать имя из заимствованного диапазона между разделителями. */
static char *copy_name(const char *begin, const char *end)
{
    size_t size = (size_t)(end - begin);
    char *name = malloc(size + 1);
    if (name)
    {
        memcpy(name, begin, size);
        name[size] = '\0';
    }
    return name;
}


#include "types.inc"


/* EN: Decode the names of one frame partition. Keep advancing through the same
 * type grammar as the skip path. Negative or unnamed locations have no slot.
 * RU: Прочитать имена одной части кадра, используя прежний разбор типов.
 * Отрицательные и безымянные позиции не задают поле. */
static int read_locals(SblFunction *function, const char **cursor, const char *end)
{
    uint32_t count;
    if (!sblmap_number(cursor, &count) || !eol(cursor) ||
        count > (size_t)(end - *cursor) / 4 ||
        count > SIZE_MAX / sizeof(SblLocal) - function->local_count)
    {
        return 0;
    }
    if (count)
    {
        size_t total = function->local_count + count;
        SblLocal *locals = realloc(function->locals, total * sizeof(*locals));
        if (!locals)
        {
            return 0;
        }
        function->locals = locals;
    }
    for (size_t index = 0; index < count; ++index)
    {
        const char *start = *cursor;
        uint32_t offset;
        int located = sblmap_number(&start, &offset) && *start == ':';
        if (!field(cursor, ':'))
        {
            return 0;
        }
        const char *name = *cursor;
        if (!field(cursor, ':'))
        {
            return 0;
        }
        const char *name_end = *cursor - 1;
        if (!field(cursor, ' '))
        {
            return 0;
        }
        SblLocal *slot = NULL;
        if (located && name_end != name)
        {
            slot = function->locals + function->local_count;
            *slot = (SblLocal){0};
            slot->name = copy_name(name, name_end);
            if (!slot->name)
            {
                return 0;
            }
            slot->offset = offset;
            slot->kind = **cursor;
            slot->element = slot->kind == 'A' ? (*cursor)[1] : 0;
            ++function->local_count;
        }
        if (!read_type(cursor, end, 0, slot ? &slot->type : NULL) || !eol(cursor))
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See map.h. / См. map.h. */
void sblmap_free_functions(SblFunction *functions, size_t count)
{
    if (!functions)
    {
        return;
    }
    for (size_t i = 0; i < count; ++i)
    {
        free(functions[i].name);
        for (size_t slot = 0; slot < functions[i].local_count; ++slot)
        {
            free(functions[i].locals[slot].name);
            free_type(functions[i].locals[slot].type);
        }
        free(functions[i].locals);
    }
    free(functions);
}


/* EN/RU: See map.h. / См. map.h. */
static SblFunction *read_functions(const char *cursor, const char *limit, size_t pcs, uint32_t functions)
{
    SblFunction *table = calloc(functions, sizeof(*table));
    if (!table)
    {
        return NULL;
    }
    size_t i = 0;
    for (; i < functions; ++i)
    {
        uint32_t pc;
        if (!sblmap_number(&cursor, &pc) || *cursor != ':' || pc >= pcs || (i && table[i - 1].pc >= pc))
        {
            break;
        }
        const char *name = ++cursor;
        const char *end = strchr(name, '\n');
        if (!end)
        {
            break;
        }
        cursor = end + 1;
        if (end > name && end[-1] == '\r')
        {
            --end;
        }
        if (end == name || !read_locals(table + i, &cursor, limit) ||
            !read_locals(table + i, &cursor, limit) || !read_type(&cursor, limit, 0, NULL))
        {
            break;
        }
        table[i].name = copy_name(name, end);
        if (!table[i].name)
        {
            break;
        }
        table[i].pc = pc;
    }
    if (i != functions)
    {
        sblmap_free_functions(table, functions);
        return NULL;
    }
    return table;
}


/* EN/RU: See map.h. / См. map.h. */
void sblmap_read_functions(const char *tail, SblMap *map)
{
    uint32_t types, functions;
    const char *cursor = tail;
    const char *limit = tail + strlen(tail);
    if (!sblmap_number(&cursor, &types) || !eol(&cursor) || types > (size_t)(limit - cursor))
    {
        return;
    }
    SblType **indexed = types ? calloc(types, sizeof(*indexed)) : NULL;
    if (types && !indexed)
    {
        return;
    }
    for (size_t i = 0; i < types; ++i)
    {
        if (!read_type(&cursor, limit, 0, indexed + i))
        {
            sblmap_free_types(indexed, types);
            return;
        }
    }
    SblFunction *table = NULL;
    if (sblmap_number(&cursor, &functions) && eol(&cursor) && functions && functions <= map->count &&
        functions <= (size_t)(limit - cursor))
    {
        table = read_functions(cursor, limit, map->count, functions);
    }
    if (!table)
    {
        sblmap_free_types(indexed, types);
        return;
    }
    map->functions = table;
    map->function_count = functions;
    map->types = indexed;
    map->type_count = types;
}


/* EN: Locate the immutable function with the last entry at or before pc.
 * RU: Найти неизменяемую функцию с последним входом не позднее pc. */
static const SblFunction *find_function(const SblMap *map, size_t pc)
{
    if (!map || pc >= map->count)
    {
        return NULL;
    }
    size_t first = 0;
    size_t last = map->function_count;
    while (first < last)
    {
        size_t mid = first + (last - first) / 2;
        if (map->functions[mid].pc <= pc)
        {
            first = mid + 1;
        }
        else
        {
            last = mid;
        }
    }
    return first ? map->functions + first - 1 : NULL;
}


/* EN/RU: See sblmap.h. / См. sblmap.h. */
const char *sblmap_function(const SblMap *map, size_t pc)
{
    const SblFunction *function = find_function(map, pc);
    return function ? function->name : NULL;
}


/* EN/RU: See sblmap.h. / См. sblmap.h. */
const char *sblmap_local(const SblMap *map, size_t pc, uint32_t offset)
{
    const SblFunction *function = find_function(map, pc);
    const char *name = NULL;
    if (function)
    {
        for (size_t index = 0; index < function->local_count; ++index)
        {
            const SblLocal *local = function->locals + index;
            if (local->offset == offset)
            {
                if (name)
                {
                    return NULL;
                }
                name = local->name;
            }
        }
    }
    return name;
}


/* EN/RU: See sblmap.h. / См. sblmap.h. */
size_t sblmap_slots(const SblMap *map, size_t pc)
{
    const SblFunction *function = find_function(map, pc);
    return function ? function->local_count : 0;
}


/* EN/RU: See sblmap.h. / См. sblmap.h. */
SblResult sblmap_slot(const SblMap *map, size_t pc, size_t index, SblSlot *out)
{
    if (!map || !out)
    {
        return SBL_INVALID;
    }
    const SblFunction *function = find_function(map, pc);
    if (!function || index >= function->local_count)
    {
        return SBL_NOT_FOUND;
    }
    const SblLocal *local = function->locals + index;
    *out = (SblSlot){local->name, local->offset, local->kind, local->element};
    return SBL_OK;
}


/* EN/RU: See sblmap.h. / См. sblmap.h. */
const SblType *sblmap_slot_type(const SblMap *map, size_t pc, size_t index)
{
    const SblFunction *function = find_function(map, pc);
    if (!function || index >= function->local_count)
    {
        return NULL;
    }
    const SblLocal *local = function->locals + index;
    return sblmap_local(map, pc, local->offset) ? local->type : NULL;
}


/* EN/RU: See sblmap.h. / См. sblmap.h. */
const SblType *sblmap_resolve_type(const SblMap *map, const SblType *type)
{
    unsigned depth = 0;
    while (type && type->kind == '@')
    {
        if (!map || type->size >= map->type_count || depth++ >= SYMBOL_DEPTH)
        {
            return NULL;
        }
        type = map->types[type->size];
    }
    return type;
}
