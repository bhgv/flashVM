/* Copyright (c) 2026 bhgv
 * EN: Read SWO1 and write SWF8 with bounded record validation.
 * RU: Читать SWO1 и записывать SWF8 с проверкой границ записей.
 */
#include "internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>


int swl_fail(char *error, size_t capacity, const char *message)
{
    if (error && capacity)
    {
        snprintf(error, capacity, "%s", message);
    }
    return 0;
}


uint32_t swl_u32(const unsigned char *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}


void swl_bytes(Buffer *b, const void *data, size_t n)
{
    size_t capacity;
    unsigned char *next;
    if (b->failed)
    {
        return;
    }
    if (n > SWL_LIMIT - b->size)
    {
        b->failed = 1;
        return;
    }
    if (b->size + n > b->capacity)
    {
        capacity = b->capacity ? b->capacity : 1024;
        while (capacity < b->size + n)
        {
            capacity *= 2;
        }
        next = (unsigned char *)realloc(b->data, capacity);
        if (!next)
        {
            b->failed = 1;
            return;
        }
        b->data = next;
        b->capacity = capacity;
    }
    if (n)
    {
        memcpy(b->data + b->size, data, n);
    }
    b->size += n;
}


void swl_byte(Buffer *b, unsigned x)
{
    unsigned char v = (unsigned char)x;
    swl_bytes(b, &v, 1);
}


void swl_word(Buffer *b, unsigned x)
{
    swl_byte(b, x);
    swl_byte(b, x >> 8);
}


void swl_dword(Buffer *b, uint32_t x)
{
    swl_word(b, x);
    swl_word(b, x >> 16);
}


/* EN/RU: See internal.h. / См. internal.h. */
void swl_tag_header(Buffer *b, unsigned tag, size_t n)
{
    swl_word(b, (tag << 6) | (n < 63 ? (unsigned)n : 63));
    if (n >= 63)
    {
        swl_dword(b, (uint32_t)n);
    }
}


/* EN: Append a tag and its counted payload to b.
 * RU: Добавить в b тег и данные указанной длины. */
void swl_tag(Buffer *b, unsigned tag, const void *data, size_t n)
{
    swl_tag_header(b, tag, n);
    swl_bytes(b, data, n);
}


#include "action_validation.inc"


/* EN/RU: See internal.h. / См. internal.h. */
int swl_resolve_options(const SwlOptions *options, SwlOptions *resolved)
{
    const SwlOptions defaults = {550, 400, 12, 0};
    *resolved = options ? *options : defaults;
    return resolved->width && resolved->width <= 3276 && resolved->height && resolved->height <= 3276 &&
        resolved->frames_per_second && resolved->frames_per_second <= 255;
}


/* EN: Allocate owned context storage for validated AVM1 link options.
 * RU: Выделить хранилище контекста с проверенными параметрами компоновки AVM1. */
SwlContext *swl_create(const SwlOptions *options)
{
    SwlOptions resolved;
    if (!swl_resolve_options(options, &resolved))
    {
        return NULL;
    }
    SwlContext *c = (SwlContext *)calloc(1, sizeof(*c));
    if (c)
    {
        c->options = resolved;
    }
    return c;
}


void swl_destroy(SwlContext *c)
{
    size_t i;
    if (!c)
    {
        return;
    }
    for (i = 0; i < c->count; ++i)
    {
        free(c->objects[i].data);
    }
    free(c->objects);
    for (i = 0; i < c->asset_count; ++i)
    {
        free(c->assets[i].item.data);
    }
    free(c);
}


/* EN: Own a validated copy and append it in input order. Failed additions leave accepted objects intact.
 * RU: Скопировать проверенный объект и добавить в порядке входа. Ошибка сохраняет принятые объекты. */
int swl_add_object(SwlContext *c, const void *data, size_t n, char *e, size_t cap)
{
    const unsigned char *p = (const unsigned char *)data;
    Item item;
    uint32_t name, code, flags, hash = UINT32_C(2166136261);
    size_t i;
    if (!c || !p || n < 24 || n > SWL_LIMIT || memcmp(p, "SWO1", 4) || swl_u32(p + 4) != 1)
    {
        return swl_fail(e, cap, "invalid SWO1 header/version");
    }
    flags = swl_u32(p + 8);
    name = swl_u32(p + 12);
    code = swl_u32(p + 16);
    if (flags > 1 || !name || name > 255 || name > n - 24 || code != n - 24 - name)
    {
        return swl_fail(e, cap, "invalid SWO1 lengths/flags");
    }
    for (i = 24; i < n; ++i)
    {
        hash = (hash ^ p[i]) * UINT32_C(16777619);
    }
    if (hash != swl_u32(p + 20))
    {
        return swl_fail(e, cap, "SWO1 checksum mismatch");
    }
    for (i = 0; i < name; ++i)
    {
        unsigned ch = p[24 + i];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_' ||
              (i && ((ch >= '0' && ch <= '9') || ch == '.'))))
        {
            return swl_fail(e, cap, "invalid module name");
        }
    }
    memcpy(item.name, p + 24, name);
    item.name[name] = 0;
    for (i = 0; i < c->count; ++i)
    {
        if (!strcmp(c->objects[i].name, item.name))
        {
            return swl_fail(e, cap, "duplicate module name");
        }
    }
    if (c->count == SWL_OBJECT_LIMIT || n > SWL_LIMIT - c->bytes)
    {
        return swl_fail(e, cap, "link input limit exceeded");
    }
    if (!actions(p + 24 + name, code, 0, 0))
    {
        return swl_fail(e, cap, "invalid AVM1 records or branch targets");
    }
    if (c->count == c->object_capacity)
    {
        /* EN: Small links allocate only the object slots they need. The object cap bounds geometric growth.
         * RU: Малые сборки выделяют лишь нужные позиции. Лимит объектов ограничивает рост таблицы. */
        size_t capacity = c->object_capacity ? c->object_capacity * 2 : SWL_INITIAL_OBJECT_CAPACITY;
        if (capacity > SWL_OBJECT_LIMIT)
        {
            capacity = SWL_OBJECT_LIMIT;
        }
        Item *objects = (Item *)realloc(c->objects, capacity * sizeof(*objects));
        if (!objects)
        {
            return swl_fail(e, cap, "out of memory");
        }
        c->objects = objects;
        c->object_capacity = capacity;
    }
    item.data = (unsigned char *)malloc(code);
    if (!item.data)
    {
        return swl_fail(e, cap, "out of memory");
    }
    memcpy(item.data, p + 24 + name, code);
    item.size = code;
    item.flags = flags;
    c->objects[c->count++] = item;
    c->bytes += n;
    return 1;
}


/* Fixed 17-bit signed RECT fields cover the validated stage size in twips. */
void swl_rect(Buffer *b, unsigned width, unsigned height)
{
    unsigned char rect[10] = {0};
    unsigned fields[5] = {17, 0, width * 20, 0, height * 20};
    unsigned lengths[5] = {5, 17, 17, 17, 17}, bit = 0, i, j;
    for (i = 0; i < 5; ++i)
    {
        for (j = lengths[i]; j > 0; --j, ++bit)
        {
            rect[bit / 8] |= (unsigned char)(((fields[i] >> (j - 1)) & 1) << (7 - bit % 8));
        }
    }
    swl_bytes(b, rect, (bit + 7) / 8);
}


/* EN: Replace the owned FWS buffer with CWS, retaining the header's decoded length.
 * Leave the original buffer available for cleanup on failure; e/cap receive errors.
 * RU: Заменить буфер FWS на CWS, сохранив длину после распаковки в заголовке.
 * При ошибке оставить исходный буфер для освобождения и записать сообщение в e/cap. */
int swl_compress_movie(Buffer *movie, size_t header_size, char *e, size_t cap)
{
    const uLong body_size = (uLong)(movie->size - header_size);
    uLongf compressed = compressBound(body_size);
    size_t capacity = header_size + (size_t)compressed;
    unsigned char *data = (unsigned char *)malloc(capacity);
    if (!data)
    {
        return swl_fail(e, cap, "out of memory");
    }
    if (compress2(data + header_size, &compressed, movie->data + header_size, body_size, Z_DEFAULT_COMPRESSION) != Z_OK)
    {
        free(data);
        return swl_fail(e, cap, "SWF zlib compression failed");
    }
    memcpy(data, movie->data, header_size);
    data[0] = 'C';
    free(movie->data);
    movie->data = data;
    movie->capacity = capacity;
    movie->size = header_size + (size_t)compressed;
    return 1;
}


/* EN/RU: See internal.h. / См. internal.h. */
int swl_finish_movie(Buffer *movie, int compressed, SwlWriter writer, void *user, char *error, size_t capacity)
{
    int ok = 0;
    if (movie->failed)
    {
        swl_fail(error, capacity, "SWF size/allocation limit exceeded");
    }
    else
    {
        const uint32_t length = (uint32_t)movie->size;
        for (size_t i = 0; i < 4; ++i)
        {
            movie->data[4 + i] = (unsigned char)(length >> (8 * i));
        }
        if (compressed == SWL_ABC_ZWS)
        {
            /* EN: Encode the final counted FWS directly, preserving encoder diagnostics.
             * RU: Кодировать готовый FWS с точной длиной, сохраняя диагностику. */
            ok = swl_encode_zws(movie->data, movie->size, writer, user, error, capacity);
        }
        else if (!compressed || compressed == SWL_ABC_AIR_FWS || swl_compress_movie(movie, 8, error, capacity))
        {
            ok = writer(user, movie->data, movie->size);
            if (!ok)
            {
                swl_fail(error, capacity, "output callback failed");
            }
        }
    }
    free(movie->data);
    return ok ? 1 : 0;
}


/* EN: Assemble an FWS or CWS from borrowed c and invoke writer(user, ...) once on success.
 * Write errors to e/cap. Input and context remain available for other emissions.
 * RU: Собрать FWS или CWS из заимствованного c и один раз вызвать writer(user, ...) при успехе.
 * Записать ошибки в e/cap. Контекст и входные данные пригодны для следующих вызовов. */
static int emit_movie(SwlContext *c, SwlWriter writer, void *user, int compress, char *e, size_t cap)
{
    Buffer b = {0};
    size_t i;
    const unsigned char header[8] = {'F', 'W', 'S', 8}; /* Signature, version and length stay outside zlib. */
    if (!c || !writer || (!c->count && !c->asset_count))
    {
        return swl_fail(e, cap, "no objects or invalid output callback");
    }
    for (i = 0; i < c->count; ++i)
    {
        if (c->objects[i].flags && !c->options.allow_flashvm_extensions)
        {
            return swl_fail(e, cap, "object requires FlashVM channels; enable extensions explicitly");
        }
    }
    swl_bytes(&b, header, sizeof(header));
    swl_rect(&b, c->options.width, c->options.height);
    swl_word(&b, c->options.frames_per_second << 8);
    swl_word(&b, 1);
    swl_resources(c, &b);
    for (i = 0; i < c->count; ++i)
    {
        swl_tag(&b, 12, c->objects[i].data, c->objects[i].size);
    }
    swl_tag(&b, 1, NULL, 0);
    swl_tag(&b, 0, NULL, 0);
    return swl_finish_movie(&b, compress, writer, user, e, cap);
}


/* EN: Deliver a complete CWS to writer/user using default zlib compression.
 * RU: Передать готовый CWS в writer/user со стандартным уровнем сжатия zlib. */
int swl_emit(SwlContext *c, SwlWriter writer, void *user, char *e, size_t cap)
{
    return emit_movie(c, writer, user, 1, e, cap);
}


/* EN: Deliver a complete FWS with the same context and error contract as swl_emit.
 * RU: Передать готовый FWS с теми же правилами контекста и ошибок, что у swl_emit. */
int swl_emit_uncompressed(SwlContext *c, SwlWriter writer, void *user, char *e, size_t cap)
{
    return emit_movie(c, writer, user, 0, e, cap);
}
