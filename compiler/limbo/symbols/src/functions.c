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


static int skip_type(const char **cursor, unsigned depth); /* Recursive declaration/type grammar below. */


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
        if (located && name_end != name)
        {
            SblLocal *slot = function->locals + function->local_count;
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
        if (!skip_type(cursor, 0) || !eol(cursor))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Traverse a counted declaration list without allocating types. depth
 * bounds nesting through the borrowed cursor. Return zero on malformed text.
 * RU: Пройти список объявлений с указанным числом элементов, без выделения
 * типов. depth ограничивает вложенность. При ошибке текста вернуть ноль. */
static int skip_declarations(const char **cursor, unsigned depth)
{
    uint32_t count;
    if (!sblmap_number(cursor, &count) || !eol(cursor))
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!field(cursor, ':') || !field(cursor, ':') || !field(cursor, ' ') ||
            !skip_type(cursor, depth) || !eol(cursor))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Skip the counted variants of a pick ADT at depth. A repeated layout
 * has an empty size after the source position. The cursor is borrowed.
 * RU: Пропустить варианты pick ADT на глубине depth. При повторе раскладки
 * за позицией идёт пустое поле размера. Указатель заимствуется. */
static int skip_tags(const char **cursor, unsigned depth)
{
    uint32_t count;
    if (!sblmap_number(cursor, &count) || !eol(cursor))
    {
        return 0;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!field(cursor, ' '))
        {
            return 0;
        }
        if (!eol(cursor) && (!line(cursor) || !skip_declarations(cursor, depth)))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Skip one encoded type at the borrowed cursor. Simple and composite
 * types may end immediately before the next record. Depth bounds recursion.
 * RU: Пропустить один тип. Следующая запись может начинаться сразу после
 * простого или составного типа. depth ограничивает рекурсию. */
static int skip_type(const char **cursor, unsigned depth)
{
    uint32_t operand;
    if (depth >= SYMBOL_DEPTH)
    {
        return 0;
    }
    while (**cursor && strchr("ACLR", **cursor))
    {
        ++*cursor;
    }
    char tag = **cursor;
    if (!tag)
    {
        return 0;
    }
    ++*cursor;
    switch (tag)
    {
        case '@':
            return sblmap_number(cursor, &operand) && eol(cursor);
        case 't':
            if (!sblmap_number(cursor, &operand) || **cursor != '.')
            {
                return 0;
            }
            ++*cursor;
            return skip_declarations(cursor, depth + 1);
        case 'F':
            return skip_declarations(cursor, depth + 1) && skip_type(cursor, depth + 1);
        case 'm':
            return line(cursor) && field(cursor, ' ') && skip_declarations(cursor, depth + 1);
        case 'a':
        case 'p':
            return line(cursor) && skip_declarations(cursor, depth + 1) &&
                (tag == 'a' || skip_tags(cursor, depth + 1));
        default:
            return strchr("BbfisnNP", tag) != NULL;
    }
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
        }
        free(functions[i].locals);
    }
    free(functions);
}


/* EN/RU: See map.h. / См. map.h. */
SblFunction *sblmap_read_functions(const char *tail, size_t pcs, size_t *count)
{
    uint32_t types, functions;
    const char *cursor = tail;
    if (!sblmap_number(&cursor, &types) || !eol(&cursor))
    {
        return NULL;
    }
    for (size_t i = 0; i < types; ++i)
    {
        if (!skip_type(&cursor, 0))
        {
            return NULL;
        }
    }
    if (!sblmap_number(&cursor, &functions) || !eol(&cursor) || !functions || functions > pcs ||
        functions > strlen(cursor))
    {
        return NULL;
    }
    SblFunction *table = calloc(functions, sizeof(*table));
    if (!table)
    {
        return NULL;
    }
    const char *limit = cursor + strlen(cursor);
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
            !read_locals(table + i, &cursor, limit) || !skip_type(&cursor, 0))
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
    *count = functions;
    return table;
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
