/* Copyright (c) 2026 bhgv
 * EN: Bounded nonallocating JSON syntax validation, no semantic conversion.
 * RU: Ограниченная проверка синтаксиса JSON без выделений и преобразования.
 */
#include "glb_private.h"
#include <string.h>

typedef struct json_reader {
    const unsigned char *data; /* Stable input / Стабильный вход. */
    size_t size;               /* Exact length / Точная длина. */
    size_t pos;                /* Cursor / Позиция. */
} json_reader;


/* EN/RU: Peek r without movement, return -1 at end / Байт r без сдвига, -1 в конце. */
static int peek(const json_reader *r)
{
    return r->pos < r->size ? r->data[r->pos] : -1;
}


/* EN/RU: Consume c from r on match, return Boolean / Прочитать c из r при совпадении, вернуть признак. */
static int take(json_reader *r, int c)
{
    if (peek(r) != c) {
        return 0;
    }
    ++r->pos;
    return 1;
}


/* EN/RU: Advance r over JSON whitespace / Сдвинуть r по пробельным байтам JSON. */
static void space(json_reader *r)
{
    int c;
    while ((c = peek(r)) == ' ' || c == '\t' || c == '\r' || c == '\n') {
        ++r->pos;
    }
}


/* EN/RU: Read four hex digits from r into out on success / Четыре hex-цифры из r в out при успехе. */
static int hex4(json_reader *r, unsigned *out)
{
    unsigned v = 0, i;
    for (i = 0; i < 4; ++i) {
        int c = peek(r);
        unsigned digit;
        if (c >= '0' && c <= '9') {
            digit = (unsigned)(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            digit = (unsigned)(c - 'a' + 10);
        } else if (c >= 'A' && c <= 'F') {
            digit = (unsigned)(c - 'A' + 10);
        } else {
            return 0;
        }
        v = (v << 4) | digit;
        ++r->pos;
    }
    *out = v;
    return 1;
}


/* EN: Advance r over a valid UTF-8 scalar, return Boolean, not its value.
 * RU: Сдвинуть r за скаляром UTF-8, вернуть признак без значения. */
static int utf8(json_reader *r)
{
    int c = peek(r), lo = 0x80, hi = 0xbf;
    unsigned n, i;
    if (c >= 0xc2 && c <= 0xdf) {
        n = 1;
    } else if (c >= 0xe0 && c <= 0xef) {
        n = 2;
        if (c == 0xe0) {
            lo = 0xa0;
        }
        if (c == 0xed) {
            hi = 0x9f;
        }
    } else if (c >= 0xf0 && c <= 0xf4) {
        n = 3;
        if (c == 0xf0) {
            lo = 0x90;
        }
        if (c == 0xf4) {
            hi = 0x8f;
        }
    } else {
        return 0;
    }
    ++r->pos;
    for (i = 0; i < n; ++i) {
        c = peek(r);
        if (c < lo || c > hi) {
            return 0;
        }
        ++r->pos;
        lo = 0x80;
        hi = 0xbf;
    }
    return 1;
}


/* EN/RU: Validate escape at r after backslash; Boolean / Проверить экранирование в r после обратной косой; признак. */
static int escape(json_reader *r)
{
    int c = peek(r);
    unsigned a, b;
    if (c < 0) {
        return 0;
    }
    ++r->pos;
    if (c != 'u') {
        return c == '"' || c == '\\' || c == '/' || c == 'b' ||
            c == 'f' || c == 'n' || c == 'r' || c == 't';
    }
    if (!hex4(r, &a)) {
        return 0;
    }
    if (a >= 0xd800u && a <= 0xdbffu) {
        return take(r, '\\') && take(r, 'u') && hex4(r, &b) &&
            b >= 0xdc00u && b <= 0xdfffu;
    }
    return a < 0xdc00u || a > 0xdfffu;
}


/* EN/RU: Consume quoted string from r, Boolean / Прочитать строку в r, вернуть признак. */
static int string(json_reader *r)
{
    if (!take(r, '"')) {
        return 0;
    }
    while (peek(r) >= 0x20) {
        int c = peek(r);
        if (take(r, '"')) {
            return 1;
        }
        if (take(r, '\\')) {
            if (!escape(r)) {
                return 0;
            }
        } else if (c >= 0x80) {
            if (!utf8(r)) {
                return 0;
            }
        } else {
            ++r->pos;
        }
    }
    return 0;
}


/* EN/RU: Test decimal digit c / Проверить десятичную цифру c. */
static int digit(int c)
{
    return c >= '0' && c <= '9';
}


/* EN/RU: Consume JSON number from r, Boolean / Прочитать число JSON в r, вернуть признак. */
static int number(json_reader *r)
{
    (void)take(r, '-');
    if (!take(r, '0')) {
        if (!digit(peek(r))) {
            return 0;
        }
        do {
            ++r->pos;
        } while (digit(peek(r)));
    }
    if (take(r, '.')) {
        if (!digit(peek(r))) {
            return 0;
        }
        do {
            ++r->pos;
        } while (digit(peek(r)));
    }
    if (take(r, 'e') || take(r, 'E')) {
        if (!take(r, '+')) {
            (void)take(r, '-');
        }
        if (!digit(peek(r))) {
            return 0;
        }
        do {
            ++r->pos;
        } while (digit(peek(r)));
    }
    return 1;
}


/* EN/RU: Consume exact NUL-terminated literal s from r, Boolean / Прочитать литерал s из r, вернуть признак. */
static int literal(json_reader *r, const char *s)
{
    size_t n = strlen(s);
    if (n > r->size - r->pos || memcmp(r->data + r->pos, s, n)) {
        return 0;
    }
    r->pos += n;
    return 1;
}


/* EN/RU: Forward value validator, r cursor and parent depth / Проверка значения, курсор r и глубина родителя. */
static modelio_glb_status value(json_reader *r, unsigned depth);


/* EN: Validate r container at depth (root 1); object selects braces vs brackets, return status.
 * RU: Проверить контейнер r на depth (корень 1); object выбирает объект или массив, вернуть статус. */
static modelio_glb_status container(json_reader *r, unsigned depth, int object)
{
    int close = object ? '}' : ']';
    if (depth > MODELIO_GLB_JSON_DEPTH) {
        return MODELIO_GLB_LIMIT;
    }
    ++r->pos;
    space(r);
    if (take(r, close)) {
        return MODELIO_GLB_OK;
    }
    for (;;) {
        modelio_glb_status status;
        if (object) {
            if (!string(r)) {
                return MODELIO_GLB_MALFORMED;
            }
            space(r);
            if (!take(r, ':')) {
                return MODELIO_GLB_MALFORMED;
            }
            space(r);
        }
        status = value(r, depth);
        if (status != MODELIO_GLB_OK) {
            return status;
        }
        space(r);
        if (take(r, close)) {
            return MODELIO_GLB_OK;
        }
        if (!take(r, ',')) {
            return MODELIO_GLB_MALFORMED;
        }
        space(r);
    }
}


/* EN/RU: Validate value from r at parent depth; status / Проверить значение r на глубине родителя, вернуть статус. */
static modelio_glb_status value(json_reader *r, unsigned depth)
{
    int ok;
    switch (peek(r)) {
    case '{':
        return container(r, depth + 1, 1);
    case '[':
        return container(r, depth + 1, 0);
    case '"':
        ok = string(r);
        break;
    case 't':
        ok = literal(r, "true");
        break;
    case 'f':
        ok = literal(r, "false");
        break;
    case 'n':
        ok = literal(r, "null");
        break;
    default:
        ok = number(r);
        break;
    }
    return ok ? MODELIO_GLB_OK : MODELIO_GLB_MALFORMED;
}


/* EN/RU: Validate data/size as one object and whitespace; status / Проверить data/size как объект, вернуть статус. */
modelio_glb_status modelio_glb_json(const unsigned char *data, size_t size)
{
    json_reader r;
    modelio_glb_status status;
    r.data = data;
    r.size = size;
    r.pos = 0;
    space(&r);
    if (peek(&r) != '{') {
        return MODELIO_GLB_MALFORMED;
    }
    status = container(&r, 1, 1);
    if (status != MODELIO_GLB_OK) {
        return status;
    }
    space(&r);
    return r.pos == r.size ? MODELIO_GLB_OK : MODELIO_GLB_MALFORMED;
}


#include "gltf_embedded.inc"
