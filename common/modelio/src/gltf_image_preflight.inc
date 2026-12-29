/* Copyright (c) 2026 bhgv
 * EN: Strict embedded image metadata before the vendor converts raw fields.
 * RU: Строгие метаданные изображений до преобразования полей библиотекой.
 */

typedef enum ImageObject {
    IMAGE_ASSET,  /* Version fields / Поля версии. */
    IMAGE_RECORD, /* URI or embedded view / URI или встроенный срез. */
    IMAGE_BUFFER, /* Declared byte length / Объявленная длина. */
    IMAGE_VIEW    /* Buffer index and byte range / Индекс буфера и диапазон. */
} ImageObject;


/* EN: Walk one actual object; reject duplicate and escaped member names.
 * Validate the strings and integer fields relevant to the image query.
 * RU: Обойти реальный объект; отклонить повтор и escape в именах.
 * Проверить строки и целые поля, важные для запроса изображения. */
static modelio_glb_status image_fields(const char *json, const jsmntok_t *tokens,
    int object, ImageObject kind)
{
    static const char *const asset[] = {"version", "minVersion"};
    static const char *const image[] = {"bufferView", "mimeType", "uri"};
    static const char *const buffer[] = {"byteLength", "uri"};
    static const char *const view[] = {"buffer", "byteLength", "byteOffset", "byteStride", "target"};
    const char *const *names;
    unsigned count, strings, seen = 0;
    int j, key = object + 1;
    switch (kind) {
    case IMAGE_ASSET:
        names = asset;
        count = 2;
        strings = 3u;
        break;
    case IMAGE_RECORD:
        names = image;
        count = 3;
        strings = 6u;
        break;
    case IMAGE_BUFFER:
        names = buffer;
        count = 2;
        strings = 2u;
        break;
    default:
        names = view;
        count = 5;
        strings = 0;
        break;
    }
    if (tokens[object].type != JSMN_OBJECT) {
        return MODELIO_GLB_MALFORMED;
    }
    for (j = 0; j < tokens[object].size; ++j) {
        const jsmntok_t *name = tokens + key, *value = name + 1;
        const unsigned field = material_key(json, name, names, count);
        if (memchr(json + name->start, '\\', (size_t)(name->end - name->start))) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (field < count) {
            const unsigned bit = 1u << field;
            if (seen & bit) {
                return MODELIO_GLB_MALFORMED;
            }
            seen |= bit;
            if (strings & bit) {
                if (value->type != JSMN_STRING || value->start == value->end) {
                    return MODELIO_GLB_MALFORMED;
                }
            } else if (!integer_token(json, value, INT_MAX - 1u)) {
                return MODELIO_GLB_MALFORMED;
            }
        }
        key = cgltf_skip_json(tokens, key + 1);
        if (key < 0) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    if ((kind == IMAGE_ASSET && !(seen & 1u)) ||
        (kind == IMAGE_BUFFER && !(seen & 1u)) ||
        (kind == IMAGE_VIEW && (seen & 3u) != 3u) ||
        (kind == IMAGE_RECORD && (!(seen & 5u) || (seen & 5u) == 5u ||
            ((seen & 1u) && !(seen & 2u))))) {
        return MODELIO_GLB_MALFORMED;
    }
    return MODELIO_GLB_OK;
}


/* EN: Visit root asset, images, buffers and bufferViews only; extras are opaque.
 * RU: Обойти asset, images, buffers и bufferViews в корне; extras непрозрачны. */
static modelio_glb_status image_preflight(const char *json, const jsmntok_t *tokens)
{
    static const char *const names[] = {"asset", "images", "buffers", "bufferViews"};
    int j, key = 1;
    unsigned seen = 0;
    for (j = 0; j < tokens[0].size; ++j) {
        const jsmntok_t *name = tokens + key, *value = name + 1;
        const unsigned field = material_key(json, name, names, 4);
        if (memchr(json + name->start, '\\', (size_t)(name->end - name->start))) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (field < 4) {
            modelio_glb_status status;
            if (seen & (1u << field)) {
                return MODELIO_GLB_MALFORMED;
            }
            seen |= 1u << field;
            if (field == IMAGE_ASSET) {
                status = image_fields(json, tokens, key + 1, IMAGE_ASSET);
                if (status != MODELIO_GLB_OK) {
                    return status;
                }
            } else {
                int i, object = key + 2;
                if (value->type != JSMN_ARRAY || !value->size) {
                    return MODELIO_GLB_MALFORMED;
                }
                for (i = 0; i < value->size; ++i) {
                    status = image_fields(json, tokens, object, (ImageObject)field);
                    if (status != MODELIO_GLB_OK) {
                        return status;
                    }
                    object = cgltf_skip_json(tokens, object);
                    if (object < 0) {
                        return MODELIO_GLB_MALFORMED;
                    }
                }
            }
        }
        key = cgltf_skip_json(tokens, key + 1);
        if (key < 0) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    return (seen & 1u) ? MODELIO_GLB_OK : MODELIO_GLB_MALFORMED;
}
