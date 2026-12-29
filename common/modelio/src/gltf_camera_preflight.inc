/* Copyright (c) 2026 bhgv */
/* EN: Strict numeric token preflight for camera projection fields, before
 * the vendor callback can silently substitute zero. Reject duplicate known
 * fields and distinguish required from optional keys.
 * RU: Строгие числа камеры до возможной подстановки нуля библиотекой.
 * Запретить дубликаты известных полей, разделить обязательные и опциональные. */
static modelio_glb_status camera_fields(const char *json, const jsmntok_t *tokens,
    int object, int perspective)
{
    static const char *const persp[] = {"znear","yfov","zfar","aspectRatio"};
    static const char *const ortho[] = {"znear","zfar","xmag","ymag"};
    const char *const *names = perspective ? persp : ortho;
    unsigned seen = 0;
    int j, key = object + 1;
    if (tokens[object].type != JSMN_OBJECT) {
        return MODELIO_GLB_MALFORMED;
    }
    for (j = 0; j < tokens[object].size; ++j) {
        const jsmntok_t *name = tokens + key, *value = name + 1;
        unsigned field;
        float number;
        if (memchr(json+name->start,'\\',(size_t)(name->end-name->start))) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        for (field = 0; field < 4; ++field) {
            if (key_is(json,name,names[field])) {
                break;
            }
        }
        if (field < 4) {
            if ((seen & (1u << field)) || value->type != JSMN_PRIMITIVE ||
                !modelio_text_parse_float((const unsigned char *)json+value->start,
                    (size_t)(value->end-value->start),&number)) {
                return MODELIO_GLB_MALFORMED;
            }
            seen |= 1u << field;
        }
        key = cgltf_skip_json(tokens,key+1);
        if (key < 0) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    return (perspective ? (seen & 3u) == 3u : seen == 15u) ?
        MODELIO_GLB_OK : MODELIO_GLB_MALFORMED;
}


/* EN: Actual camera objects, not arbitrary extras. cgltf identifies the type
 * by its data object; require the declared type to agree with it explicitly.
 * RU: Только объекты камер, не extras. cgltf определяет тип по объекту данных;
 * требовать согласования с явно указанным type. */
static modelio_glb_status camera_objects(const char *json, const jsmntok_t *tokens, int array)
{
    int j, object = array + 1;
    if (tokens[array].type != JSMN_ARRAY) {
        return MODELIO_GLB_MALFORMED;
    }
    for (j = 0; j < tokens[array].size; ++j) {
        int type = 0, projection = 0, k, key = object + 1;
        if (tokens[object].type != JSMN_OBJECT) {
            return MODELIO_GLB_MALFORMED;
        }
        for (k = 0; k < tokens[object].size; ++k) {
            const jsmntok_t *name = tokens + key, *value = name + 1;
            const int perspective = key_is(json,name,"perspective");
            if (memchr(json+name->start,'\\',(size_t)(name->end-name->start))) {
                return MODELIO_GLB_UNSUPPORTED;
            }
            if (key_is(json,name,"type")) {
                if (type || value->type != JSMN_STRING) {
                    return MODELIO_GLB_MALFORMED;
                }
                type = key_is(json,value,"perspective") ? 1 :
                    key_is(json,value,"orthographic") ? 2 : 0;
                if (!type) {
                    return MODELIO_GLB_MALFORMED;
                }
            } else if (perspective || key_is(json,name,"orthographic")) {
                modelio_glb_status status;
                if (projection) {
                    return MODELIO_GLB_MALFORMED;
                }
                projection = perspective ? 1 : 2;
                status = camera_fields(json,tokens,key+1,perspective);
                if (status != MODELIO_GLB_OK) {
                    return status;
                }
            }
            key = cgltf_skip_json(tokens,key+1);
            if (key < 0) {
                return MODELIO_GLB_MALFORMED;
            }
        }
        if (!type || type != projection) {
            return MODELIO_GLB_MALFORMED;
        }
        object = key;
    }
    return MODELIO_GLB_OK;
}
