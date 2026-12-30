/* Copyright (c) 2026 bhgv
 * EN: DVI1 strict atomic wire codec. No platform event layouts cross the wire.
 * RU: Строгий атомарный кодек DVI1; нативные структуры не передаются.
 */
#include "styxrpc/input_stream.h"
#include "flashvm/utf8.h"
#include <string.h>


/* EN: Verify exact event semantics and canonical unused fields.
 * RU: Проверить точную семантику события и нулевые неиспользуемые поля. */
static int valid(const StyxRpcInputEvent *e)
{
    size_t i;
    if (!e || e->length > STYXRPC_INPUT_TEXT_BYTES)
    {
        return 0;
    }
    for (i = e->length; i < STYXRPC_INPUT_TEXT_BYTES; ++i)
    {
        if (e->text[i])
        {
            return 0;
        }
    }
    if (e->kind == STYXRPC_INPUT_TEXT)
    {
        return e->length && !e->phase && !e->flags && !e->code && !e->x && !e->y &&
            !e->value && !e->size_x && !e->size_y && !memchr(e->text, 0, e->length) &&
            fvm_utf8_validate((const char *)e->text, e->length, NULL) == FVM_UTF8_OK;
    }
    if (e->length || (e->kind != STYXRPC_INPUT_TOUCH && (e->size_x || e->size_y)))
    {
        return 0;
    }
    switch (e->kind)
    {
    case STYXRPC_INPUT_KEY:
        return e->phase <= 1 && e->code >= 1 && e->code <= 255 && e->value >= 0 &&
            e->value <= 127 && !(e->flags & ~(STYXRPC_INPUT_CAPS | STYXRPC_INPUT_NUM));
    case STYXRPC_INPUT_POINTER:
        return !e->flags && !e->value && e->phase >= 1 && e->phase <= 3 &&
            ((e->code == STYXRPC_INPUT_PRIMARY) ||
             (e->code == STYXRPC_INPUT_MIDDLE && e->phase >= 2) ||
             (e->code == STYXRPC_INPUT_SECONDARY && e->phase == 3));
    case STYXRPC_INPUT_WHEEL:
        return !e->phase && !e->flags && !e->code && e->value;
    case STYXRPC_INPUT_RESET:
        return !e->phase && !e->flags && !e->code && !e->x && !e->y && !e->value;
    case STYXRPC_INPUT_TOUCH:
        return e->phase >= 1 && e->phase <= 4 && e->flags <= STYXRPC_INPUT_PRIMARY &&
            e->code <= INT32_MAX && e->value >= STYXRPC_INPUT_PRESSURE_UNKNOWN &&
            e->value <= STYXRPC_INPUT_PRESSURE_MAX && e->size_x <= INT32_MAX && e->size_y <= INT32_MAX;
    default:
        return 0;
    }
}


/* EN: Store unsigned value as four little-endian bytes.
 * RU: Записать беззнаковое значение четырьмя little-endian байтами. */
static void put(unsigned char *p, uint32_t value)
{
    unsigned i;
    for (i = 0; i < 4; ++i)
    {
        p[i] = (unsigned char)(value >> (8U * i));
    }
}


/* EN: Load four little-endian bytes, host-order unsigned.
 * RU: Прочитать четыре little-endian байта в беззнаковое значение. */
static uint32_t get(const unsigned char *p)
{
    uint32_t value = 0;
    unsigned i;
    for (i = 0; i < 4; ++i)
    {
        value |= (uint32_t)p[i] << (8U * i);
    }
    return value;
}


/* EN: Decode two's complement without an implementation-defined unsigned cast.
 * RU: Декодировать дополнительный код без неопределённого преобразования. */
static int32_t signed_get(const unsigned char *p)
{
    uint32_t n = get(p);
    return n <= INT32_MAX ? (int32_t)n : -1 - (int32_t)(UINT32_MAX - n);
}


/* EN/RU: Contract in input_stream.h. / Контракт в input_stream.h. */
int styxrpc_input_encode(const StyxRpcInputEvent *e, void *bytes, size_t size)
{
    unsigned char b[STYXRPC_INPUT_BYTES];
    if (!bytes || size != sizeof(b) || !valid(e))
    {
        return 0;
    }
    memcpy(b, "DVI1", 4);
    b[4] = (unsigned char)e->kind;
    b[5] = (unsigned char)e->phase;
    b[6] = (unsigned char)e->flags;
    b[7] = (unsigned char)e->length;
    put(b + 8, e->code);
    put(b + 12, (uint32_t)e->x);
    put(b + 16, (uint32_t)e->y);
    put(b + 20, (uint32_t)e->value);
    put(b + 24, e->size_x);
    put(b + 28, e->size_y);
    memcpy(b + 32, e->text, sizeof(e->text));
    memcpy(bytes, b, sizeof(b));
    return 1;
}


/* EN/RU: Contract in input_stream.h. / Контракт в input_stream.h. */
int styxrpc_input_decode(const void *bytes, size_t size, StyxRpcInputEvent *event)
{
    const unsigned char *b = bytes;
    StyxRpcInputEvent e;
    if (!b || !event || size != STYXRPC_INPUT_BYTES || memcmp(b, "DVI1", 4))
    {
        return 0;
    }
    memset(&e, 0, sizeof(e));
    e.kind = b[4];
    e.phase = b[5];
    e.flags = b[6];
    e.length = b[7];
    e.code = get(b + 8);
    e.x = signed_get(b + 12);
    e.y = signed_get(b + 16);
    e.value = signed_get(b + 20);
    e.size_x = get(b + 24);
    e.size_y = get(b + 28);
    memcpy(e.text, b + 32, sizeof(e.text));
    if (!valid(&e))
    {
        return 0;
    }
    *event = e;
    return 1;
}
