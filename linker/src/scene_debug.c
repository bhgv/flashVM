/* Copyright (c) 2026 bhgv
 * EN: Map compiled source marks to the uncompressed SWF offsets used by FlashVM's SWD reader.
 * RU: Привязывать метки компилятора к смещениям распакованного SWF для штатного чтения SWD.
 */
#include "scene.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#define SWD_UNIT_MAX 4095U             /* Largest unit admitted by the View source marker. */
#define SWD_LINE_MAX 16385U            /* Largest one-based View source line. */
#define SWD_SOURCE_PUSH 0x96U          /* AVM1 Push, carrying one string operand. */
#define SWD_SOURCE_POP 0x17U           /* AVM1 Pop, which discards the marker string. */
#define SWD_FUNCTION 0x9bU             /* AVM1 DefineFunction. */
#define SWD_FUNCTION2 0x8eU            /* AVM1 DefineFunction2. */
#define SWD_FUNCTION2_HEADER 3U        /* Function2 register count and flags width. */
#define SWD_FUNCTION2_FLAGS 0x01ffU    /* Defined Function2 preload and suppression flags. */
#define SWD_ACTION_LONG 0x80U          /* Long AVM1 records carry a UI16 payload length. */
#define SWD_NESTING 8U                 /* Maximum nested action or sprite scopes. */
#define SWD_UNIT_STRIDE 128U           /* Frame slots reserved per authored MovieClip. */
#define SWD_RECORD_MAX 65536U          /* Maximum number of emitted records. */
#define SWD_BYTES_MAX (16U * 1024U * 1024U) /* FlashVM SWD reader's byte limit. */
#define SWD_MANIFEST_MAX (2U * 1024U * 1024U) /* Maximum counted source hex from the scene. */
#define SWD_VERSION 8U                 /* AVM1-compatible FWD version written by SWL. */
#define SWD_SCRIPT 0U                  /* Source unit record. */
#define SWD_OFFSET 1U                  /* Source line and absolute FWS offset. */
#define SWD_ID 3U                      /* SWD companion association record. */
#define SWD_END UINT32_MAX             /* End of SWD records. */
#define SWD_ID_BYTES 16U               /* Opaque association shared with the SWF DebugID tag. */
#define SWD_WORD_BYTES 2U              /* Width of a UI16 field. */
#define SWD_DWORD_BYTES 4U             /* Width of a UI32 field. */
#define SWD_TAG_LENGTH_BITS 6U         /* Short tag size occupies the low six bits. */
#define SWD_TAG_LONG_LENGTH 63U        /* Short tag field value which introduces a UI32 size. */
#define SWD_TAG_END 0U                 /* End of the current timeline. */
#define SWD_TAG_DO_ACTION 12U          /* Frame actions in the current timeline. */
#define SWD_TAG_DEFINE_SPRITE 39U      /* Sprite with its own timeline. */
#define SWD_TAG_DEBUG_ID 63U           /* DebugID matching the SWD association record. */
#define SWD_SPRITE_HEADER 4U           /* UI16 character ID and UI16 frame count. */
#define SWD_SWF_PREFIX 8U              /* Signature, version and declared uncompressed length. */
#define SWD_RECT_WIDTH_BITS 5U         /* Bit count prefix of the stage rectangle. */
#define SWD_RECT_COORDS 4U             /* Signed coordinates in the stage rectangle. */
#define SWD_FRAME_FIELDS 4U            /* Frame rate and count after the stage rectangle. */
#define SWD_BYTE_BITS 8U               /* Width in bits of one serialized byte. */

static const char line_prefix[] = "\036" "fvl:"; /* Private AVM1 source marker emitted by FIR. */


/* EN: Track source presence and the first exact bytecode copy for each unit.
 * RU: Хранить наличие исходника и первую точную копию байткода каждой единицы. */
typedef struct
{
    size_t body; /* First mapped block offset, zero before binding. */
    size_t size; /* Counted complete action block at body. */
    int named;   /* The manifest supplied this source. */
} Unit;


/* EN: Borrow the final movie and append checked SWD records to caller-owned storage.
 * RU: Заимствовать фильм и добавлять проверенные записи SWD в буфер вызывающей стороны. */
typedef struct
{
    const unsigned char *movie; /* Borrowed immutable FWS bytes. */
    Buffer *symbols;            /* Borrowed SWD buffer. */
    Unit *units;                /* Owned table, indexed by checked numeric source ID. */
    size_t records;             /* Total SWD records already written. */
    size_t marks;               /* Number of usable action offsets. */
} Map;


/* EN: Skip a terminated string ending before limit, or return NULL.
 * RU: Пропустить строку с нулём до limit либо вернуть NULL. */
static const unsigned char *past_string(const unsigned char *at, const unsigned char *limit)
{
    const unsigned char *end = memchr(at, 0, (size_t)(limit - at));
    return end ? end + 1 : NULL;
}


/* EN: Read or write little-endian fields whose extents were already checked.
 * RU: Прочитать или записать little-endian поле после проверки его границ. */
static uint32_t read_le(const unsigned char *bytes, unsigned count)
{
    uint32_t value = 0;
    for (unsigned i = 0; i < count; ++i)
    {
        value |= (uint32_t)bytes[i] << (SWD_BYTE_BITS * i);
    }
    return value;
}


/* EN: Write the exact little-endian width into already reserved storage.
 * RU: Записать поле little-endian указанной ширины в подготовленную память. */
static void write_le(unsigned char *bytes, unsigned count, uint32_t value)
{
    for (unsigned i = 0; i < count; ++i)
    {
        bytes[i] = (unsigned char)(value >> (SWD_BYTE_BITS * i));
    }
}


/* EN: Read one bounded, unsigned, nonempty decimal field.
 * RU: Прочитать непустое десятичное поле без знака с проверкой предела. */
static unsigned decimal(const char **at, const char *end, unsigned limit)
{
    unsigned value = 0;
    for (; *at < end && **at >= '0' && **at <= '9'; ++*at)
    {
        const unsigned digit = (unsigned)(**at - '0');
        if (digit > limit || value > (limit - digit) / 10U)
        {
            return 0;
        }
        value = value * 10U + digit;
    }
    return value;
}


/* EN: Decode a hex digit from a private source manifest. / RU: Декодировать цифру hex из списка исходников. */
static int nibble(char value)
{
    if (value >= '0' && value <= '9')
    {
        return value - '0';
    }
    return value >= 'a' && value <= 'f' ? value - 'a' + 10 : -1;
}


/* EN: Add one module and its exact original source bytes to the SWD.
 * RU: Добавить модуль и точные байты его исходника в SWD. */
static int script(Map *map, unsigned unit, const char *text, const char *end)
{
    Unit *source = &map->units[unit];
    const char *path = memchr(text, ' ', (size_t)(end - text));
    const char *limit = path ? path : end;
    char name[257];
    const unsigned frame = unit % SWD_UNIT_STRIDE;
    const unsigned clip = unit / SWD_UNIT_STRIDE;
    int size;
    if (source->named || text == limit || ((limit - text) & 1) ||
        ++map->records >= SWD_RECORD_MAX || !frame)
    {
        return 0;
    }
    if (path)
    {
        ++path;
        if (path == end || ((end - path) & 1) || (size_t)(end - path) / 2 >= sizeof(name))
        {
            return 0;
        }
        size = 0;
        while (path < end)
        {
            const int hi = nibble(*path++);
            const int lo = nibble(*path++);
            const int byte = hi * 16 + lo;
            if (hi < 0 || lo < 0 || byte < 32 || byte == 127)
            {
                return 0;
            }
            name[size++] = (char)byte;
        }
        name[size] = 0;
    }
    else
    {
        size = clip ? snprintf(name, sizeof(name), "MovieClip-%u/frame-%u.as", clip, frame) :
                      snprintf(name, sizeof(name), "Stage/frame-%u.as", frame);
    }
    swl_dword(map->symbols, SWD_SCRIPT);
    swl_dword(map->symbols, unit);
    swl_dword(map->symbols, 0);
    swl_bytes(map->symbols, name, (size_t)size + 1);
    while (text < limit)
    {
        const int hi = nibble(*text++);
        const int lo = nibble(*text++);
        if (hi < 0 || lo < 0 || (!hi && !lo))
        {
            return 0;
        }
        swl_byte(map->symbols, (unsigned)(hi * 16 + lo));
    }
    swl_byte(map->symbols, 0);
    source->named = 1;
    return 1;
}


/* EN: Parse counted "ID SPACE hex LF" records, accepting a final row without LF.
 * RU: Прочитать записи «номер пробел hex LF», допуская последний ряд без LF. */
static int scripts(Map *map, const char *text, size_t size)
{
    const char *end = text + size;
    while (text < end)
    {
        const unsigned unit = decimal(&text, end, SWD_UNIT_MAX);
        if (!unit || text == end || *text++ != ' ')
        {
            return 0;
        }
        const char *next = memchr(text, '\n', (size_t)(end - text));
        if (!script(map, unit, text, next ? next : end))
        {
            return 0;
        }
        text = next ? next + 1 : end;
    }
    return 1;
}


/* EN: Extract one complete marker at a valid action start. Require the exact unit,
 * positive line and ordinal, terminating NUL, and the companion Pop.
 * RU: Извлечь полную метку в начале действия. Проверить номер исходника,
 * положительные строку и порядковый номер, завершающий NUL и следующий Pop. */
static int mark(Map *map, size_t action, size_t start, size_t end, unsigned *unit)
{
    const unsigned char *raw = map->movie;
    if (end - start < sizeof(line_prefix) + 1 || raw[start] != 0 ||
        memcmp(raw + start + 1, line_prefix, sizeof(line_prefix) - 1) != 0)
    {
        return 1;
    }
    const char *at = (const char *)(raw + start + sizeof(line_prefix));
    const char *limit = (const char *)(raw + end - 1);
    const unsigned id = decimal(&at, limit, SWD_UNIT_MAX);
    if (!id || (*unit && *unit != id) || !map->units[id].named || at == limit || *at++ != ':')
    {
        return 0;
    }
    const unsigned line = decimal(&at, limit, SWD_LINE_MAX);
    if (!line || at == limit || *at++ != ':' || !decimal(&at, limit, SWD_RECORD_MAX) ||
        at != limit || *limit || raw[end] != SWD_SOURCE_POP || ++map->records >= SWD_RECORD_MAX)
    {
        return 0;
    }
    *unit = id;
    swl_dword(map->symbols, SWD_OFFSET);
    swl_dword(map->symbols, id);
    swl_dword(map->symbols, line);
    swl_dword(map->symbols, action);
    ++map->marks;
    return 1;
}


/* EN: Locate a View function's complete body, checking names, flags and both lengths.
 * RU: Найти полное тело функции View, проверяя имена, флаги и обе длины. */
static int function_bounds(const unsigned char *raw, size_t start, size_t header_end, size_t end,
    int function2, size_t *body, size_t *next)
{
    const unsigned char *limit = raw + header_end;
    const unsigned char *at = past_string(raw + start, limit);
    if (!at || (size_t)(limit - at) < SWD_WORD_BYTES)
    {
        return 0;
    }
    unsigned count = read_le(at, SWD_WORD_BYTES);
    at += SWD_WORD_BYTES;
    if (function2)
    {
        if ((size_t)(limit - at) < SWD_FUNCTION2_HEADER ||
            (read_le(at + 1, SWD_WORD_BYTES) & ~SWD_FUNCTION2_FLAGS))
        {
            return 0;
        }
        at += SWD_FUNCTION2_HEADER;
    }
    for (unsigned i = 0; i < count; ++i)
    {
        if (at == limit || !(at = past_string(at + function2, limit)))
        {
            return 0;
        }
    }
    if ((size_t)(limit - at) < SWD_WORD_BYTES)
    {
        return 0;
    }
    size_t length = read_le(at, SWD_WORD_BYTES);
    at += SWD_WORD_BYTES;
    *body = (size_t)(at - raw);
    if ((at != limit && (size_t)(limit - at) != length) || length > end - *body)
    {
        return 0;
    }
    *next = *body + length;
    return 1;
}


/* EN: Traverse exact AVM1 records, including framed function bodies produced
 * by View. Unknown long records are skipped by length, never searched as text.
 * RU: Обойти точные записи AVM1, включая тела функций View. Неизвестные длинные
 * записи пропускаются по длине без поиска текста внутри. */
static int actions(Map *map, size_t at, size_t end, unsigned depth, unsigned *unit)
{
    if (depth >= SWD_NESTING)
    {
        return 0;
    }
    const unsigned char *raw = map->movie;
    while (at < end)
    {
        const size_t action = at;
        const unsigned code = raw[at++];
        if (code < SWD_ACTION_LONG)
        {
            continue;
        }
        if (end - at < SWD_WORD_BYTES)
        {
            return 0;
        }
        const size_t size = read_le(raw + at, SWD_WORD_BYTES);
        at += SWD_WORD_BYTES;
        if (size > end - at)
        {
            return 0;
        }
        size_t next = at + size;
        if (code == SWD_SOURCE_PUSH && next < end && !mark(map, action, at, next, unit))
        {
            return 0;
        }
        if (code == SWD_FUNCTION || code == SWD_FUNCTION2)
        {
            size_t body;
            if (!function_bounds(raw, at, next, end, code == SWD_FUNCTION2, &body, &next) ||
                !actions(map, body, next, depth + 1, unit))
            {
                return 0;
            }
        }
        at = next;
    }
    return 1;
}


/* EN: Keep the first map for an exactly copied MovieClip definition.
 * FlashVM resolves the other placements by body bytes against that map->
 * RU: Оставить первую карту точной копии MovieClip. FlashVM свяжет остальные
 * размещения по байтам тела с той же картой. */
static int action_block(Map *map, size_t at, size_t end)
{
    const size_t first = map->symbols->size;
    const size_t records = map->records;
    const size_t marks = map->marks;
    unsigned unit = 0;
    if (!actions(map, at, end, 0, &unit))
    {
        return 0;
    }
    if (unit)
    {
        Unit *source = &map->units[unit];
        if (source->body)
        {
            const unsigned char *raw = map->movie;
            if (source->size != end - at || memcmp(raw + source->body, raw + at, source->size))
            {
                return 0;
            }
            map->symbols->size = first;
            map->records = records;
            map->marks = marks;
        }
        else
        {
            source->body = at;
            source->size = end - at;
        }
    }
    return 1;
}


/* EN: Inspect only timeline actions and nested sprite scopes in the compiled movie.
 * RU: Проверить только действия таймлайна и области спрайтов собранного ролика. */
static int timeline(Map *map, size_t at, size_t end, unsigned depth)
{
    const unsigned char *raw = map->movie;
    if (depth >= SWD_NESTING)
    {
        return 0;
    }
    while (end - at >= SWD_WORD_BYTES)
    {
        const unsigned long tag = read_le(raw + at, SWD_WORD_BYTES);
        at += SWD_WORD_BYTES;
        const unsigned code = (unsigned)(tag >> SWD_TAG_LENGTH_BITS);
        size_t size = tag & SWD_TAG_LONG_LENGTH;
        if (size == SWD_TAG_LONG_LENGTH)
        {
            if (end - at < SWD_DWORD_BYTES)
            {
                return 0;
            }
            size = read_le(raw + at, SWD_DWORD_BYTES);
            at += SWD_DWORD_BYTES;
        }
        if (size > end - at)
        {
            return 0;
        }
        if (code == SWD_TAG_DEBUG_ID)
        {
            return 0;
        }
        if (code == SWD_TAG_DO_ACTION && !action_block(map, at, at + size))
        {
            return 0;
        }
        if (code == SWD_TAG_DEFINE_SPRITE &&
            (size < SWD_SPRITE_HEADER || !timeline(map, at + SWD_SPRITE_HEADER, at + size, depth + 1)))
        {
            return 0;
        }
        if (code == SWD_TAG_END)
        {
            return size == 0 && at == end;
        }
        at += size;
    }
    return 0;
}


/* EN: Check the borrowed linked FWS and locate its first tag.
 * RU: Проверить собранный FWS и найти его первый тег. */
static size_t first_tag(const unsigned char *movie, size_t size)
{
    if (size <= SWD_SWF_PREFIX || size > SWL_SCENE_MOVIE_LIMIT ||
        memcmp(movie, "FWS", 3) || swl_u32(movie + SWD_DWORD_BYTES) != size)
    {
        return 0;
    }
    unsigned width = movie[SWD_SWF_PREFIX] >> (SWD_BYTE_BITS - SWD_RECT_WIDTH_BITS);
    size_t tags = SWD_SWF_PREFIX + SWD_FRAME_FIELDS +
        (SWD_RECT_WIDTH_BITS + SWD_RECT_COORDS * width + SWD_BYTE_BITS - 1) / SWD_BYTE_BITS;
    return tags < size - SWD_WORD_BYTES ? tags : 0;
}


/* EN: Derive a stable DebugID from the full movie and source manifest.
 * RU: Получить стабильный DebugID из всех байтов ролика и списка исходников. */
static void debug_id(const unsigned char *movie, size_t size, const char *manifest, size_t source_size,
    unsigned char id[SWD_ID_BYTES])
{
    unsigned long hash = crc32(0, (const unsigned char *)manifest, (unsigned)source_size);
    const unsigned parts = SWD_ID_BYTES / SWD_DWORD_BYTES;
    for (unsigned part = 0; part < parts; ++part)
    {
        size_t start = size * part / parts;
        size_t end = size * (part + 1U) / parts;
        hash = crc32(hash, movie + start, (unsigned)(end - start));
        write_le(id + part * SWD_DWORD_BYTES, SWD_DWORD_BYTES, (uint32_t)hash);
    }
}


/* EN/RU: See swl.h. / См. swl.h. */
int swl_build_swd(const void *fws, size_t size, const char *manifest, size_t source_size,
    SwlDebugWriter writer, void *user, char *error, size_t capacity)
{
    const unsigned char *movie = fws;
    size_t tags = movie ? first_tag(movie, size) : 0;
    if (!writer || !tags || source_size > SWD_MANIFEST_MAX || (source_size && !manifest) ||
        read_le(movie + size - SWD_WORD_BYTES, SWD_WORD_BYTES) != SWD_TAG_END)
    {
        return swl_fail(error, capacity, "invalid scene FWS or source manifest");
    }
    if (!source_size)
    {
        return writer(user, movie, size, NULL, 0) ? 1 : swl_fail(error, capacity, "debug output callback failed");
    }
    unsigned char id[SWD_ID_BYTES];
    debug_id(movie, size, manifest, source_size, id);
    Buffer swd = {0};
    const unsigned char prefix[] = {'F', 'W', 'D', SWD_VERSION};
    swl_bytes(&swd, prefix, sizeof(prefix));
    swl_dword(&swd, SWD_ID);
    swl_bytes(&swd, id, sizeof(id));
    Map map = {movie, &swd, calloc(SWD_UNIT_MAX + 1U, sizeof(Unit)), 1, 0};
    int valid = map.units && scripts(&map, manifest, source_size) && timeline(&map, tags, size, 0);
    swl_dword(&swd, SWD_END);
    free(map.units);
    if (!valid || swd.failed || swd.size > SWD_BYTES_MAX)
    {
        free(swd.data);
        return swl_fail(error, capacity, "could not map scene ActionScript");
    }
    Buffer linked = {0};
    if (map.marks)
    {
        swl_bytes(&linked, movie, size - SWD_WORD_BYTES);
        swl_tag(&linked, SWD_TAG_DEBUG_ID, id, sizeof(id));
        swl_word(&linked, SWD_TAG_END);
        if (!linked.failed && linked.size <= SWL_SCENE_MOVIE_LIMIT)
        {
            write_le(linked.data + SWD_DWORD_BYTES, SWD_DWORD_BYTES, (uint32_t)linked.size);
            valid = writer(user, linked.data, linked.size, swd.data, swd.size);
        }
        else
        {
            valid = 0;
        }
    }
    else
    {
        valid = writer(user, movie, size, NULL, 0);
    }
    free(linked.data);
    free(swd.data);
    return valid ? 1 : swl_fail(error, capacity, "could not return linked debug movie");
}
