/* Copyright (c) 2026 bhgv
 * EN/RU: GLB 2.0 framing and canonical output / Контейнер GLB 2.0 и каноническая запись.
 */
#include "glb_private.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define GLB_MAGIC UINT32_C(0x46546c67) /* Signature / Сигнатура. */
#define GLB_JSON UINT32_C(0x4e4f534a)  /* JSON chunk / Чанк JSON. */
#define GLB_BIN UINT32_C(0x004e4942)   /* BIN chunk / Чанк BIN. */

/* EN/RU: Read uint32 LE from four accessible bytes at p / Читать uint32 LE из четырёх байтов p. */
static uint32_t get32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}


/* EN/RU: Write v LE to four writable bytes at p / Записать v LE в четыре байта p. */
static void put32(unsigned char *p, uint32_t v)
{
    unsigned i;
    for (i = 0; i < 4; ++i) {
        p[i] = (unsigned char)(v >> (8 * i));
    }
}


/* EN/RU: Validate stable data/size, publish out only on OK; no ownership transfer / Проверить data/size, записать out только при OK; без передачи владения. */
modelio_glb_status modelio_glb_probe(const void *data, size_t size,
    modelio_glb_info *out)
{
    const unsigned char *p = (const unsigned char *)data;
    modelio_glb_info info = {0, 0, 0, 0, 0, 0};
    size_t pos = 12;
    modelio_glb_status status;
    if (!p || !out) {
        return MODELIO_GLB_ARGUMENT;
    }
    if ((uintmax_t)size > UINT32_MAX) {
        return MODELIO_GLB_LIMIT;
    }
    if (size < 12 || get32(p) != GLB_MAGIC) {
        return MODELIO_GLB_MALFORMED;
    }
    if (get32(p + 4) != 2) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    if (get32(p + 8) != size || (size & 3u)) {
        return MODELIO_GLB_MALFORMED;
    }
    while (pos < size) {
        uint32_t length, type;
        if (size - pos < 8) {
            return MODELIO_GLB_MALFORMED;
        }
        length = get32(p + pos);
        type = get32(p + pos + 4);
        pos += 8;
        if ((length & 3u) || length > size - pos) {
            return MODELIO_GLB_MALFORMED;
        }
        if (type == GLB_JSON) {
            if (pos != 20) {
                return MODELIO_GLB_MALFORMED;
            }
            info.json_offset = pos;
            info.json_size = length;
        } else if (!info.json_offset) {
            return MODELIO_GLB_MALFORMED;
        } else if (type == GLB_BIN) {
            if (info.has_bin || pos != info.json_offset + info.json_size + 8) {
                return MODELIO_GLB_MALFORMED;
            }
            info.has_bin = 1;
            info.bin_offset = pos;
            info.bin_size = length;
        } else {
            ++info.unknown_chunks;
        }
        pos += length;
    }
    if (!info.json_offset) {
        return MODELIO_GLB_MALFORMED;
    }
    status = modelio_glb_json(p + info.json_offset, info.json_size);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    *out = info;
    return MODELIO_GLB_OK;
}


/* EN/RU: Add n aligned payload bytes plus header to total, set padded; return Boolean.
 * Прибавить n с выравниванием и заголовком к total, записать padded; вернуть признак. */
static int add_chunk(size_t n, size_t *total, size_t *padded)
{
    size_t pad = (4u - (n & 3u)) & 3u;
    if (n > SIZE_MAX - pad) {
        return 0;
    }
    n += pad;
    if (SIZE_MAX - *total < 8 || n > SIZE_MAX - *total - 8 ||
        (uintmax_t)*total + 8 > UINT32_MAX ||
        n > UINT32_MAX - (uintmax_t)*total - 8) {
        return 0;
    }
    *total += 8 + n;
    *padded = n;
    return 1;
}


/* EN/RU: Measure json/json_size and optional bin/bin_size against max_bytes,
 * publish owned out/out_size only on OK. Stable input; no I/O.
 * RU: Измерить json/json_size и bin/bin_size с max_bytes, выдать
 * собственные out/out_size только при OK. Стабильный вход, без I/O. */
modelio_glb_status modelio_glb_encode(const void *json, size_t json_size,
    const void *bin, size_t bin_size, size_t max_bytes, void **out,
    size_t *out_size)
{
    size_t total = 12, js, bs = 0, pos;
    unsigned char *p;
    modelio_glb_status status;
    if (!json || !out || !out_size || (!bin && bin_size)) {
        return MODELIO_GLB_ARGUMENT;
    }
    if (!add_chunk(json_size, &total, &js) ||
        (bin && !add_chunk(bin_size, &total, &bs)) || total > max_bytes) {
        return MODELIO_GLB_LIMIT;
    }
    status = modelio_glb_json((const unsigned char *)json, json_size);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    p = (unsigned char *)malloc(total);
    if (!p) {
        return MODELIO_GLB_MEMORY;
    }
    put32(p, GLB_MAGIC);
    put32(p + 4, 2);
    put32(p + 8, (uint32_t)total);
    put32(p + 12, (uint32_t)js);
    put32(p + 16, GLB_JSON);
    memcpy(p + 20, json, json_size);
    memset(p + 20 + json_size, ' ', js - json_size);
    if (bin) {
        pos = 20 + js;
        put32(p + pos, (uint32_t)bs);
        put32(p + pos + 4, GLB_BIN);
        memcpy(p + pos + 8, bin, bin_size);
        memset(p + pos + 8 + bin_size, 0, bs - bin_size);
    }
    *out = p;
    *out_size = total;
    return MODELIO_GLB_OK;
}


/* EN/RU: Free owned bytes or NULL / Освободить собственные bytes или NULL. */
void modelio_glb_free_bytes(void *bytes)
{
    free(bytes);
}
