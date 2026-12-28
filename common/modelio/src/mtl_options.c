/* Copyright (c) 2026 bhgv
 * EN: Parse leading classic map options; never open or normalize the path.
 * RU: Разобрать классические опции карты; не открывать и не менять путь.
 */
#include "mtl_options.h"
#include "text_decimal.h"
#include <limits.h>
#include <string.h>


typedef struct option_span {
    const unsigned char *data; /* Borrowed text / Заимствованный текст. */
    size_t size;               /* Remaining bytes / Оставшиеся байты. */
} option_span;


/* EN: Consume one field and following spaces in line; return borrowed token.
 * RU: Прочитать поле и следующие пробелы из line; вернуть диапазон поля. */
static option_span next(option_span *line)
{
    option_span t = {line->data, 0};
    while (t.size < line->size && line->data[t.size] != ' ' && line->data[t.size] != '\t') {
        ++t.size;
    }
    line->data += t.size;
    line->size -= t.size;
    while (line->size && (*line->data == ' ' || *line->data == '\t')) {
        ++line->data;
        --line->size;
    }
    return t;
}


/* EN: Exact comparison of t to a static key/string.
 * RU: Точное сравнение токена t с ключом/строкой. */
static int equal(option_span t, const char *key)
{
    return t.size == strlen(key) && memcmp(t.data, key, t.size) == 0;
}


/* EN: Consume 1..n or exactly n floats into values, using fill for missing
 * optional components. On failure caller rejects the entire statement.
 * RU: Прочитать от 1 до n или ровно n чисел в values; пропуски заполнить fill.
 * При ошибке вызывающий отклоняет всю строку. */
static int floats(option_span *line, float *values, unsigned n, int optional, float fill)
{
    unsigned i;
    for (i = 0; i < n; ++i) {
        option_span probe = *line;
        option_span t = next(&probe);
        if (!modelio_text_parse_float(t.data, t.size, values + i)) {
            if (!i || !optional) {
                return 0;
            }
            for (; i < n; ++i) {
                values[i] = fill;
            }
            return 1;
        }
        *line = probe;
    }
    return 1;
}


/* EN: Parse a positive unsigned decimal token t, rejecting overflow.
 * RU: Прочитать положительное целое t без переполнения. */
static int positive_uint(option_span t, unsigned *out)
{
    size_t i;
    unsigned value = 0;
    for (i = 0; i < t.size; ++i) {
        unsigned digit = (unsigned)t.data[i] - '0';
        if (digit > 9u || value > (UINT_MAX - digit) / 10u) {
            return 0;
        }
        value = value * 10u + digit;
    }
    if (!value) {
        return 0;
    }
    *out = value;
    return 1;
}


/* EN: Parse one recognized key bit into opts using remaining line and map
 * kind. Repetition and invalid values are malformed; excluded keys unsupported.
 * RU: Разобрать известный флаг bit из остатка line для вида карты kind.
 * Повтор и неверные значения ошибочны, исключённые опции не поддерживаются. */
static modelio_mtl_status option(option_span *line, unsigned bit, unsigned kind,
    modelio_mtl_map_options *opts)
{
    option_span t;
    int ok;
    if (opts->present & bit) {
        return MODELIO_MTL_MALFORMED;
    }
    if (bit == MODELIO_MTL_OPT_OFFSET) {
        ok = floats(line, opts->offset, 3, 1, 0.0f);
    } else if (bit == MODELIO_MTL_OPT_SCALE) {
        ok = floats(line, opts->scale, 3, 1, 1.0f);
    } else if (bit == MODELIO_MTL_OPT_TURBULENCE) {
        ok = floats(line, opts->turbulence, 3, 1, 0.0f);
    } else if (bit == MODELIO_MTL_OPT_MM) {
        ok = floats(line, opts->base_gain, 2, 0, 0.0f);
    } else if (bit == MODELIO_MTL_OPT_BUMP) {
        if (kind != MODELIO_MTL_MAP_BUMP) {
            return MODELIO_MTL_UNSUPPORTED;
        }
        ok = floats(line, &opts->bump_multiplier, 1, 0, 0.0f);
    } else {
        t = next(line);
        if (bit == MODELIO_MTL_OPT_RESOLUTION) {
            ok = positive_uint(t, &opts->resolution);
        } else if (bit == MODELIO_MTL_OPT_CHANNEL) {
            ok = t.size == 1 && memchr("rgbmlz", t.data[0], 6) != NULL;
            if (ok) {
                opts->channel = (char)t.data[0];
            }
        } else {
            ok = equal(t, "on") || equal(t, "off");
            if (equal(t, "on")) {
                opts->switches |= bit;
            }
        }
    }
    if (!ok) {
        return MODELIO_MTL_MALFORMED;
    }
    opts->present |= bit;
    return MODELIO_MTL_OK;
}


/* EN/RU: Private contract / Внутренний договор — mtl_options.h. */
modelio_mtl_status modelio_mtl_parse_options(const unsigned char **data,
    size_t *size, unsigned kind, modelio_mtl_map_options *opts)
{
    static const struct {
        const char *key; /* Text key / Ключ. */
        unsigned bit;   /* Presence flag / Флаг. */
    } keys[] = {
        {"-o", MODELIO_MTL_OPT_OFFSET}, {"-s", MODELIO_MTL_OPT_SCALE},
        {"-t", MODELIO_MTL_OPT_TURBULENCE}, {"-mm", MODELIO_MTL_OPT_MM},
        {"-bm", MODELIO_MTL_OPT_BUMP}, {"-clamp", MODELIO_MTL_OPT_CLAMP},
        {"-blendu", MODELIO_MTL_OPT_BLENDU}, {"-blendv", MODELIO_MTL_OPT_BLENDV},
        {"-imfchan", MODELIO_MTL_OPT_CHANNEL}, {"-texres", MODELIO_MTL_OPT_RESOLUTION},
        {"-cc", MODELIO_MTL_OPT_CC}
    };
    option_span line = {*data, *size};
    while (line.size && line.data[0] == '-') {
        unsigned i;
        option_span t = next(&line);
        modelio_mtl_status status;
        for (i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
            if (equal(t, keys[i].key)) {
                break;
            }
        }
        if (i == sizeof(keys) / sizeof(keys[0])) {
            return MODELIO_MTL_UNSUPPORTED;
        }
        status = option(&line, keys[i].bit, kind, opts);
        if (status != MODELIO_MTL_OK) {
            return status;
        }
    }
    if (!line.size) {
        return MODELIO_MTL_MALFORMED;
    }
    *data = line.data;
    *size = line.size;
    return MODELIO_MTL_OK;
}
