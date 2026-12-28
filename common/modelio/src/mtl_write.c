/* Copyright (c) 2026 bhgv
 * EN: Canonical bounded MTL text output, matching the classic reader.
 * RU: Канонический ограниченный вывод MTL, соответствующий классическому чтению.
 */
#include "modelio/mtl.h"
#include "text_decimal.h"
#include "mtl_options.h"
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>


/* EN: One output pass; NULL data counts bytes under the same limit.
 * RU: Один проход вывода; NULL data считает байты под тем же лимитом. */
typedef struct writer {
    unsigned char *data; /* Borrowed destination / Заимствованный буфер. */
    size_t size;         /* Bytes emitted / Число записанных байтов. */
    size_t capacity;     /* Maximum allowed bytes / Допустимый размер. */
} writer;


/* EN: Append size readable bytes, or count them, without exceeding capacity.
 * RU: Записать size доступных байтов или учесть их, не превышая capacity. */
static int append(writer *w, const void *data, size_t size)
{
    if (size > w->capacity - w->size) {
        return 0;
    }
    if (w->data && size) {
        memcpy(w->data + w->size, data, size);
    }
    w->size += size;
    return 1;
}


/* EN: Append a NUL-terminated constant without its terminator.
 * RU: Записать NUL-строку без терминатора. */
static int literal(writer *w, const char *text)
{
    return append(w, text, strlen(text));
}


/* EN: Validate a nonempty retained span prior to inserting it after a key.
 * Maps cannot start with '-' (would be interpreted as options).
 * RU: Проверить непустой диапазон до записи после ключа.
 * Карта не начинается с '-' (иначе это опции). */
static modelio_mtl_status named(writer *w, const modelio_mtl_library *library,
    const char *key, modelio_mtl_span value, int map)
{
    const char *name;
    size_t i;
    if (!value.size || value.offset > library->text_size ||
        value.size > library->text_size - value.offset) {
        return MODELIO_MTL_MALFORMED;
    }
    name = library->text + value.offset;
    if (name[0] == ' ' || name[0] == '\t' || name[value.size - 1] == ' ' ||
        name[value.size - 1] == '\t' || name[value.size - 1] == '\\') {
        return MODELIO_MTL_MALFORMED;
    }
    for (i = 0; i < value.size; ++i) {
        unsigned char c = (unsigned char)name[i];
        if ((c < 32u && c != '\t') || c == 127u || c == '#') {
            return MODELIO_MTL_MALFORMED;
        }
    }
    if (map && name[0] == '-') {
        return MODELIO_MTL_UNSUPPORTED;
    }
    if ((key && !literal(w, key)) || !literal(w, " ") || !append(w, name, value.size) ||
        !literal(w, "\n")) {
        return MODELIO_MTL_LIMIT;
    }
    return MODELIO_MTL_OK;
}


/* EN: Write n finite nonnegative values as locale-independent decimals.
 * When maximum is nonnegative it bounds each value; positive excludes zero.
 * RU: Записать n конечных неотрицательных чисел независимо от локали.
 * Неотрицательный maximum ограничивает значение; positive исключает ноль. */
static modelio_mtl_status numbers(writer *w, const char *key, const float *values,
    unsigned n, float maximum, int positive)
{
    unsigned i;
    if (!literal(w, key)) {
        return MODELIO_MTL_LIMIT;
    }
    for (i = 0; i < n; ++i) {
        char number[MODELIO_TEXT_FLOAT_BYTES];
        const float value = values[i];
        if (!isfinite(value) || value < 0.0f ||
            (positive && value == 0.0f) || (maximum >= 0.0f && value > maximum) ||
            !modelio_text_format_float(value, number)) {
            return MODELIO_MTL_MALFORMED;
        }
        if (!literal(w, " ") || !literal(w, number)) {
            return MODELIO_MTL_LIMIT;
        }
    }
    return literal(w, "\n") ? MODELIO_MTL_OK : MODELIO_MTL_LIMIT;
}


/* EN: Write only explicitly supplied properties, in a fixed canonical order.
 * RU: Записать только явно заданные свойства в фиксированном порядке. */
static modelio_mtl_status properties(writer *w, const modelio_mtl_material *m)
{
    const unsigned known = MODELIO_MTL_KA | MODELIO_MTL_KD | MODELIO_MTL_KS |
        MODELIO_MTL_KE | MODELIO_MTL_TF | MODELIO_MTL_NS | MODELIO_MTL_NI |
        MODELIO_MTL_OPACITY | MODELIO_MTL_ILLUM;
    const struct {
        unsigned flag;    /* Presence bit / Бит наличия. */
        const char *key;   /* Output MTL key / Ключ MTL. */
        const float *data; /* Borrowed values / Значения. */
        unsigned count;   /* Scalar or RGB / Скаляр или RGB. */
        float maximum;    /* Upper bound, or -1 / Верхняя граница или -1. */
        int positive;     /* Zero excluded / Ноль исключён. */
    } fields[] = {
        {MODELIO_MTL_KA, "Ka", m->ambient, 3, -1.0f, 0},
        {MODELIO_MTL_KD, "Kd", m->diffuse, 3, -1.0f, 0},
        {MODELIO_MTL_KS, "Ks", m->specular, 3, -1.0f, 0},
        {MODELIO_MTL_KE, "Ke", m->emissive, 3, -1.0f, 0},
        {MODELIO_MTL_TF, "Tf", m->transmission, 3, -1.0f, 0},
        {MODELIO_MTL_NS, "Ns", &m->shininess, 1, 1000.0f, 0},
        {MODELIO_MTL_NI, "Ni", &m->optical_density, 1, -1.0f, 1},
        {MODELIO_MTL_OPACITY, "d", &m->opacity, 1, 1.0f, 0}
    };
    unsigned i;
    if (m->present & ~known) {
        return MODELIO_MTL_UNSUPPORTED;
    }
    for (i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) {
        if (m->present & fields[i].flag) {
            modelio_mtl_status status = numbers(w, fields[i].key, fields[i].data,
                fields[i].count, fields[i].maximum, fields[i].positive);
            if (status != MODELIO_MTL_OK) {
                return status;
            }
        }
    }
    if (m->present & MODELIO_MTL_ILLUM) {
        char digit;
        if (m->illumination > 10u) {
            return MODELIO_MTL_MALFORMED;
        }
        if (!literal(w, "illum ")) {
            return MODELIO_MTL_LIMIT;
        }
        digit = (char)('0' + m->illumination);
        if (!(m->illumination == 10u ? literal(w, "10") : append(w, &digit, 1)) ||
            !literal(w, "\n")) {
            return MODELIO_MTL_LIMIT;
        }
    }
    return MODELIO_MTL_OK;
}


/* EN: Emit each explicitly supplied option before the path. w is a count
 * or output pass; o is stable metadata; kind identifies the map slot.
 * Unknown flags reject; invalid values reject without publishing output.
 * RU: Вывести явно заданные опции перед путём. w — проход подсчёта/записи,
 * o — стабильные метаданные, kind — вид карты. Ошибки без публикации вывода. */
static modelio_mtl_status map_options(writer *w, const modelio_mtl_map_options *o, unsigned kind)
{
    const struct {
        unsigned bit;       /* Presence flag / Флаг. */
        const char *key;    /* Output key / Ключ. */
        const float *value; /* Borrowed vector / Вектор. */
        unsigned n;         /* Components / Компоненты. */
    } numeric[] = {
        {MODELIO_MTL_OPT_OFFSET, " -o", o->offset, 3},
        {MODELIO_MTL_OPT_SCALE, " -s", o->scale, 3},
        {MODELIO_MTL_OPT_TURBULENCE, " -t", o->turbulence, 3},
        {MODELIO_MTL_OPT_MM, " -mm", o->base_gain, 2},
        {MODELIO_MTL_OPT_BUMP, " -bm", &o->bump_multiplier, 1}
    };
    static const struct {
        unsigned bit;    /* Switch flag / Флаг. */
        const char *key; /* Output key / Ключ. */
    } boolean[] = {
        {MODELIO_MTL_OPT_CLAMP, " -clamp"},
        {MODELIO_MTL_OPT_BLENDU, " -blendu"},
        {MODELIO_MTL_OPT_BLENDV, " -blendv"},
        {MODELIO_MTL_OPT_CC, " -cc"}
    };
    unsigned i;
    if ((o->present & ~MTL_OPTION_KNOWN) ||
        ((o->present & MODELIO_MTL_OPT_BUMP) && kind != MODELIO_MTL_MAP_BUMP)) {
        return MODELIO_MTL_UNSUPPORTED;
    }
    for (i = 0; i < sizeof(numeric) / sizeof(numeric[0]); ++i) {
        if (o->present & numeric[i].bit) {
            unsigned j;
            if (!literal(w, numeric[i].key)) {
                return MODELIO_MTL_LIMIT;
            }
            for (j = 0; j < numeric[i].n; ++j) {
                char value[MODELIO_TEXT_FLOAT_BYTES];
                if (!isfinite(numeric[i].value[j]) ||
                    !modelio_text_format_float(numeric[i].value[j], value)) {
                    return MODELIO_MTL_MALFORMED;
                }
                if (!literal(w, " ") || !literal(w, value)) {
                    return MODELIO_MTL_LIMIT;
                }
            }
        }
    }
    for (i = 0; i < sizeof(boolean) / sizeof(boolean[0]); ++i) {
        if (o->present & boolean[i].bit &&
            (!literal(w, boolean[i].key) ||
            !literal(w, o->switches & boolean[i].bit ? " on" : " off"))) {
            return MODELIO_MTL_LIMIT;
        }
    }
    if (o->present & MODELIO_MTL_OPT_CHANNEL) {
        if (!memchr("rgbmlz", o->channel, 6)) {
            return MODELIO_MTL_MALFORMED;
        }
        if (!literal(w, " -imfchan ") || !append(w, &o->channel, 1)) {
            return MODELIO_MTL_LIMIT;
        }
    }
    if (o->present & MODELIO_MTL_OPT_RESOLUTION) {
        char number[sizeof(unsigned) * 3u + 1u];
        if (!o->resolution || snprintf(number, sizeof(number), "%u", o->resolution) <= 0) {
            return MODELIO_MTL_MALFORMED;
        }
        if (!literal(w, " -texres ") || !literal(w, number)) {
            return MODELIO_MTL_LIMIT;
        }
    }
    return MODELIO_MTL_OK;
}


/* EN: Emit one declaration and its map spans; duplicates retain their order.
 * RU: Вывести одно объявление и карты; дубликаты сохраняют порядок. */
static modelio_mtl_status material(writer *w, const modelio_mtl_library *library,
    const modelio_mtl_material *m)
{
    static const char *const keys[MODELIO_MTL_MAP_COUNT] = {
        "map_Ka", "map_Kd", "map_Ks", "map_Ke", "map_Ns", "map_d", "bump", "disp", "decal"
    };
    modelio_mtl_status status = named(w, library, "newmtl", m->name, 0);
    unsigned i;
    if (status == MODELIO_MTL_OK) {
        status = properties(w, m);
    }
    if (status != MODELIO_MTL_OK) {
        return status;
    }
    for (i = 0; i < MODELIO_MTL_MAP_COUNT; ++i) {
        if (m->maps[i].size) {
            if (!literal(w, keys[i])) {
                return MODELIO_MTL_LIMIT;
            }
            status = map_options(w, &m->map_options[i], i);
            if (status == MODELIO_MTL_OK) {
                status = named(w, library, NULL, m->maps[i], 1);
            }
            if (status != MODELIO_MTL_OK) {
                return status;
            }
        } else if (m->map_options[i].present) {
            return MODELIO_MTL_MALFORMED;
        }
    }
    return MODELIO_MTL_OK;
}


/* EN: Format each material once per pass; header makes even empty output nonzero.
 * RU: Форматировать каждый материал один раз за проход; заголовок и при пустом вводе. */
static modelio_mtl_status library_text(writer *w, const modelio_mtl_library *library)
{
    size_t i;
    if (!literal(w, "# ModelIO MTL\n")) {
        return MODELIO_MTL_LIMIT;
    }
    for (i = 0; i < library->material_count; ++i) {
        modelio_mtl_status status = material(w, library, library->materials + i);
        if (status != MODELIO_MTL_OK) {
            return status;
        }
    }
    return MODELIO_MTL_OK;
}


/* EN/RU: Contract/Договор — modelio/mtl.h. */
modelio_mtl_status modelio_mtl_encode(const modelio_mtl_library *library,
    size_t max_bytes, void **out, size_t *out_size)
{
    writer w;
    modelio_mtl_status status;
    if (!library || !out || !out_size ||
        (library->material_count && !library->materials) ||
        library->material_count > SIZE_MAX / sizeof(*library->materials) ||
        (library->text_size && !library->text)) {
        return MODELIO_MTL_ARGUMENT;
    }
    w.data = NULL;
    w.size = 0;
    w.capacity = max_bytes;
    status = library_text(&w, library);
    if (status != MODELIO_MTL_OK) {
        return status;
    }
    w.capacity = w.size;
    w.data = malloc(w.capacity);
    if (!w.data) {
        return MODELIO_MTL_MEMORY;
    }
    w.size = 0;
    status = library_text(&w, library);
    if (status != MODELIO_MTL_OK || w.size != w.capacity) {
        free(w.data);
        return status == MODELIO_MTL_OK ? MODELIO_MTL_MALFORMED : status;
    }
    *out = w.data;
    *out_size = w.size;
    return MODELIO_MTL_OK;
}
