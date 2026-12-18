/* Copyright (c) 2026 bhgv
 * EN: Copy an immutable source index and exact SWD text for one read fid.
 * RU: Скопировать неизменяемый указатель и исходники SWD для одного fid чтения.
 */
#define _POSIX_C_SOURCE 200809L
#include "playback_internal.h"
#include "flashvm/source_debug.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SOURCE_PATH_LIMIT 256U /* Same authored path limit as source breakpoints. */
#define SOURCE_INDEX_ROW (SOURCE_PATH_LIMIT * 2U + 32U) /* Counted filename and text length. */


/* EN: Retrieve one source whose label can also identify a source breakpoint.
 * RU: Получить исходник с именем, допустимым и для точки останова. */
static int source(FVM_StyxRpcPlayback *playback, size_t index, const char **name, size_t *name_size,
    const char **text, size_t *text_size)
{
    size_t i;
    unsigned long id;
    if (playback->abc.count)
    {
        const FVM_PlaybackAbcSource *unit = &playback->abc.units[index];
        *name = unit->path;
        *name_size = strlen(unit->path);
        *text_size = unit->size;
        *text = NULL;
        return 1;
    }
    if (fvm_debug_source_at(playback->context, index, &id, name, name_size, text, text_size) != FVM_OK ||
        !*name_size || *name_size > SOURCE_PATH_LIMIT)
    {
        return 0;
    }
    for (i = 0; i < *name_size; ++i)
    {
        unsigned char byte = (unsigned char)(*name)[i];
        if (byte < 32 || byte == 127)
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See playback_internal.h. / См. playback_internal.h. */
int fvm_styxrpc_playback_sources(void *data, unsigned char **bytes, size_t *size)
{
    static const char digits[] = "0123456789abcdef";
    FVM_StyxRpcPlayback *playback = data;
    size_t count = 0, index, capacity, used;
    unsigned char *copy;
    const char *name, *text;
    size_t name_size, text_size;
    int header;
    if (!playback->context ||
        fvm_debug_source_count(playback->context, &count) != FVM_OK || count > 65536U)
    {
        count = 0;
    }
    if (playback->abc.count)
    {
        count = playback->abc.count;
    }
    capacity = count * SOURCE_INDEX_ROW + 32U;
    for (index = 0; index < count; ++index)
    {
        if (source(playback, index, &name, &name_size, &text, &text_size))
        {
            capacity += text_size;
        }
    }
    copy = malloc(capacity);
    if (!copy)
    {
        return 0;
    }
    header = snprintf((char *)copy, capacity, "%lu\n", playback->source_epoch);
    if (header <= 0 || (size_t)header >= capacity)
    {
        free(copy);
        return 0;
    }
    used = (size_t)header;
    for (index = 0; index < count; ++index)
    {
        if (source(playback, index, &name, &name_size, &text, &text_size))
        {
            size_t at;
            int length;
            for (at = 0; at < name_size; ++at)
            {
                const unsigned char byte = (unsigned char)name[at];
                copy[used++] = digits[byte >> 4];
                copy[used++] = digits[byte & 15];
            }
            length = snprintf((char *)copy + used, capacity - used, " %lu\n", (unsigned long)text_size);
            if (length <= 0 || (size_t)length >= capacity - used)
            {
                free(copy);
                return 0;
            }
            used += (size_t)length;
        }
    }
    copy[used++] = '\n';
    for (index = 0; index < count; ++index)
    {
        if (source(playback, index, &name, &name_size, &text, &text_size))
        {
            if (playback->abc.count)
            {
                fvm_playback_abc_copy_text(&playback->abc.units[index], copy + used);
            }
            else
            {
                memcpy(copy + used, text, text_size);
            }
            used += text_size;
        }
    }
    *bytes = copy;
    *size = used;
    return 1;
}
