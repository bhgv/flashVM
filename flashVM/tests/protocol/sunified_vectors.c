/* Copyright (c) 2026 bhgv
 * EN: Check the published wire examples, CRC switches and failure atomicity.
 * RU: Проверка опубликованных байтов, смены ширины CRC и атомарности отказа.
 */
#include "flashvm/sorder.h"
#include "flashvm/sunified.h"
#include <stdio.h>
#include <string.h>


/* EN: Write a zero body at a boundary and compare its independently calculated prefix.
 * RU: Записать нулевое тело на границе и сверить независимо рассчитанный префикс. */
static int boundary(size_t body_size, size_t length, unsigned width, const char *gold, size_t gold_size)
{
    unsigned char body[4093] = {0};
    unsigned char wire[4093 + FVM_SUNIFIED_OVERHEAD];
    FVM_SUnified view;
    size_t required = 0, used = 0;
    if (fvm_sunified_write(1UL, body, body_size, NULL, 0, &required) != FVM_S_OK ||
        fvm_sunified_write(1UL, body, body_size, wire, required, &used) != FVM_S_OK ||
        required != used || memcmp(gold, wire, gold_size) ||
        fvm_sunified_read(wire, used, length, &view) != FVM_S_OK || view.size != used ||
        view.length != length || view.crc_width != width || view.tag != 1UL ||
        view.body_size != body_size || memcmp(view.body, body, body_size))
    {
        return 0;
    }
    for (size_t split = 0; split < used; ++split)
    {
        if (fvm_sunified_read(wire, split, length, &view) != FVM_S_MORE || view.size != used)
        {
            return 0;
        }
    }
    wire[used - 1] ^= 1;
    return fvm_sunified_read(wire, used, length - 1, &view) == FVM_S_LIMIT &&
        fvm_sunified_read(wire, used, length, &view) == FVM_S_CHECKSUM && view.size == used;
}


/* EN: Reject a correctly checksummed length prefix whose L has no canonical record width.
 * RU: Отклонить префикс с верным CRC5, если для L нет канонической ширины CRC. */
static int gap(unsigned long length)
{
    FVM_SOrdinal ordinal = {0, length};
    unsigned char wire[FVM_SORDER_PREFIX_MAX];
    size_t used;
    FVM_SUnified view;
    return fvm_sordinal_write(&ordinal, wire, sizeof(wire), &used) == FVM_S_OK &&
        fvm_sunified_read(wire, used, 65536U, &view) == FVM_S_INVALID;
}


/* EN: Verify nested records are independently readable and output remains atomic on short buffers.
 * RU: Проверить независимый разбор вложений и неизменность выхода при нехватке буфера. */
static int nested(void)
{
    static const unsigned char gold[] = {0x88, 0x0c, 0x0b, 0x83, 0xe0, 0x04, 0x2b,
        0x81, 0x4f, 0x4b, 0x10, 0x02, 0x27, 0x82};
    unsigned char wire[sizeof(gold)];
    size_t used = 0;
    FVM_SUnified outer, first, last;
    memset(wire, 0xff, sizeof(wire));
    return fvm_sunified_write(3UL, gold + 4, sizeof(gold) - 4, wire, sizeof(wire) - 1, &used) == FVM_S_LIMIT &&
        !used && wire[0] == 0xff && wire[sizeof(wire) - 1] == 0xff &&
        fvm_sunified_write(3UL, gold + 4, sizeof(gold) - 4, wire, sizeof(wire), &used) == FVM_S_OK &&
        used == sizeof(gold) && !memcmp(wire, gold, used) &&
        fvm_sunified_read(wire, used, used, &outer) == FVM_S_OK && outer.size == sizeof(gold) &&
        fvm_sunified_read(outer.body, outer.body_size, used, &first) == FVM_S_OK &&
        first.tag == 1 && first.body_size == 2 && !memcmp(first.body, "OK", 2) &&
        fvm_sunified_read(outer.body + first.size, outer.body_size - first.size, used, &last) == FVM_S_OK &&
        last.tag == 2 && last.body_size == 0 && first.size + last.size == outer.body_size;
}


/* EN: Run all independent wire-vector cases and fail on any mismatch.
 * RU: Запустить все независимые векторы; вернуть ошибку при расхождении. */
int main(void)
{
    if (!boundary(29, 31, 1, "\x20\x1f\xb6\x81", 4) ||
        !boundary(30, 33, 2, "\xe0\x21\x62\xa2\x81", 5) ||
        !boundary(4092, 4095, 2, "\xf1\x0f\xff\x53\x35\x81", 6) ||
        !boundary(4093, 4098, 4, "\xb1\x10\x02\x22\x4e\x24\x42\x81", 8) ||
        !gap(32UL) || !gap(4096UL) || !gap(4097UL) || !nested())
    {
        fputs("unified S-record vector mismatch\n", stderr);
        return 1;
    }
    return 0;
}
