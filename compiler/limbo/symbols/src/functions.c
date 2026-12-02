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
        size_t size = (size_t)(end - name);
        if (!size || !skip_declarations(&cursor, 0) || !skip_declarations(&cursor, 0) || !skip_type(&cursor, 0))
        {
            break;
        }
        table[i].name = malloc(size + 1);
        if (!table[i].name)
        {
            break;
        }
        memcpy(table[i].name, name, size);
        table[i].name[size] = '\0';
        table[i].pc = pc;
    }
    if (i != functions)
    {
        sblmap_free_functions(table, i);
        return NULL;
    }
    *count = functions;
    return table;
}


/* EN/RU: See sblmap.h. / См. sblmap.h. */
const char *sblmap_function(const SblMap *map, size_t pc)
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
    return first ? map->functions[first - 1].name : NULL;
}
