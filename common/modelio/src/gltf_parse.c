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

/* EN/RU: Metadata floats are not used in geometry / Числа метаданных не
 * используются в геометрии. s: numeric string / строка числа.
 */
static double metadata_float(const char *s)
{
    double value = strtod(s, NULL);
    if (!isfinite(value) || value > FLT_MAX || value < -FLT_MAX) {
        return 0;
    }
    return value;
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

/* EN/RU: Parse checked JSON with tracked allocations / Разобрать проверенный
 * JSON с учтёнными выделениями. budget: state / бюджет; json,size: input / вход;
 * out: metadata only on success / метаданные только при успехе. */
modelio_glb_status modelio_gltf_parse(GltfBudget *budget, const char *json,
    size_t size, cgltf_data **out)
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
