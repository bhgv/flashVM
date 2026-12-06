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

static pthread_mutex_t symbols_parser = PTHREAD_MUTEX_INITIALIZER; /* Shared generated parser. */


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
    for (size_t byte = 0; byte < size; ++byte)
    {
        snprintf(output + 2 * byte, 3, "%02x", (unsigned char)value[byte]);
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
    for (unsigned word = 0; word < 32; ++word)
    {
        unsigned offset = (NREG + word) * IBY2WD;
        char local[81];
        dvm_script_symbol_hex(local, sizeof(local), sblmap_local(map, pc, offset));
        if (local[0] != '-')
        {
            used += snprintf(output + used, DVM_SCRIPT_SYMBOL_VIEW - used, "%s%u:%s",
                used == slot_start ? "" : ",", offset, local);
        }
    }
    if (used == slot_start)
    {
        memcpy(output + used, "-", 2);
    }
}
