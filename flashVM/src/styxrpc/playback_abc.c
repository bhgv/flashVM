/* Copyright (c) 2026 bhgv
 * EN: Decode the native AS3 source catalog without reading workspace files.
 * RU: Разбирать указатель исходников нативного AS3 без чтения файлов проекта.
 */
#include "playback_abc.h"
#include "flashvm/utf8.h"
#include <string.h>

#define ABC_SOURCE_LIMIT 65536U /* Same decoded UTF-8 limit as the native compiler. */

/* EN: Convert one validated ASCII hex digit, or return -1 for other input.
 * RU: Преобразовать шестнадцатеричную цифру ASCII либо вернуть -1. */
static int digit(unsigned char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    return value >= 'a' && value <= 'f' ? value - 'a' + 10 : -1;
}

/* EN: Decode a whole counted path, including its local C terminator.
 * RU: Декодировать путь с длиной и записать локальный нулевой байт. */
static int read_path(char *path, const unsigned char *bytes, size_t size)
{
    size_t offset;
    if (!size || (size & 1) || size / 2 > FVM_DEBUG_SOURCE_MAX)
    {
        return 0;
    }
    for (offset = 0; offset < size; offset += 2)
    {
        const int hi = digit(bytes[offset]);
        const int lo = digit(bytes[offset + 1]);
        const int value = hi * 16 + lo;
        if (hi < 0 || lo < 0 || value < 32 || value == 127)
        {
            return 0;
        }
        path[offset / 2] = (char)value;
    }
    path[size / 2] = 0;
    return fvm_utf8_validate(path, size / 2, NULL) == FVM_UTF8_OK;
}

/* EN/RU: See playback_abc.h. / См. playback_abc.h. */
int fvm_playback_abc_read(FVM_PlaybackAbcSources *out, const unsigned char *bytes, size_t size)
{
    const size_t header = sizeof(FVM_ABC_SOURCE_INDEX) - 1;
    FVM_PlaybackAbcSources result;
    memset(out, 0, sizeof(*out));
    if (size < header || memcmp(bytes, FVM_ABC_SOURCE_INDEX, header))
    {
        return 0;
    }
    memset(&result, 0, sizeof(result));
    bytes += header;
    size -= header;
    while (size)
    {
        const unsigned char *end = memchr(bytes, '\n', size);
        const unsigned char *space = end ? memchr(bytes, ' ', (size_t)(end - bytes)) : NULL;
        FVM_PlaybackAbcSource *unit;
        size_t used, length, i;
        if (!space || result.count == FVM_ABC_SOURCE_UNITS)
        {
            return -1;
        }
        unit = &result.units[result.count];
        length = (size_t)(end - (space + 1));
        if ((length & 1) || length / 2 > ABC_SOURCE_LIMIT ||
            !read_path(unit->path, bytes, (size_t)(space - bytes)))
        {
            return -1;
        }
        for (i = 0; i < result.count; ++i)
        {
            if (!strcmp(result.units[i].path, unit->path))
            {
                return -1;
            }
        }
        unit->text = space + 1;
        unit->size = length / 2;
        for (i = 0; i < length; ++i)
        {
            if (digit(unit->text[i]) < 0)
            {
                return -1;
            }
        }
        ++result.count;
        used = (size_t)(end - bytes) + 1;
        bytes += used;
        size -= used;
    }
    if (!result.count)
    {
        return -1;
    }
    *out = result;
    return 1;
}

/* EN/RU: See playback_abc.h. / См. playback_abc.h. */
void fvm_playback_abc_copy_text(const FVM_PlaybackAbcSource *source, unsigned char *out)
{
    size_t offset;
    for (offset = 0; offset < source->size; ++offset)
    {
        out[offset] = (unsigned char)(digit(source->text[2 * offset]) * 16 +
            digit(source->text[2 * offset + 1]));
    }
}
