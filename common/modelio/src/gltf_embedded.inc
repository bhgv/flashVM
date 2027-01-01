/* Copyright (c) 2027 bhgv
 * EN: Reuse the depth-limited JSON reader for a single data URI.
 * RU: Разобрать один data URI штатным JSON-сканером с пределом вложенности.
 */
#include "modelio/gltf_embedded.h"


/* EN: Read a literal key from r, leaving the cursor at the first value
 * byte. Refuse escaped keys in the two inspected objects to avoid aliases.
 * RU: Прочитать ключ из r до начала значения. В двух проверяемых объектах
 * отклонить экранированные ключи, чтобы исключить дублирование имён. */
static int embedded_key(json_reader *r, const unsigned char **key, size_t *length)
{
    size_t start = r->pos;
    if (!string(r)) {
        return 0;
    }
    *key = r->data + start + 1;
    *length = r->pos - start - 2;
    space(r);
    if (memchr(*key, '\\', *length) || !take(r, ':')) {
        return 0;
    }
    space(r);
    return 1;
}


/* EN: Match the data URI in r without copying the payload. Populate its
 * range in local scratch info. Reject paths, network URIs and escapes.
 * RU: Проверить data URI в r без копии и записать границы в локальное
 * info. Отклонить пути, сетевые URI и экранированный текст. */
static int embedded_uri(json_reader *r, modelio_gltf_embedded_info *info)
{
    static const char binary[] = "data:application/octet-stream;base64,";
    static const char gltf[] = "data:application/gltf-buffer;base64,";
    size_t start = r->pos + 1;
    size_t prefix;
    if (!string(r)) {
        return 0;
    }
    if (r->pos - start > sizeof(binary) && !memcmp(r->data + start, binary, sizeof(binary)-1)) {
        prefix = sizeof(binary)-1;
    } else if (r->pos - start > sizeof(gltf) && !memcmp(r->data + start, gltf, sizeof(gltf)-1)) {
        prefix = sizeof(gltf)-1;
    } else {
        return 0;
    }
    info->offset = start + prefix;
    info->length = r->pos - info->offset - 1;
    return !memchr(r->data + info->offset, '\\', info->length);
}


/* EN: Read exactly one buffer object from the validated array in r.
 * Include the preceding comma in the cut, or the next comma for a first URI.
 * RU: Прочитать ровно один объект буфера из проверенного массива в r.
 * Включить в вырезаемый диапазон предыдущую запятую либо следующую для первого URI. */
static int embedded_array(json_reader *r, modelio_gltf_embedded_info *info)
{
    size_t comma = 0;
    if (!take(r, '[')) {
        return 0;
    }
    space(r);
    if (!take(r, '{')) {
        return 0;
    }
    space(r);
    for (;;) {
        const unsigned char *key;
        size_t length;
        size_t start = r->pos;
        if (!embedded_key(r, &key, &length)) {
            return 0;
        }
        if (length == 3 && !memcmp(key, "uri", 3)) {
            if (info->length || !embedded_uri(r, info)) {
                return 0;
            }
            space(r);
            info->first = comma ? comma : start;
            info->after = r->pos;
            if (!comma && peek(r) == ',') {
                ++info->after;
            }
        } else if (length == 10 && !memcmp(key, "byteLength", 10)) {
            if (info->byte_length || !digit(peek(r)) || peek(r) == '0') {
                return 0;
            }
            while (digit(peek(r))) {
                size_t d = (size_t)(peek(r)-'0');
                if (info->byte_length > ((size_t)-1-d)/10) {
                    return 0;
                }
                info->byte_length = 10*info->byte_length + d;
                ++r->pos;
            }
        } else if (value(r, 3) != MODELIO_GLB_OK) {
            return 0;
        }
        space(r);
        comma = r->pos;
        if (!take(r, ',')) {
            break;
        }
        space(r);
    }
    if (!take(r, '}')) {
        return 0;
    }
    space(r);
    return take(r, ']') && info->length && info->byte_length;
}


/* EN/RU: See gltf_embedded.h / См. gltf_embedded.h. */
modelio_glb_status modelio_gltf_embedded_buffer(const void *json, size_t size, modelio_gltf_embedded_info *out)
{
    json_reader r;
    modelio_glb_status status;
    modelio_gltf_embedded_info info = {0,0,0,0,0};
    if (!json || !out) {
        return MODELIO_GLB_ARGUMENT;
    }
    r.data = (const unsigned char *)json;
    r.size = size;
    r.pos = 0;
    status = modelio_glb_json(r.data, size);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    space(&r);
    ++r.pos;
    space(&r);
    while (peek(&r) != '}') {
        const unsigned char *key;
        size_t length;
        if (!embedded_key(&r, &key, &length)) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (length == 7 && !memcmp(key, "buffers", 7)) {
            if (info.length || !embedded_array(&r, &info)) {
                return MODELIO_GLB_UNSUPPORTED;
            }
        } else if (value(&r, 1) != MODELIO_GLB_OK) {
            return MODELIO_GLB_MALFORMED;
        }
        space(&r);
        if (!take(&r, ',')) {
            break;
        }
        space(&r);
    }
    if (!info.length) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    *out = info;
    return MODELIO_GLB_OK;
}
