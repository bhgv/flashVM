/* Copyright (c) 2026 bhgv
 * EN: Strict core material fields before cgltf numeric coercion.
 * RU: Строгие поля материала до преобразования чисел cgltf.
 */

/* EN: Match one of a bounded list of raw names. RU: Найти исходное имя. */
static unsigned material_key(const char *json, const jsmntok_t *key,
    const char *const *names, unsigned count)
{
    unsigned i;
    for (i = 0; i < count; ++i) {
        if (key_is(json,key,names[i])) {
            break;
        }
    }
    return i;
}

/* EN: Finite scalar or unit interval; no coercion of strings/booleans.
 * RU: Конечное число или диапазон [0,1]; без преобразования строк/boolean. */
static int material_number(const char *json, const jsmntok_t *tok, int range)
{
    float value;
    return tok->type == JSMN_PRIMITIVE &&
        modelio_text_parse_float((const unsigned char *)json+tok->start,
            (size_t)(tok->end-tok->start),&value) &&
        (range == 0 || (value >= 0 && (range == 2 || value <= 1)));
}

/* EN: Exact unit-interval color array. RU: Точный массив цвета [0,1]. */
static int material_color(const char *json, const jsmntok_t *tok, int n)
{
    int i;
    if (tok->type != JSMN_ARRAY || tok->size != n) {
        return 0;
    }
    for (i = 1; i <= n; ++i) {
        if (!material_number(json,tok+i,1)) {
            return 0;
        }
    }
    return 1;
}

/* EN: Verify fields cgltf reads for a texture reference. Require index.
 * Reject scale/strength in the wrong reference since cgltf aliases them.
 * RU: Проверить поля ссылки на текстуру. Индекс обязателен. Запретить
 * scale/strength в неверной ссылке: cgltf использует одно поле. */
static modelio_glb_status material_texture(const char *json, const jsmntok_t *tokens,
    int object, int kind)
{
    static const char *const names[] = {"index","texCoord","scale","strength"};
    unsigned seen = 0;
    int j, key = object + 1;
    if (tokens[object].type != JSMN_OBJECT) {
        return MODELIO_GLB_MALFORMED;
    }
    for (j = 0; j < tokens[object].size; ++j) {
        const jsmntok_t *name = tokens+key, *value = name+1;
        unsigned field = material_key(json,name,names,4);
        if (memchr(json+name->start,'\\',(size_t)(name->end-name->start))) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (field < 4) {
            if ((seen & (1u << field)) ||
                (field < 2 && !integer_token(json,value,INT_MAX-1u)) ||
                (field == 2 && (kind != 1 || !material_number(json,value,0))) ||
                (field == 3 && (kind != 2 || !material_number(json,value,1)))) {
                return MODELIO_GLB_MALFORMED;
            }
            seen |= 1u << field;
        }
        key = cgltf_skip_json(tokens,key+1);
        if (key < 0) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    return seen & 1u ? MODELIO_GLB_OK : MODELIO_GLB_MALFORMED;
}

/* EN: Walk material or its PBR child. Only these two bounded levels recurse.
 * RU: Обход материала или вложенного PBR. Рекурсия только этих двух уровней. */
static modelio_glb_status material_fields(const char *json, const jsmntok_t *tokens,
    int object, int pbr)
{
    static const char *const outer[] = {"pbrMetallicRoughness","emissiveFactor",
        "alphaMode","alphaCutoff","doubleSided","normalTexture","occlusionTexture","emissiveTexture"};
    static const char *const inner[] = {"baseColorFactor","metallicFactor","roughnessFactor",
        "baseColorTexture","metallicRoughnessTexture"};
    unsigned seen = 0, count = pbr ? 5u : 8u;
    int j, key = object + 1;
    if (tokens[object].type != JSMN_OBJECT) {
        return MODELIO_GLB_MALFORMED;
    }
    for (j = 0; j < tokens[object].size; ++j) {
        const jsmntok_t *name = tokens+key, *value = name+1;
        unsigned field = material_key(json,name,pbr ? inner : outer,count);
        modelio_glb_status status = MODELIO_GLB_OK;
        if (memchr(json+name->start,'\\',(size_t)(name->end-name->start))) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (field < count) {
            if (seen & (1u << field)) {
                return MODELIO_GLB_MALFORMED;
            }
            seen |= 1u << field;
            if (pbr) {
                if (field == 0 && !material_color(json,value,4)) {
                    return MODELIO_GLB_MALFORMED;
                }
                if ((field == 1 || field == 2) && !material_number(json,value,1)) {
                    return MODELIO_GLB_MALFORMED;
                }
                if (field >= 3) {
                    status = material_texture(json,tokens,key+1,0);
                }
            } else {
                if (field == 0) {
                    status = material_fields(json,tokens,key+1,1);
                } else if (field == 1 && !material_color(json,value,3)) {
                    return MODELIO_GLB_MALFORMED;
                } else if (field == 2 &&
                    (value->type != JSMN_STRING || (!key_is(json,value,"OPAQUE") &&
                     !key_is(json,value,"MASK") && !key_is(json,value,"BLEND")))) {
                    return MODELIO_GLB_MALFORMED;
                } else if (field == 3 && !material_number(json,value,2)) {
                    return MODELIO_GLB_MALFORMED;
                } else if (field == 4 &&
                    (value->type != JSMN_PRIMITIVE ||
                     !((value->end-value->start == 4 && !memcmp(json+value->start,"true",4)) ||
                       (value->end-value->start == 5 && !memcmp(json+value->start,"false",5))))) {
                    return MODELIO_GLB_MALFORMED;
                } else if (field >= 5) {
                    status = material_texture(json,tokens,key+1,field == 5 ? 1 : field == 6 ? 2 : 0);
                }
            }
            if (status != MODELIO_GLB_OK) {
                return status;
            }
        }
        key = cgltf_skip_json(tokens,key+1);
        if (key < 0) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    /* alphaCutoff requires an explicitly declared alphaMode. */
    if (!pbr && (seen & 8u) && !(seen & 4u)) {
        return MODELIO_GLB_MALFORMED;
    }
    return MODELIO_GLB_OK;
}

/* EN: Verify texture objects referenced by materials without reading images.
 * RU: Проверить объекты текстур из материалов, не читая изображения. */
static modelio_glb_status material_texture_objects(const char *json, const jsmntok_t *tokens,
    int array)
{
    static const char *const names[] = {"source","sampler"};
    int i, object = array + 1;
    for (i = 0; i < tokens[array].size; ++i) {
        unsigned seen = 0;
        int j, key = object + 1;
        if (tokens[object].type != JSMN_OBJECT) {
            return MODELIO_GLB_MALFORMED;
        }
        for (j = 0; j < tokens[object].size; ++j) {
            const jsmntok_t *name = tokens+key;
            unsigned field = material_key(json,name,names,2);
            if (memchr(json+name->start,'\\',(size_t)(name->end-name->start))) {
                return MODELIO_GLB_UNSUPPORTED;
            }
            if (field < 2) {
                if ((seen & (1u << field)) || !integer_token(json,name+1,INT_MAX-1u)) {
                    return MODELIO_GLB_MALFORMED;
                }
                seen |= 1u << field;
            }
            key = cgltf_skip_json(tokens,key+1);
            if (key < 0) {
                return MODELIO_GLB_MALFORMED;
            }
        }
        object = key;
    }
    return MODELIO_GLB_OK;
}

/* EN: Strict numeric enum in a sampler field, without cgltf coercion.
 * RU: Строгий числовой enum поля sampler без преобразования cgltf. */
static int sampler_value(const char *json, const jsmntok_t *value, unsigned field)
{
    unsigned v = 0;
    ptrdiff_t i;
    if (!integer_token(json,value,MODELIO_GLTF_WRAP_MIRRORED_REPEAT)) {
        return 0;
    }
    for (i = value->start; i < value->end; ++i) {
        v = v * 10u + (unsigned)(json[i]-'0');
    }
    if (field == 0) { /* Magnification / Увеличение. */
        return v == MODELIO_GLTF_FILTER_NEAREST || v == MODELIO_GLTF_FILTER_LINEAR;
    }
    if (field == 1) { /* Minification / Уменьшение. */
        return v == MODELIO_GLTF_FILTER_NEAREST || v == MODELIO_GLTF_FILTER_LINEAR ||
            (v >= MODELIO_GLTF_FILTER_NEAREST_MIPMAP_NEAREST &&
             v <= MODELIO_GLTF_FILTER_LINEAR_MIPMAP_LINEAR);
    }
    return v == MODELIO_GLTF_WRAP_REPEAT || v == MODELIO_GLTF_WRAP_CLAMP_TO_EDGE ||
        v == MODELIO_GLTF_WRAP_MIRRORED_REPEAT;
}

/* EN: Check actual sampler objects, unique fields, integer types and enums.
 * RU: Проверить реальные sampler, уникальность полей, целые виды и enum. */
static modelio_glb_status sampler_objects(const char *json, const jsmntok_t *tokens, int array)
{
    static const char *const names[] = {"magFilter","minFilter","wrapS","wrapT"};
    int i, object = array + 1;
    for (i = 0; i < tokens[array].size; ++i) {
        unsigned seen = 0;
        int j, key = object + 1;
        if (tokens[object].type != JSMN_OBJECT) {
            return MODELIO_GLB_MALFORMED;
        }
        for (j = 0; j < tokens[object].size; ++j) {
            const jsmntok_t *name = tokens+key;
            unsigned field = material_key(json,name,names,4);
            if (memchr(json+name->start,'\\',(size_t)(name->end-name->start))) {
                return MODELIO_GLB_UNSUPPORTED;
            }
            if (field < 4) {
                if ((seen & (1u << field)) || !sampler_value(json,name+1,field)) {
                    return MODELIO_GLB_MALFORMED;
                }
                seen |= 1u << field;
            }
            key = cgltf_skip_json(tokens,key+1);
            if (key < 0) {
                return MODELIO_GLB_MALFORMED;
            }
        }
        object = key;
    }
    return MODELIO_GLB_OK;
}

/* EN: Validate all actual material records (not extras) and unique root
 * arrays. The texture query additionally validates sampler enums; no image reads.
 * RU: Проверить реальные материалы (не extras) и уникальность корневых
 * массивов. Для запроса текстур проверить enum sampler; без чтения изображений. */
static modelio_glb_status material_preflight(const char *json, const jsmntok_t *tokens, int sampler_checks)
{
    static const char *const names[] = {"materials","textures","asset","images","samplers"};
    unsigned seen = 0;
    int j, key = 1;
    for (j = 0; j < tokens[0].size; ++j) {
        const jsmntok_t *name = tokens+key, *value = name+1;
        unsigned field = material_key(json,name,names,5);
        if (memchr(json+name->start,'\\',(size_t)(name->end-name->start))) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (field < 5) {
            if ((seen & (1u << field)) ||
                (field != 2 && (value->type != JSMN_ARRAY || !value->size))) {
                return MODELIO_GLB_MALFORMED;
            }
            seen |= 1u << field;
            if (field == 1) {
                modelio_glb_status status = material_texture_objects(json,tokens,key+1);
                if (status != MODELIO_GLB_OK) {
                    return status;
                }
            } else if (field == 4 && sampler_checks) {
                modelio_glb_status status = sampler_objects(json,tokens,key+1);
                if (status != MODELIO_GLB_OK) {
                    return status;
                }
            } else if (field == 0) {
                int i, object = key+2;
                for (i = 0; i < value->size; ++i) {
                    modelio_glb_status status = material_fields(json,tokens,object,0);
                    if (status != MODELIO_GLB_OK) {
                        return status;
                    }
                    object = cgltf_skip_json(tokens,object);
                    if (object < 0) {
                        return MODELIO_GLB_MALFORMED;
                    }
                }
            }
        }
        key = cgltf_skip_json(tokens,key+1);
        if (key < 0) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    return MODELIO_GLB_OK;
}
