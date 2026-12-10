/* Copyright (c) 2026 bhgv
 * EN: Copy source labels from Limbo debug symbols without touching a target heap.
 * RU: Копирование исходных имён Limbo без обращения к куче отлаживаемой задачи.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "script.h"
#include "script_symbols.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>

static pthread_mutex_t symbols_parser = PTHREAD_MUTEX_INITIALIZER; /* Shared generated parser. */


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
int dvm_script_symbol_is_generated(const char *path)
{
    const char *leaf = path ? strrchr(path, '/') : NULL;
    return path && !strcmp(leaf ? leaf + 1 : path, "__limbo_script_generated");
}


/* EN: Match an instruction to the same original start line and file.
 * RU: Сопоставить инструкцию с исходным файлом и начальной строкой. */
static int same_line(const SblMap *map, int pc, const SblEntry *origin)
{
    SblEntry entry;
    return sblmap_entry(map, pc, &entry) == SBL_OK && entry.start_file == origin->start_file &&
        entry.start_line == origin->start_line;
}


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
void dvm_script_symbols_span(const SblMap *map, const char *name, int pc, int instructions, char output[64])
{
    SblEntry origin;
    output[0] = 0;
    if (!map || !name || strcmp(sblmap_module(map), name) || pc < 0 || pc >= instructions ||
        sblmap_count(map) != (size_t)instructions || sblmap_entry(map, pc, &origin) != SBL_OK || !origin.start_line)
    {
        return;
    }
    int first = pc;
    int end = pc + 1;
    while (first > 0 && same_line(map, first - 1, &origin))
    {
        --first;
    }
    while (end < instructions && same_line(map, end, &origin))
    {
        ++end;
    }
    snprintf(output, 64, "%d %d", first, end);
}


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
SblMap *dvm_script_symbols_parse(const void *data, size_t size, char *error, size_t capacity)
{
    SblMap *map = NULL;
    pthread_mutex_lock(&symbols_parser);
    sblmap_parse(data, size, &map, error, capacity);
    pthread_mutex_unlock(&symbols_parser);
    return map;
}


/* EN/RU: See script.h. / См. script.h. */
void dvm_script_symbols_free(SblMap *symbols)
{
    sblmap_destroy(symbols);
}


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
void dvm_script_symbol_hex(char *output, size_t capacity, const char *value)
{
    size_t size = value ? strlen(value) : 0;
    if (!size || size > (capacity - 1) / 2)
    {
        memcpy(output, "-", 2);
        return;
    }
    dvm_script_bytes_hex(output, value, size);
}


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
void dvm_script_bytes_hex(char *output, const void *value, size_t size)
{
    static const char digits[] = "0123456789abcdef"; /* Hexadecimal wire alphabet. */
    const unsigned char *bytes = value;
    for (size_t byte = 0; byte < size; ++byte)
    {
        output[2 * byte] = digits[bytes[byte] >> 4];
        output[2 * byte + 1] = digits[bytes[byte] & 15];
    }
    output[2 * size] = 0;
}


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
void dvm_script_symbol_files(const SblMap *map, char *output, size_t capacity)
{
    size_t used = 0;
    output[0] = 0;
    for (size_t file = 0; file < sblmap_files(map); ++file)
    {
        char path[513];
        dvm_script_symbol_hex(path, sizeof(path), sblmap_file(map, file));
        size_t length = strlen(path);
        if (path[0] == '-')
        {
            continue;
        }
        if (length + 2 > capacity - used)
        {
            break;
        }
        memcpy(output + used, path, length);
        used += length;
        output[used++] = ';';
        output[used] = 0;
    }
}


/* EN: Translate one scalar declaration to the debugger's numeric operand kind.
 * RU: Перевести тип скалярного объявления в вид числового операнда отладчика. */
static char numeric_slot(char tag)
{
    switch (tag)
    {
        case 'i':
        case 'B':
            return 'w';
        case 'b':
            return 'b';
        case 'f':
            return 'r';
        default:
            return 0;
    }
}


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
void dvm_script_symbol_slots(const SblMap *map, const char *name, int pc, int instructions,
                            char output[DVM_SCRIPT_SYMBOL_VIEW])
{
    output[0] = 0;
    if (!map || !name || strcmp(sblmap_module(map), name) || pc < 0 || pc >= instructions ||
        sblmap_count(map) != (size_t)instructions)
    {
        return;
    }
    size_t count = sblmap_slots(map, pc);
    size_t used = 0;
    for (size_t index = 0; index < count; ++index)
    {
        SblSlot slot;
        char label[513];
        if (sblmap_slot(map, pc, index, &slot) != SBL_OK)
        {
            output[0] = 0;
            return;
        }
        dvm_script_symbol_hex(label, sizeof(label), slot.name);
        char code[3] = {numeric_slot(slot.kind), 0, 0};
        if (slot.kind == 'A' && numeric_slot(slot.element))
        {
            code[0] = 'a';
            code[1] = numeric_slot(slot.element);
        }
        else if (!code[0])
        {
            code[0] = slot.kind && strchr("ARCLms", slot.kind) ? 'p' : '-';
        }
        size_t remaining = DVM_SCRIPT_SYMBOL_VIEW - used;
        int length = snprintf(output + used, remaining, "%u:%s:%s;", slot.offset, code, label);
        if (length < 0 || (size_t)length >= remaining || label[0] == '-')
        {
            output[0] = 0;
            return;
        }
        used += (size_t)length;
    }
}


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
void dvm_script_symbols_view(const SblMap *map, const char *name, int pc, int instructions,
                             char output[DVM_SCRIPT_SYMBOL_VIEW])
{
    SblEntry entry;
    output[0] = 0;
    if (!map || !name || strcmp(sblmap_module(map), name) || pc < 0 || pc >= instructions ||
        sblmap_count(map) != (size_t)instructions || sblmap_entry(map, pc, &entry) != SBL_OK ||
        !entry.start_line || entry.start_line > INT32_MAX || entry.start_column > INT32_MAX)
    {
        return;
    }
    char source[513];
    char function[161];
    dvm_script_symbol_hex(source, sizeof(source), sblmap_file(map, entry.start_file));
    if (source[0] == '-')
    {
        return;
    }
    dvm_script_symbol_hex(function, sizeof(function), sblmap_function(map, pc));
    size_t used = snprintf(output, DVM_SCRIPT_SYMBOL_VIEW, "%u %u %s %s ",
        entry.start_line, entry.start_column, source, function);
    size_t slot_start = used;
    size_t slots = sblmap_slots(map, pc);
    for (size_t i = 0; i < slots && i < 384; ++i)
    {
        SblSlot slot;
        if (sblmap_slot(map, pc, i, &slot) != SBL_OK || !slot.offset ||
            !sblmap_local(map, pc, slot.offset))
        {
            continue;
        }
        char local[81];
        dvm_script_symbol_hex(local, sizeof(local), slot.name);
        if (local[0] != '-')
        {
            size_t available = DVM_SCRIPT_SYMBOL_VIEW - used;
            int length = snprintf(output + used, available, "%s%u:%s",
                used == slot_start ? "" : ",", slot.offset, local);
            if (length < 0 || (size_t)length >= available)
            {
                output[used] = 0;
                break;
            }
            used += (size_t)length;
        }
    }
    if (used == slot_start)
    {
        memcpy(output + used, "-", 2);
    }
}


/* EN/RU: See script_symbols.h. / См. script_symbols.h. */
void dvm_script_symbols_line(const SblMap *map, const char *name, int line, int instructions,
                             char output[DVM_SCRIPT_SYMBOL_VIEW])
{
    size_t used = 0;
    output[0] = 0;
    if (!map || !name || strcmp(sblmap_module(map), name) || line < 1 || instructions < 1 ||
        sblmap_count(map) != (size_t)instructions)
    {
        return;
    }
    for (size_t file = 0; file < sblmap_files(map); ++file)
    {
        size_t pc;
        char path[513];
        if (sblmap_find(map, file, (uint32_t)line, 0, &pc) != SBL_OK)
        {
            continue;
        }
        dvm_script_symbol_hex(path, sizeof(path), sblmap_file(map, file));
        if (path[0] == '-')
        {
            continue;
        }
        size_t remaining = DVM_SCRIPT_SYMBOL_VIEW - used;
        int length = snprintf(output + used, remaining, "%s %zu\n", path, pc);
        if (length < 0 || (size_t)length >= remaining)
        {
            output[used] = 0;
            break;
        }
        used += (size_t)length;
    }
}
