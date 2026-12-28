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


/* EN/RU: Compute exact allocation before any writes / Вычислить точное
 * выделение до записи. json_size,bin_size: actual bytes / байты; has_bin:
 * flag / признак; max_bytes: output cap / предел; out: checked plan / план. */
modelio_glb_status modelio_glb_layout(size_t json_size, size_t bin_size,
    unsigned has_bin, size_t max_bytes, ModelioGlbLayout *out)
{
    ModelioGlbLayout layout;
    layout.total = 12;
    layout.json_size = json_size;
    layout.bin_size = bin_size;
    layout.bin_padded = 0;
    layout.has_bin = has_bin;
    if (!add_chunk(json_size, &layout.total, &layout.json_padded) ||
        (has_bin && !add_chunk(bin_size, &layout.total, &layout.bin_padded)) ||
        layout.total > max_bytes) {
        return MODELIO_GLB_LIMIT;
    }
    *out = layout;
    return MODELIO_GLB_OK;
}


/* EN/RU: Allocate exact wire layout, write headers and padding / Выделить
 * точную длину и записать заголовки/дополнение. layout: checked plan /
 * проверенный план. Return owned bytes or NULL / Собственные байты или NULL.
 */
unsigned char *modelio_glb_allocate(const ModelioGlbLayout *layout)
{
    unsigned char *p = (unsigned char *)malloc(layout->total);
    if (!p) {
        return NULL;
    }
    put32(p, GLB_MAGIC);
    put32(p + 4, 2);
    put32(p + 8, (uint32_t)layout->total);
    put32(p + 12, (uint32_t)layout->json_padded);
    put32(p + 16, GLB_JSON);
    memset(p + 20 + layout->json_size, ' ', layout->json_padded - layout->json_size);
    if (layout->has_bin) {
        size_t pos = 20 + layout->json_padded;
        put32(p + pos, (uint32_t)layout->bin_padded);
        put32(p + pos + 4, GLB_BIN);
        memset(p + pos + 8 + layout->bin_size, 0, layout->bin_padded - layout->bin_size);
    }
    return p;
}


/* EN/RU: Measure json/json_size and optional bin/bin_size against max_bytes,
 * publish owned out/out_size only on OK. Stable input; no I/O.
 * RU: Измерить json/json_size и bin/bin_size с max_bytes, выдать
 * собственные out/out_size только при OK. Стабильный вход, без I/O. */
modelio_glb_status modelio_glb_encode(const void *json, size_t json_size,
    const void *bin, size_t bin_size, size_t max_bytes, void **out,
    size_t *out_size)
{
    ModelioGlbLayout layout;
    unsigned char *p;
    modelio_glb_status status;
    if (!json || !out || !out_size || (!bin && bin_size)) {
        return MODELIO_GLB_ARGUMENT;
    }
    status = modelio_glb_layout(json_size, bin_size, bin != NULL, max_bytes, &layout);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    status = modelio_glb_json((const unsigned char *)json, json_size);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    p = modelio_glb_allocate(&layout);
    if (!p) {
        return MODELIO_GLB_MEMORY;
    }
    memcpy(p + 20, json, json_size);
    if (bin) {
        memcpy(p + 28 + layout.json_padded, bin, bin_size);
    }
    *out = p;
    *out_size = layout.total;
    return MODELIO_GLB_OK;
}


/* EN/RU: Free owned bytes or NULL / Освободить собственные bytes или NULL. */
void modelio_glb_free_bytes(void *bytes)
{
    free(bytes);
}
