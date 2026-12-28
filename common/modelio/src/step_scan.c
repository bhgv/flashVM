/* Copyright (c) 2026 bhgv
 * EN: Strict single-section Part 21 grammar, schema detection and ID preflight.
 * RU: Строгая односекционная грамматика Part 21, выбор схемы и проверка ID.
 */
#include "step_scan.h"
#include <stdlib.h>
#include <string.h>


/* EN: Report syntax unless a previous resource or lexical error is recorded.
 * RU: Записать синтаксическую ошибку, если нет предыдущего отказа.
 */
static int malformed(step_scan *s)
{
    if (s->status == MODELIO_STEP_OK) {
        s->status = MODELIO_STEP_MALFORMED;
    }
    return 0;
}


/* EN: Require a kind, then advance. / RU: Проверить вид токена и перейти далее. */
static int take(step_scan *s, step_kind kind)
{
    if (s->token.kind != kind) {
        return malformed(s);
    }
    return step_next(s);
}


/* EN: Require an exact grammar keyword. / RU: Проверить ключевое слово грамматики. */
static int word(step_scan *s, const char *name)
{
    if (!step_is_word(s, name)) {
        return malformed(s);
    }
    return step_next(s);
}


/* EN: Bitset lookup for a previously bounded ID. / RU: Проверить ограниченный ID. */
static int marked(const unsigned char *bits, size_t id)
{
    return (bits[id / 8] & (1U << (id % 8))) != 0;
}


/* EN: Record a bounded ID in its bitset. / RU: Записать ограниченный ID. */
static void mark(unsigned char *bits, size_t id)
{
    bits[id / 8] = (unsigned char)(bits[id / 8] | (1U << (id % 8)));
}

/* EN: Forward recursive argument parser. / RU: Рекурсивный разбор аргументов. */
static int arguments(step_scan *s, size_t depth, int refs);


/* EN: Parse one scalar, reference, typed value or aggregate; refs enabled in DATA only.
 * RU: Разобрать скаляр, ссылку, типизированное значение или агрегат; ссылки только DATA.
 */
static int value(step_scan *s, size_t depth, int refs)
{
    switch (s->token.kind) {
        case STEP_REF:
            if (!refs) {
                return malformed(s);
            }
            mark(s->referenced_ids, s->token.id);
            return step_next(s);
        case STEP_WORD:
            return step_next(s) && arguments(s, depth + 1, refs);
        case STEP_LPAREN:
            return arguments(s, depth + 1, refs);
        case STEP_OMIT:
        case STEP_STRING:
        case STEP_BINARY:
        case STEP_NUMBER:
        case STEP_ENUM:
            return step_next(s);
        default:
            return malformed(s);
    }
}


/* EN: Parse a comma-separated parenthesized argument list at bounded depth.
 * RU: Разобрать список аргументов в скобках с ограниченной вложенностью.
 */
static int arguments(step_scan *s, size_t depth, int refs)
{
    if (depth > s->lim->max_depth) {
        s->status = MODELIO_STEP_LIMIT;
        return 0;
    }
    if (!take(s, STEP_LPAREN)) {
        return 0;
    }
    if (s->token.kind == STEP_RPAREN) {
        return step_next(s);
    }
    for (;;) {
        if (!value(s, depth, refs)) {
            return 0;
        }
        if (s->token.kind != STEP_COMMA) {
            return take(s, STEP_RPAREN);
        }
        if (!step_next(s)) {
            return 0;
        }
    }
}


/* EN: Compare the quoted FILE_SCHEMA identifier against the pinned schema.
 * RU: Сравнить строковый идентификатор FILE_SCHEMA с закреплённой схемой.
 */
static int schema_equal(const step_token *t, const char *name)
{
    size_t n = strlen(name);
    return t->kind == STEP_STRING && t->length == n + 2 &&
           memcmp(t->text + 1, name, n) == 0;
}


/* EN: Recognize one exact supported schema identifier and finish the header record.
 * RU: Распознать один точный идентификатор схемы и завершить запись заголовка.
 */
static int schema(step_scan *s, modelio_step_info *info)
{
    if (!word(s, "FILE_SCHEMA") || !take(s, STEP_LPAREN) || !take(s, STEP_LPAREN)) {
        return 0;
    }
    if (s->lim->max_depth < 2) {
        s->status = MODELIO_STEP_LIMIT;
        return 0;
    }
    if (schema_equal(&s->token, "CONFIG_CONTROL_DESIGN")) {
        info->profile = MODELIO_STEP_AP203;
    } else if (schema_equal(&s->token, "AP203_CONFIGURATION_CONTROLLED_3D_DESIGN_OF_MECHANICAL_PARTS_AND_ASSEMBLIES_MIM_LF")) {
        info->profile = MODELIO_STEP_AP203E2;
    } else if (schema_equal(&s->token, "AUTOMOTIVE_DESIGN")) {
        info->profile = MODELIO_STEP_AP214;
    } else if (schema_equal(&s->token, "AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF")) {
        info->profile = MODELIO_STEP_AP242;
    } else {
        s->status = MODELIO_STEP_UNSUPPORTED;
        return 0;
    }
    if (!step_next(s)) {
        return 0;
    }
    if (s->token.kind == STEP_COMMA) {
        s->status = MODELIO_STEP_UNSUPPORTED;
        return 0;
    }
    return take(s, STEP_RPAREN) && take(s, STEP_RPAREN) && take(s, STEP_SEMI);
}


/* EN: Require standard header prefix and its three records in order.
 * RU: Проверить стандартный заголовок и три его записи в указанном порядке.
 */
static int header(step_scan *s, modelio_step_info *info)
{
    return word(s, "ISO-10303-21") && take(s, STEP_SEMI) &&
           word(s, "HEADER") && take(s, STEP_SEMI) &&
           word(s, "FILE_DESCRIPTION") && arguments(s, 1, 0) && take(s, STEP_SEMI) &&
           word(s, "FILE_NAME") && arguments(s, 1, 0) && take(s, STEP_SEMI) &&
           schema(s, info) && word(s, "ENDSEC") && take(s, STEP_SEMI);
}


/* EN: Parse a simple entity type and arguments; not EXPRESS type checking.
 * RU: Разобрать имя типа и аргументы, без проверки типов EXPRESS.
 */
static int simple_entity(step_scan *s, size_t depth)
{
    return take(s, STEP_WORD) && arguments(s, depth, 1);
}


/* EN: Accept simple or complex instances, unique IDs and bounded entity count.
 * RU: Допустить простую или сложную сущность, уникальный ID и лимит числа записей.
 */
static int record(step_scan *s, modelio_step_info *info)
{
    size_t id = s->token.id;
    if (info->instance_count == s->lim->max_instances) {
        s->status = MODELIO_STEP_LIMIT;
        return 0;
    }
    if (marked(s->defined_ids, id)) {
        return malformed(s);
    }
    mark(s->defined_ids, id);
    ++info->instance_count;
    if (id > info->largest_id) {
        info->largest_id = id;
    }
    if (!take(s, STEP_REF) || !take(s, STEP_EQUAL)) {
        return 0;
    }
    if (s->token.kind == STEP_LPAREN) {
        if (!step_next(s) || !simple_entity(s, 2)) {
            return 0;
        }
        while (s->token.kind == STEP_WORD) {
            if (!simple_entity(s, 2)) {
                return 0;
            }
        }
        if (!take(s, STEP_RPAREN)) {
            return 0;
        }
    } else if (!simple_entity(s, 1)) {
        return 0;
    }
    return take(s, STEP_SEMI);
}


/* EN: Scan DATA records, record exact pass boundaries and reject unresolved references.
 * RU: Проверить DATA, сохранить точные границы двух проходов и отклонить отсутствующие ссылки.
 */
static int data_section(step_scan *s, step_sections *sections, size_t bytes)
{
    size_t i;
    if (!word(s, "DATA")) {
        return 0;
    }
    sections->data_start = s->pos;
    if (!take(s, STEP_SEMI)) {
        return 0;
    }
    while (s->token.kind == STEP_REF) {
        if (!record(s, &sections->info)) {
            return 0;
        }
    }
    if (!word(s, "ENDSEC")) {
        return 0;
    }
    sections->data_end = s->pos;
    if (!take(s, STEP_SEMI) || !word(s, "END-ISO-10303-21") || !take(s, STEP_SEMI) ||
        s->token.kind != STEP_EOF) {
        return malformed(s);
    }
    for (i = 0; i < bytes; ++i) {
        if ((s->referenced_ids[i] & (unsigned char)~s->defined_ids[i]) != 0) {
            return malformed(s);
        }
    }
    return 1;
}


/* EN: Validate arguments, bound bitmap allocation, scan, then transfer result atomically.
 * RU: Проверить аргументы, ограничить битовые карты, разобрать и передать результат атомарно.
 */
modelio_step_status step_scan_exchange(const void *data, size_t size,
    const modelio_step_limits *limits, step_sections *out)
{
    step_scan s;
    step_sections result;
    size_t bytes;
    if (!data || !limits || !out || !limits->max_entity_id ||
        limits->max_entity_id > MODELIO_STEP_ID_CEILING || !limits->max_depth ||
        limits->max_depth > MODELIO_STEP_DEPTH_CEILING || !limits->max_token_bytes) {
        return MODELIO_STEP_ARGUMENT;
    }
    if (size > limits->max_input_bytes) {
        return MODELIO_STEP_LIMIT;
    }
    memset(&s, 0, sizeof(s));
    memset(&result, 0, sizeof(result));
    s.data = (const unsigned char *)data;
    s.size = size;
    s.lim = limits;
    bytes = limits->max_entity_id / 8 + 1;
    s.defined_ids = (unsigned char *)calloc(bytes, 1);
    s.referenced_ids = (unsigned char *)calloc(bytes, 1);
    if (!s.defined_ids || !s.referenced_ids) {
        s.status = MODELIO_STEP_MEMORY;
    } else if (step_next(&s) && header(&s, &result.info) && data_section(&s, &result, bytes)) {
        *out = result;
    } else if (s.status == MODELIO_STEP_OK) {
        s.status = MODELIO_STEP_MALFORMED;
    }
    free(s.referenced_ids);
    free(s.defined_ids);
    return s.status;
}


/* EN: Public structural probe; never initialize the C++ schema registry.
 * RU: Публичная структурная проверка без реестра C++.
 */
modelio_step_status modelio_step_probe(const void *data, size_t size,
    const modelio_step_limits *limits, modelio_step_info *out)
{
    step_sections sections;
    modelio_step_status status;
    if (!out) {
        return MODELIO_STEP_ARGUMENT;
    }
    status = step_scan_exchange(data, size, limits, &sections);
    if (status == MODELIO_STEP_OK) {
        *out = sections.info;
    }
    return status;
}
