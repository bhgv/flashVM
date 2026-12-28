/* Copyright (c) 2026 bhgv
 * EN: Two-pass C99 MTL decoder with exact limits and no resource resolution.
 * RU: Двухпроходный декодер MTL C99 с точными лимитами и без разрешения ресурсов.
 */
#include "modelio/mtl.h"
#include "text_decimal.h"
#include "mtl_options.h"
#include <stdlib.h>
#include <string.h>

typedef struct span {
    const unsigned char *data; /* Borrowed bytes / Заимствованные байты. */
    size_t size;              /* Length / Размер. */
} span;

typedef struct reader {
    modelio_mtl_library *target; /* NULL when counting / NULL при подсчёте. */
    size_t materials;           /* Declarations seen / Число объявлений. */
    size_t text;                /* Text bytes seen / Число байтов текста. */
    size_t remaining;           /* Unspent retained limit / Остаток лимита. */
    modelio_mtl_material current; /* One in-progress declaration / Текущее объявление. */
} reader;


/* EN/RU: Horizontal whitespace / Горизонтальные пробелы. */
static int blank(unsigned char c)
{
    return c == ' ' || c == '\t';
}


/* EN/RU: Trim a borrowed range / Обрезать пробелы диапазона. */
static span trim(span s)
{
    while (s.size && blank(*s.data)) {
        ++s.data;
        --s.size;
    }
    while (s.size && blank(s.data[s.size - 1])) {
        --s.size;
    }
    return s;
}


/* EN/RU: Consume one field / Прочитать одно поле. */
static span token(span *line)
{
    span t;
    *line = trim(*line);
    t.data = line->data;
    t.size = 0;
    while (t.size < line->size && !blank(t.data[t.size])) {
        ++t.size;
    }
    line->data += t.size;
    line->size -= t.size;
    return t;
}


/* EN/RU: Case-sensitive literal / Литерал с учётом регистра. */
static int equals(span t, const char *literal)
{
    return t.size == strlen(literal) && memcmp(t.data, literal, t.size) == 0;
}


/* EN: Charge and retain a nonempty string without a terminator.
 * RU: Учесть и сохранить непустую строку без терминатора. */
static modelio_mtl_status retain(reader *r, span text, modelio_mtl_span *out)
{
    if (!text.size) {
        return MODELIO_MTL_MALFORMED;
    }
    if (text.size > r->remaining || (r->target &&
        (r->text > r->target->text_size || text.size > r->target->text_size - r->text))) {
        return MODELIO_MTL_LIMIT;
    }
    out->offset = r->text;
    out->size = text.size;
    if (r->target) {
        memcpy(r->target->text + r->text, text.data, text.size);
    }
    r->text += text.size;
    r->remaining -= text.size;
    return MODELIO_MTL_OK;
}


/* EN: Copy only the previous completed declaration.
 * RU: Копировать только предыдущее завершённое объявление. */
static void finish(reader *r)
{
    if (r->target && r->materials) {
        r->target->materials[r->materials - 1] = r->current;
    }
}


/* EN: Start a declaration with explicit defaults and no supplied properties.
 * RU: Начать объявление с явными defaults и без заданных свойств. */
static modelio_mtl_status begin(reader *r, span name)
{
    modelio_mtl_status result;
    if (sizeof(r->current) > r->remaining ||
        (r->target && r->materials >= r->target->material_count)) {
        return MODELIO_MTL_LIMIT;
    }
    finish(r);
    memset(&r->current, 0, sizeof(r->current));
    r->current.opacity = 1.0f;
    r->current.optical_density = 1.0f;
    r->remaining -= sizeof(r->current);
    result = retain(r, name, &r->current.name);
    if (result == MODELIO_MTL_OK) {
        ++r->materials;
    }
    return result;
}


/* EN: Exactly n numeric fields; nonnegative finite RGB or scalar.
 * RU: Ровно n чисел; конечные неотрицательные RGB или скаляры. */
static modelio_mtl_status numbers(span line, float *values, unsigned n)
{
    unsigned i;
    for (i = 0; i < n; ++i) {
        span t = token(&line);
        if (!modelio_text_parse_float(t.data, t.size, values + i) || values[i] < 0.0f) {
            return MODELIO_MTL_MALFORMED;
        }
    }
    return trim(line).size ? MODELIO_MTL_MALFORMED : MODELIO_MTL_OK;
}


/* EN: Recognize classic RGB triplets only; other representations fail.
 * RU: Только классические RGB-тройки; другие представления отклоняются. */
static modelio_mtl_status rgb(reader *r, span line, float *values, unsigned bit)
{
    span probe = line;
    span kind = token(&probe);
    modelio_mtl_status status;
    if (r->current.present & bit) {
        return MODELIO_MTL_MALFORMED;
    }
    if (equals(kind, "xyz") || equals(kind, "spectral")) {
        return MODELIO_MTL_UNSUPPORTED;
    }
    status = numbers(line, values, 3);
    if (status == MODELIO_MTL_OK) {
        r->current.present |= bit;
    }
    return status;
}


/* EN: Strict unsigned decimal illum, range 0..10, no decimal/exponent.
 * RU: Строгий беззнаковый десятичный illum 0..10, без дроби и экспоненты. */
static modelio_mtl_status illumination(reader *r, span line)
{
    unsigned value = 0;
    size_t i;
    if ((r->current.present & MODELIO_MTL_ILLUM) || !line.size) {
        return MODELIO_MTL_MALFORMED;
    }
    for (i = 0; i < line.size; ++i) {
        if (line.data[i] < '0' || line.data[i] > '9') {
            return MODELIO_MTL_MALFORMED;
        }
        value = value * 10u + (unsigned)(line.data[i] - '0');
        if (value > 10u) {
            return MODELIO_MTL_MALFORMED;
        }
    }
    r->current.illumination = value;
    r->current.present |= MODELIO_MTL_ILLUM;
    return MODELIO_MTL_OK;
}


/* EN: Normalize d and Tr to opacity; reject conflicts and unsupported -halo.
 * RU: Нормализовать d и Tr в opacity; отклонить конфликт и неподдержанный -halo. */
static modelio_mtl_status scalar(reader *r, span type, span line)
{
    float value;
    unsigned bit;
    float *field;
    float maximum;
    if (equals(type, "Ns")) {
        bit = MODELIO_MTL_NS;
        field = &r->current.shininess;
        maximum = 1000.0f;
    } else if (equals(type, "Ni")) {
        bit = MODELIO_MTL_NI;
        field = &r->current.optical_density;
        maximum = -1.0f;
    } else {
        span probe = line;
        if (equals(token(&probe), "-halo")) {
            return MODELIO_MTL_UNSUPPORTED;
        }
        bit = MODELIO_MTL_OPACITY;
        field = &r->current.opacity;
        maximum = 1.0f;
    }
    if ((r->current.present & bit) || numbers(line, &value, 1) != MODELIO_MTL_OK ||
        (maximum >= 0.0f && value > maximum) || (bit == MODELIO_MTL_NI && value <= 0.0f)) {
        return MODELIO_MTL_MALFORMED;
    }
    *field = equals(type, "Tr") ? 1.0f - value : value;
    r->current.present |= bit;
    return MODELIO_MTL_OK;
}


/* EN: Parse supported options and retain only the remaining opaque map path.
 * RU: Разобрать поддержанные опции, сохранить только непрозрачный путь карты. */
static modelio_mtl_status texture(reader *r, span type, span line)
{
    static const char *const names[MODELIO_MTL_MAP_COUNT] = {
        "map_Ka", "map_Kd", "map_Ks", "map_Ke", "map_Ns", "map_d", "bump", "disp", "decal"
    };
    unsigned i;
    for (i = 0; i < MODELIO_MTL_MAP_COUNT; ++i) {
        if (equals(type, names[i]) || (i == MODELIO_MTL_MAP_BUMP && equals(type, "map_bump"))) {
            if (r->current.maps[i].size || !line.size) {
                return MODELIO_MTL_MALFORMED;
            }
            modelio_mtl_status status = modelio_mtl_parse_options(&line.data, &line.size,
                i, &r->current.map_options[i]);
            if (status != MODELIO_MTL_OK) {
                return status;
            }
            return retain(r, line, &r->current.maps[i]);
        }
    }
    return MODELIO_MTL_UNSUPPORTED;
}


/* EN: Separate comments, reject controls and continuation; dispatch one line.
 * RU: Отделить комментарии, отклонить управления и продолжение; разобрать строку. */
static modelio_mtl_status statement(reader *r, span line)
{
    size_t i;
    span type;
    for (i = 0; i < line.size; ++i) {
        unsigned char c = line.data[i];
        if ((c < 32u && !blank(c)) || c == 127u) {
            return MODELIO_MTL_MALFORMED;
        }
        if (c == '#') {
            line.size = i;
            break;
        }
    }
    line = trim(line);
    if (line.size && line.data[line.size - 1] == '\\') {
        return MODELIO_MTL_UNSUPPORTED;
    }
    type = token(&line);
    line = trim(line);
    if (!type.size) {
        return MODELIO_MTL_OK;
    }
    if (equals(type, "newmtl")) {
        return begin(r, line);
    }
    if (!r->materials) {
        return MODELIO_MTL_MALFORMED;
    }
    if (equals(type, "Ka")) {
        return rgb(r, line, r->current.ambient, MODELIO_MTL_KA);
    }
    if (equals(type, "Kd")) {
        return rgb(r, line, r->current.diffuse, MODELIO_MTL_KD);
    }
    if (equals(type, "Ks")) {
        return rgb(r, line, r->current.specular, MODELIO_MTL_KS);
    }
    if (equals(type, "Ke")) {
        return rgb(r, line, r->current.emissive, MODELIO_MTL_KE);
    }
    if (equals(type, "Tf")) {
        return rgb(r, line, r->current.transmission, MODELIO_MTL_TF);
    }
    if (equals(type, "Ns") || equals(type, "Ni") || equals(type, "d") || equals(type, "Tr")) {
        return scalar(r, type, line);
    }
    if (equals(type, "illum")) {
        return illumination(r, line);
    }
    return texture(r, type, line);
}


/* EN: Parse CR, LF or CRLF and final unterminated line from a stable range.
 * RU: Разобрать CR, LF, CRLF и последнюю строку без терминатора. */
static modelio_mtl_status parse(reader *r, const unsigned char *data, size_t size)
{
    size_t p = 0;
    while (p < size) {
        span line;
        modelio_mtl_status status;
        line.data = data + p;
        line.size = 0;
        while (p < size && data[p] != '\r' && data[p] != '\n') {
            ++line.size;
            ++p;
        }
        status = statement(r, line);
        if (status != MODELIO_MTL_OK) {
            return status;
        }
        if (p < size) {
            ++p;
        }
    }
    finish(r);
    return MODELIO_MTL_OK;
}


/* EN/RU: Contract/Договор — modelio/mtl.h. */
void modelio_mtl_free(modelio_mtl_library *library)
{
    if (library) {
        free(library->materials);
        free(library->text);
        free(library);
    }
}


/* EN/RU: Contract/Договор — modelio/mtl.h. */
modelio_mtl_status modelio_mtl_decode(const void *data, size_t size,
    size_t max_library_bytes, modelio_mtl_library **out)
{
    modelio_mtl_library *library;
    reader r;
    modelio_mtl_status status;
    if (!data || !out) {
        return MODELIO_MTL_ARGUMENT;
    }
    if (max_library_bytes < sizeof(*library)) {
        return MODELIO_MTL_LIMIT;
    }
    memset(&r, 0, sizeof(r));
    r.remaining = max_library_bytes - sizeof(*library);
    status = parse(&r, data, size);
    if (status != MODELIO_MTL_OK) {
        return status;
    }
    library = calloc(1, sizeof(*library));
    if (!library) {
        return MODELIO_MTL_MEMORY;
    }
    library->material_count = r.materials;
    library->text_size = r.text;
    if (r.materials) {
        library->materials = malloc(r.materials * sizeof(*library->materials));
    }
    if (r.text) {
        library->text = malloc(r.text);
    }
    if ((r.materials && !library->materials) || (r.text && !library->text)) {
        modelio_mtl_free(library);
        return MODELIO_MTL_MEMORY;
    }
    memset(&r, 0, sizeof(r));
    r.remaining = max_library_bytes - sizeof(*library);
    r.target = library;
    status = parse(&r, data, size);
    if (status != MODELIO_MTL_OK || r.materials != library->material_count || r.text != library->text_size) {
        modelio_mtl_free(library);
        return status == MODELIO_MTL_OK ? MODELIO_MTL_MALFORMED : status;
    }
    *out = library;
    return MODELIO_MTL_OK;
}


/* EN/RU: Contract/Договор — modelio/mtl.h. */
modelio_mtl_status modelio_mtl_find(const modelio_mtl_library *library,
    const void *name, size_t name_size, size_t *out_index)
{
    size_t i;
    size_t found = 0;
    int matched = 0;
    if (!library || !name || !name_size || !out_index ||
        (library->material_count && !library->materials) || (library->text_size && !library->text)) {
        return MODELIO_MTL_ARGUMENT;
    }
    for (i = 0; i < library->material_count; ++i) {
        modelio_mtl_span s = library->materials[i].name;
        if (!s.size || s.offset > library->text_size || s.size > library->text_size - s.offset) {
            return MODELIO_MTL_ARGUMENT;
        }
        if (s.size == name_size && memcmp(library->text + s.offset, name, name_size) == 0) {
            if (matched) {
                return MODELIO_MTL_AMBIGUOUS;
            }
            found = i;
            matched = 1;
        }
    }
    if (!matched) {
        return MODELIO_MTL_NOT_FOUND;
    }
    *out_index = found;
    return MODELIO_MTL_OK;
}
