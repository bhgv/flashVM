/* Copyright (c) 2026 bhgv
 * EN: Budgeted, memory-only cgltf metadata bridge.
 * RU: Мост метаданных cgltf в памяти с бюджетом.
 */
#include <limits.h>
#include <float.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "text_decimal.h"

/* EN/RU: Bounded unsigned conversion for vendor integers / Ограниченный разбор
 * беззнаковых целых для библиотеки. s: token / токен; limit: bound / предел.
 */
static unsigned long long parse_unsigned(const char *s, unsigned long long limit)
{
    unsigned long long value = 0;
    for (; *s; ++s) {
        unsigned digit = (unsigned char)*s - (unsigned)'0';
        if (digit > 9 || value > (limit - digit) / 10) {
            return limit;
        }
        value = value * 10 + digit;
    }
    return value;
}

/* EN: Convert vendor metadata floats without depending on process locale.
 * The scene preflight rejects invalid transform tokens before this callback;
 * unrelated metadata floats remain outside the geometry contract.
 * RU: Числа метаданных без зависимости от локали. Preflight сцены отклоняет
 * неверные числа преобразований до callback; прочие поля вне договора геометрии. */
static double metadata_float(const char *s)
{
    float value;
    return modelio_text_parse_float((const unsigned char *)s, strlen(s), &value) ? value : 0.0;
}

#define CGLTF_ATOI(s) ((int)parse_unsigned((s), INT_MAX))
#define CGLTF_ATOLL(s) ((long long)parse_unsigned((s), LLONG_MAX))
#define CGLTF_ATOF(s) metadata_float(s)
#define CGLTF_IMPLEMENTATION
#include "gltf_private.h"

union GltfAllocation {
    struct {
        GltfAllocation *next; /* Next allocation / Следующее выделение. */
        GltfAllocation *prev; /* Previous allocation / Предыдущее выделение. */
        size_t bytes; /* Header and payload / Заголовок и данные. */
    } link;
    long double alignment; /* Alignment for vendor structures / Выравнивание. */
    void *pointer_alignment; /* Pointer alignment / Выравнивание указателя. */
};

/* EN/RU: Fail without entering the vendor's partial-object destructor
 * (which assumes some failed arrays were allocated); all blocks are tracked.
 * Не входить в деструктор неполного объекта библиотеки при отказе выделения;
 * все блоки учтены. budget,error: allocation state/status / бюджет и статус.
 */
static void allocation_error(GltfBudget *budget, modelio_glb_status error)
{
    budget->error = error;
    if (budget->escape) {
        longjmp(*budget->escape, 1);
    }
}

/* EN/RU: Budgeted allocator callback / Выделение с бюджетом.
 * user: GltfBudget / бюджет; size: requested bytes / байты.
 */
static void *budget_alloc(void *user, cgltf_size size)
{
    GltfBudget *budget = (GltfBudget *)user;
    GltfAllocation *a;
    if (budget->error != MODELIO_GLB_OK) {
        return NULL;
    }
    if (!size) {
        size = 1;
    }
    if (size > budget->limit - budget->used ||
        sizeof(*a) > budget->limit - budget->used - size) {
        allocation_error(budget, MODELIO_GLB_LIMIT);
        return NULL;
    }
    a = (GltfAllocation *)malloc(sizeof(*a) + size);
    if (!a) {
        allocation_error(budget, MODELIO_GLB_MEMORY);
        return NULL;
    }
    a->link.bytes = sizeof(*a) + size;
    a->link.prev = NULL;
    a->link.next = budget->head;
    if (budget->head) {
        budget->head->link.prev = a;
    }
    budget->head = a;
    budget->used += a->link.bytes;
    return a + 1;
}

/* EN/RU: Release tracked payload / Освободить учтённые данные.
 * user: budget / бюджет; ptr: allocation or NULL / выделение или NULL.
 */
static void budget_free(void *user, void *ptr)
{
    GltfBudget *budget = (GltfBudget *)user;
    GltfAllocation *a;
    if (!ptr) {
        return;
    }
    a = (GltfAllocation *)ptr - 1;
    if (a->link.prev) {
        a->link.prev->link.next = a->link.next;
    } else {
        budget->head = a->link.next;
    }
    if (a->link.next) {
        a->link.next->link.prev = a->link.prev;
    }
    budget->used -= a->link.bytes;
    free(a);
}

/* EN/RU: Release parser blocks, even after aborted allocation / Освободить
 * блоки парсера даже после прерванного выделения. budget: state / бюджет. */
void modelio_gltf_budget_clear(GltfBudget *budget)
{
    while (budget->head) {
        budget_free(budget, budget->head + 1);
    }
}

/* EN/RU: Deny parser filesystem access / Запрет файловых операций парсера.
 * memory,file,path,size,data: vendor callback arguments, unused /
 * аргументы обратного вызова библиотеки, не используются.
 */
static cgltf_result deny_file(const cgltf_memory_options *memory,
    const cgltf_file_options *file, const char *path, cgltf_size *size, void **data)
{
    (void)memory;
    (void)file;
    (void)path;
    (void)size;
    (void)data;
    return cgltf_result_io_error;
}

/* EN/RU: Match raw member name / Сопоставить исходное имя поля.
 * json: validated JSON / проверенный JSON; tok: token / токен; name: key / ключ.
 */
static int key_is(const char *json, const jsmntok_t *tok, const char *name)
{
    return cgltf_json_strcmp(tok, (const uint8_t *)json, name) == 0;
}

/* EN/RU: Verify integer syntax and range / Проверить синтаксис и диапазон
 * целого. json,tok: source token / исходный токен; limit: inclusive / включительно.
 */
static int integer_token(const char *json, const jsmntok_t *tok, size_t limit)
{
    size_t n = 0;
    ptrdiff_t i;
    if (tok->type != JSMN_PRIMITIVE || tok->start == tok->end) {
        return 0;
    }
    for (i = tok->start; i < tok->end; ++i) {
        unsigned d = (unsigned char)json[i] - (unsigned)'0';
        if (d > 9 || d > limit || n > (limit - d) / 10) {
            return 0;
        }
        n = n * 10 + d;
    }
    return 1;
}

/* EN/RU: Check geometry integer fields and reject extension dispatch before
 * cgltf; no general schema validation / Проверить целые поля геометрии и
 * запретить расширения до cgltf; без общей проверки схемы.
 * json: validated text / проверенный текст; tokens,n: JSMN tokens / токены.
 */
static modelio_glb_status preflight(const char *json, const jsmntok_t *tokens, int n)
{
    static const char *const fields[] = {
        "buffer", "bufferView", "byteOffset", "byteLength", "byteStride",
        "count", "componentType", "mode", "indices", "material",
        "POSITION", "NORMAL", "TEXCOORD_0"
    };
    int i;
    size_t k;
    for (i = 0; i + 1 < n; ++i) {
        const jsmntok_t *key = &tokens[i], *value = key + 1;
        if (key->type != JSMN_STRING || !key->size) {
            continue;
        }
        if (key_is(json, key, "extras")) {
            int next = cgltf_skip_json(tokens, i + 1);
            if (next < 0 || next > n) {
                return MODELIO_GLB_MALFORMED;
            }
            i = next - 1;
            continue;
        }
        if (key_is(json, key, "sparse") || key_is(json, key, "targets")) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        if (key_is(json, key, "extensions") || key_is(json, key, "extensionsUsed") ||
            key_is(json, key, "extensionsRequired")) {
            if ((value->type != JSMN_OBJECT && value->type != JSMN_ARRAY) || value->size) {
                return MODELIO_GLB_UNSUPPORTED;
            }
        }
        for (k = 0; k < sizeof(fields) / sizeof(fields[0]); ++k) {
            if (key_is(json, key, fields[k])) {
                /* All relevant fields fit signed int, including vendor pointer indexes. */
                if (!integer_token(json, value, INT_MAX - 1u)) {
                    return MODELIO_GLB_MALFORMED;
                }
                break;
            }
        }
        if (key_is(json, key, "normalized") &&
            !(value->type == JSMN_PRIMITIVE &&
              ((value->end - value->start == 4 && !memcmp(json + value->start, "true", 4)) ||
               (value->end - value->start == 5 && !memcmp(json + value->start, "false", 5))))) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    return MODELIO_GLB_OK;
}

/* EN: Validate a raw scalar index array; no coercion of signs/booleans.
 * RU: Проверить массив индексов, без преобразования знаков/boolean. */
static int index_array(const char *json, const jsmntok_t *tok)
{
    int i;
    if (tok->type != JSMN_ARRAY) {
        return 0;
    }
    for (i = 1; i <= tok->size; ++i) {
        if (!integer_token(json, tok + i, INT_MAX - 1u)) {
            return 0;
        }
    }
    return 1;
}


/* EN: Validate exact finite transform component arrays with the same decimal
 * routine used by the vendor callback. JSON syntax was checked by GLB probe.
 * RU: Проверить точные конечные компоненты тем же десятичным преобразованием,
 * что и callback библиотеки; синтаксис JSON уже проверен GLB probe. */
static int transform_array(const char *json, const jsmntok_t *tok, int count)
{
    int i;
    float value;
    if (tok->type != JSMN_ARRAY || tok->size != count) {
        return 0;
    }
    for (i = 1; i <= count; ++i) {
        const jsmntok_t *item = tok + i;
        if (item->type != JSMN_PRIMITIVE ||
            !modelio_text_parse_float((const unsigned char *)json + item->start,
                (size_t)(item->end - item->start), &value)) {
            return 0;
        }
    }
    return 1;
}


/* EN: Walk only actual scene/node objects, not arbitrary extras/material
 * keys. Reject escaped property names instead of silently missing a field
 * in cgltf's raw-name dispatch; reject duplicate recognized fields.
 * RU: Обойти объекты scene/node, не произвольные extras/material. Имена
 * с escape отклонять вместо пропуска библиотекой; известные поля уникальны. */
static modelio_glb_status scene_objects(const char *json, const jsmntok_t *tokens,
    int array, int nodes)
{
    static const char *const node_keys[] = {
        "children", "mesh", "skin", "camera", "translation", "rotation", "scale", "matrix", "weights"
    };
    int object, k;
    if (tokens[array].type != JSMN_ARRAY) {
        return MODELIO_GLB_MALFORMED;
    }
    object = array + 1;
    for (k = 0; k < tokens[array].size; ++k) {
        unsigned seen = 0;
        int j, key = object + 1;
        if (tokens[object].type != JSMN_OBJECT) {
            return MODELIO_GLB_MALFORMED;
        }
        for (j = 0; j < tokens[object].size; ++j) {
            const jsmntok_t *name = tokens + key;
            const jsmntok_t *value = name + 1;
            unsigned type = 0;
            if (memchr(json + name->start, '\\', (size_t)(name->end - name->start))) {
                return MODELIO_GLB_UNSUPPORTED;
            }
            if (nodes) {
                for (type = 0; type < sizeof(node_keys)/sizeof(node_keys[0]); ++type) {
                    if (key_is(json,name,node_keys[type])) {
                        break;
                    }
                }
            } else {
                type = key_is(json,name,"nodes") ? 0u : 9u;
            }
            if (type < 9u) {
                if (seen & (1u << type)) {
                    return MODELIO_GLB_MALFORMED;
                }
                seen |= 1u << type;
                if ((type == 0u && !index_array(json,value)) ||
                    (type >= 1u && type <= 3u && !integer_token(json,value,INT_MAX-1u)) ||
                    (type >= 4u && type <= 7u &&
                        !transform_array(json,value,type == 7u ? 16 : type == 5u ? 4 : 3))) {
                    return MODELIO_GLB_MALFORMED;
                }
            }
            key = cgltf_skip_json(tokens,key+1);
            if (key < 0) {
                return MODELIO_GLB_MALFORMED;
            }
        }
        if (nodes && (seen & (1u << 7)) && (seen & ((1u << 4)|(1u << 5)|(1u << 6)))) {
            return MODELIO_GLB_MALFORMED;
        }
        object = key;
    }
    return MODELIO_GLB_OK;
}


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


/* EN: Strict scene selector and node/scene array preflight before cgltf.
 * RU: Строгая проверка индекса сцены и массивов узлов/сцен до cgltf. */
static modelio_glb_status scene_preflight(const char *json, const jsmntok_t *tokens, int checks)
{
    static const char *const keys[] = {"nodes","scenes","scene","meshes","asset","animations","skins","cameras"};
    unsigned seen = 0;
    int j, key = 1;
    for (j = 0; j < tokens[0].size; ++j) {
        const jsmntok_t *name = tokens + key;
        unsigned type;
        if (memchr(json + name->start,'\\',(size_t)(name->end-name->start))) {
            return MODELIO_GLB_UNSUPPORTED;
        }
        for (type = 0; type < sizeof(keys)/sizeof(keys[0]); ++type) {
            if (key_is(json,name,keys[type])) {
                break;
            }
        }
        if (type < sizeof(keys)/sizeof(keys[0])) {
            modelio_glb_status result;
            if (seen & (1u << type)) {
                return MODELIO_GLB_MALFORMED;
            }
            seen |= 1u << type;
            if (type < 2u) {
                result = scene_objects(json,tokens,key+1,type == 0u);
                if (result != MODELIO_GLB_OK) {
                    return result;
                }
            } else if (type == 7u && checks == MODELIO_GLTF_CHECK_CAMERA) {
                result = camera_objects(json,tokens,key+1);
                if (result != MODELIO_GLB_OK) {
                    return result;
                }
            } else if (type == 2u && !integer_token(json,name+1,INT_MAX-1u)) {
                return MODELIO_GLB_MALFORMED;
            }
        }
        key = cgltf_skip_json(tokens,key+1);
        if (key < 0) {
            return MODELIO_GLB_MALFORMED;
        }
    }
    return MODELIO_GLB_OK;
}


/* EN/RU: Parse checked JSON with tracked allocations / Разобрать проверенный
 * JSON с учтёнными выделениями. budget: state / бюджет; json,size: input / вход;
 * scene_checks: strict scene preflight / строгая проверка сцены;
 * out: metadata only on success / метаданные только при успехе. */
modelio_glb_status modelio_gltf_parse(GltfBudget *budget, const char *json,
    size_t size, int scene_checks, cgltf_data **out)
{
    cgltf_options options;
    cgltf_result result;
    jmp_buf escape;
    jsmn_parser parser;
    jsmntok_t *tokens;
    int count, parsed;
    modelio_glb_status status;
    /* Token walk uses signed int and the vendor adds a sentinel token. */
    if (size > (size_t)(INT_MAX - 1) / 2 || size >= SIZE_MAX / sizeof(*tokens)) {
        return MODELIO_GLB_LIMIT;
    }
    jsmn_init(&parser);
    count = jsmn_parse(&parser, json, size, NULL, 0);
    if (count < 1) {
        return MODELIO_GLB_MALFORMED;
    }
    tokens = (jsmntok_t *)budget_alloc(budget, ((size_t)count + 1) * sizeof(*tokens));
    if (!tokens) {
        return budget->error;
    }
    jsmn_init(&parser);
    parsed = jsmn_parse(&parser, json, size, tokens, (size_t)count);
    status = parsed == count ? preflight(json, tokens, count) : MODELIO_GLB_MALFORMED;
    if (status == MODELIO_GLB_OK && scene_checks) {
        status = scene_preflight(json,tokens,scene_checks);
    }
    budget_free(budget, tokens);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    memset(&options, 0, sizeof(options));
    options.type = cgltf_file_type_gltf;
    options.json_token_count = (size_t)count;
    options.memory.user_data = budget;
    options.memory.alloc_func = budget_alloc;
    options.memory.free_func = budget_free;
    options.file.read = deny_file;
    /* Vendor C parser has no resources other than our tracked allocations.
     * C99 setjmp boundary stays on this thread; never crosses a C++ frame.
     * Граница C99 на этом потоке; ресурсы парсера только учтённые блоки. */
    if (setjmp(escape) != 0) {
        budget->escape = NULL;
        return budget->error;
    }
    budget->escape = &escape;
    result = cgltf_parse(&options, json, size, out);
    budget->escape = NULL;
    if (budget->error != MODELIO_GLB_OK) {
        return budget->error;
    }
    if (result == cgltf_result_success) {
        return MODELIO_GLB_OK;
    }
    if (result == cgltf_result_out_of_memory) {
        return MODELIO_GLB_MEMORY;
    }
    if (result == cgltf_result_legacy_gltf) {
        return MODELIO_GLB_UNSUPPORTED;
    }
    return MODELIO_GLB_MALFORMED;
}
