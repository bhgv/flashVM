/* Copyright (c) 2026 bhgv
 * EN: Check the primitive-to-material links before cgltf fixes up references.
 * RU: Проверить связи примитива с материалом до разрешения ссылок cgltf.
 */


/* EN: Only the root, mesh, primitive, attribute and accessor levels are visited.
 * RU: Обходим только корень, сетку, примитив, атрибуты и описатели данных. */
typedef enum SurfaceLevel {
    SURFACE_ROOT,       /* Mesh and accessor arrays / Массивы сеток и описателей. */
    SURFACE_MESH,       /* Primitive list / Список примитивов. */
    SURFACE_PRIMITIVE,  /* Geometry and material references / Ссылки геометрии и материала. */
    SURFACE_ATTRIBUTES, /* Supported vertex semantics / Поддерживаемые атрибуты. */
    SURFACE_ACCESSOR    /* Accessor layout / Размещение данных. */
} SurfaceLevel;


/* EN: Check one object in the JSON token tree. Only descend into known child
 * objects and arrays. The fixed schema bounds recursion to four levels.
 * RU: Проверить объект дерева токенов JSON. Входить только в известные объекты
 * и массивы. Фиксированная схема ограничивает рекурсию четырьмя уровнями. */
static modelio_glb_status surface_object(const char *json, const jsmntok_t *tokens,
    int object, SurfaceLevel level)
{
    static const char *const root[] = {"meshes", "accessors"};
    static const char *const mesh[] = {"primitives", "weights"};
    static const char *const primitive[] = {"attributes", "indices", "material", "mode"};
    static const char *const attributes[] = {"POSITION", "NORMAL", "TEXCOORD_0"};
    static const char *const accessor[] = {
        "bufferView", "byteOffset", "componentType", "normalized", "count", "type"
    };
    const char *const *names;
    unsigned count;
    unsigned seen = 0;
    int key = object + 1;
    int i;
    if (tokens[object].type != JSMN_OBJECT) {
        return MODELIO_GLB_MALFORMED;
    }
    switch (level) {
    case SURFACE_ROOT:
        names = root;
        count = 2;
        break;
    case SURFACE_MESH:
        names = mesh;
        count = 2;
        break;
    case SURFACE_PRIMITIVE:
        names = primitive;
        count = 4;
        break;
    case SURFACE_ATTRIBUTES:
        names = attributes;
        count = 3;
        break;
    default:
        names = accessor;
        count = 6;
        break;
    }
    for (i = 0; i < tokens[object].size; ++i) {
        const jsmntok_t *name = tokens + key;
        const jsmntok_t *value = name + 1;
        unsigned field = material_key(json, name, names, count);
        if (memchr(json + name->start, '\\', (size_t)(name->end - name->start))) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (field < count) {
            unsigned bit = 1u << field;
            if (seen & bit) {
                return MODELIO_GLB_MALFORMED;
            }
            seen |= bit;
            if (level == SURFACE_ROOT || (level == SURFACE_MESH && field == 0)) {
                SurfaceLevel child = level == SURFACE_MESH ? SURFACE_PRIMITIVE :
                    (field == 0 ? SURFACE_MESH : SURFACE_ACCESSOR);
                int item = key + 2;
                int j;
                if (value->type != JSMN_ARRAY || !value->size) {
                    return MODELIO_GLB_MALFORMED;
                }
                for (j = 0; j < value->size; ++j) {
                    modelio_glb_status status = surface_object(json, tokens, item, child);
                    if (status != MODELIO_GLB_OK) {
                        return status;
                    }
                    item = cgltf_skip_json(tokens, item);
                    if (item < 0) {
                        return MODELIO_GLB_MALFORMED;
                    }
                }
            } else if (level == SURFACE_PRIMITIVE && field == 0) {
                modelio_glb_status status = surface_object(json, tokens, key + 1, SURFACE_ATTRIBUTES);
                if (status != MODELIO_GLB_OK) {
                    return status;
                }
            }
        }
        key = cgltf_skip_json(tokens, key + 1);
        if (key < 0) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    if ((level == SURFACE_MESH || level == SURFACE_PRIMITIVE) && !(seen & 1u)) {
        return MODELIO_GLB_MALFORMED;
    }
    return MODELIO_GLB_OK;
}


/* EN: Reuse one validated token array for material, sampler, image and geometry
 * checks. Return the first failure without allocating another parse tree.
 * RU: Повторно использовать один массив токенов для проверок материала, выборки,
 * изображения и геометрии. Вернуть первую ошибку без второго дерева разбора. */
static modelio_glb_status surface_preflight(const char *json, const jsmntok_t *tokens)
{
    modelio_glb_status status = material_preflight(json, tokens, 1);
    if (status == MODELIO_GLB_OK) {
        status = image_preflight(json, tokens);
    }
    if (status == MODELIO_GLB_OK) {
        status = surface_object(json, tokens, 0, SURFACE_ROOT);
    }
    return status;
}
