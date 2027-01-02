/* Copyright (c) 2027 bhgv
 * [GC:] EN: Compare and encode short Dis byte slices without retaining managed addresses.
 * RU: Сравнение и кодирование коротких срезов байтов Dis без сохранения адресов кучи.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "kernel.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "sys_capture.h"
#include "shared_bytes.h"
#include "filebytes_decl.h"
#include "filebytes_table.h"
#include "dirrank/pattern.h"
#include <limits.h>
#include <stddef.h>
#undef qsort /* EN/RU: Use the C library comparator ABI / Соглашение функции сравнения С. */
#include <stdlib.h>
#include <string.h>


/* [GC:] EN: Accept only a live byte slice rooted by the current call frame.
 * Nil represents an empty input. Bound the returned length by capacity.
 * RU: Проверить срез байтов, удерживаемый кадром вызова. Nil означает
 * пустой вход. При превышении capacity вернуть отрицательную длину. */
static int byte_count(const Array *value, int capacity)
{
    if (value == H)
    {
        return 0;
    }
    if (!value || D2H(value)->t != &Tarray || value->len < 0 || value->len > capacity ||
        !value->t || value->t == H || value->t->size != 1 || value->t->np ||
        (value->len && (!value->data || value->data == H)))
    {
        return -1;
    }
    return value->len;
}


/* [GC:] EN: Compare separately captured immutable inputs in frame. A busy
 * range or bad extent returns -1 so the caller can use the Limbo loop.
 * RU: Сравнить независимые снимки неизменяемых входов кадра. Занятый
 * диапазон или неверный размер даёт -1 для перехода к циклу Limbo. */
void Filebytes_equal(void *frame)
{
    F_Filebytes_equal call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Filebytes_equal, ret), sizeof(*call.ret));
    const int left = byte_count(call.left, Filebytes_Block);
    const int right = byte_count(call.right, Filebytes_Block);
    WORD result = -1;
    uchar a[Filebytes_Block];
    uchar b[Filebytes_Block];
    if (left >= 0 && right >= 0)
    {
        if (left != right || !left)
        {
            result = left == right;
        }
        else if (!dvm_runtime_bytes_snapshot(call.left->data, a, left) &&
                 !dvm_runtime_bytes_snapshot(call.right->data, b, right))
        {
            result = memcmp(a, b, left) == 0;
        }
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}


/* EN: Encode count private input bytes to exactly 4 * ceil(count / 3)
 * private output bytes, padding the last group with '='.
 * RU: Кодировать count байт локального входа в 4 * ceil(count / 3)
 * байт локального выхода с дополнением последней группы знаком '='. */
static void encode_block(const uchar *input, int count, uchar *output)
{
    static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; /* Base64 alphabet / Алфавит Base64. */
    for (int i = 0; i < count; i += 3)
    {
        const unsigned int a = input[i];
        const unsigned int b = i + 1 < count ? input[i + 1] : 0;
        const unsigned int c = i + 2 < count ? input[i + 2] : 0;
        *output++ = digits[a >> 2];
        *output++ = digits[((a & 3) << 4) | (b >> 4)];
        *output++ = i + 1 < count ? digits[((b & 15) << 2) | (c >> 6)] : '=';
        *output++ = i + 2 < count ? digits[c & 63] : '=';
    }
}


/* [GC:] EN: Frame owns both mapped slices. Snapshot the source before
 * publishing even on overlap. Return the destination length or -1 on refusal.
 * RU: Кадр удерживает оба среза. Снять копию входа до записи даже при
 * перекрытии. Вернуть размер результата или -1 при отказе. */
void Filebytes_encode64(void *frame)
{
    F_Filebytes_encode64 call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Filebytes_encode64, ret), sizeof(*call.ret));
    uchar input[Filebytes_Block];
    uchar output[Filebytes_Block / 3 * 4];
    const int count = byte_count(call.src, sizeof(input));
    const int capacity = byte_count(call.dst, sizeof(output));
    WORD result = -1;
    if (count >= 0 && capacity == 4 * ((count + 2) / 3))
    {
        if (!count)
        {
            result = 0;
        }
        else if (!dvm_runtime_bytes_snapshot(call.src->data, input, count))
        {
            encode_block(input, count, output);
            if (!dvm_runtime_bytes_publish(output, call.dst->data, capacity))
            {
                result = capacity;
            }
        }
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}


#include "filebytes_match.inc"
#include "filebytes_order.inc"


/* [GC:] EN: The frame roots a read-only input. Snapshot bounded windows,
 * revisiting up to three bytes at a split scalar. Never hold a managed
 * guard while decoding. Return -1 if a window cannot be acquired.
 * RU: Кадр удерживает неизменяемый вход. Читать частные порции с повтором
 * до трёх байт на стыке. Разбирать вне блокировки. При отказе вернуть -1. */
void Filebytes_utf8(void *frame)
{
    F_Filebytes_utf8 call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Filebytes_utf8, ret), sizeof(*call.ret));
    const int size = byte_count(call.src, INT_MAX);
    uchar input[Filebytes_Block];
    WORD result = size < 0 ? -1 : 1;
    for (int first = 0; first < size;)
    {
        const int remaining = size - first;
        const int count = remaining < Filebytes_Block ? remaining : Filebytes_Block;
        if (dvm_runtime_bytes_snapshot(call.src->data + first, input, count))
        {
            result = -1;
            break;
        }
        const int end = count == remaining ? count : count - 3;
        int i = 0;
        while (i < end)
        {
            if (input[i] < 0x80)
            {
                ++i;
            }
            else if (dvm_pattern_scalar(input, count, &i) < 0)
            {
                result = 0;
                break;
            }
        }
        if (!result)
        {
            break;
        }
        first += i;
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}



/* EN: Register the generated table once during single-threaded startup.
 * RU: Зарегистрировать сгенерированную таблицу один раз при запуске ВМ. */
void dvm_filebytes_initialize(void)
{
    builtinmod(Filebytes_PATH, Filebytesmodtab, Filebytesmodlen);
}
