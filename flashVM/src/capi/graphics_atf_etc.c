/* Copyright (c) 2026 bhgv
 * EN: ETC1 RGB and dual-plane alpha block expansion for legacy ATF, independent of CPU endian.
 * RU: Распаковка блоков ETC1 RGB и двухплоскостной альфы старого ATF независимо от endian CPU.
 */
#include "graphics_atf_private.h"

#define ETC1_DIFF_BIT 2U /* Differential mode in header byte / Режим. */
#define ETC1_FLIP_BIT 1U /* Top/bottom vs. left/right / Верх-низ или лево-право. */
#define ETC1_DELTA_MASK 7U /* Signed three-bit delta / Знаковая дельта. */
#define ETC1_DELTA_SIGN 4U /* Sign of delta / Знак дельты. */
#define ETC1_DELTA_RANGE 8 /* Modulus of three-bit delta / Модуль дельты. */
#define ETC1_BASE_MAX 31 /* Largest five-bit endpoint / Верхняя граница. */
#define ETC1_TABLE_MASK 7U /* Three-bit table index / Индекс таблицы. */
#define ETC1_BYTES 8U /* Encoded ETC1 block / Байтов в блоке. */
#define ETC1_RGB_COMPONENTS 3U /* R/G/B base channels / Каналы RGB. */
#define ETC1_SUBBLOCK_SIDE 2U /* Split coordinate / Координата разбиения. */
#define ETC1_OPAQUE_ALPHA 255U /* RGB-only texture / Непрозрачная альфа. */

/* EN: Positive small/large modifiers from Khronos Data Format ch. 21.
 * RU: Положительные малые/большие модификаторы Khronos, глава 21. */
static const int modifiers[8][2] = {
    {2,8},{5,17},{9,29},{13,42},{18,60},{24,80},{33,106},{47,183}
};


/* EN: Expand the two RGB endpoints of a readable 8-byte block into
 * base[2][3]. Reject ETC2 mode escape bit patterns (invalid ETC1 deltas).
 * RU: Развернуть две RGB-тройки доступного восьмибайтового блока в base.
 * Отклонить переходы ETC2 (недопустимые дельты ETC1). */
static FVM_Result endpoints(const unsigned char *p, int base[2][3])
{
    unsigned int c;
    for (c = 0; c < ETC1_RGB_COMPONENTS; ++c)
    {
        if (p[3] & ETC1_DIFF_BIT)
        {
            const int a = p[c] >> 3U;
            const int code = p[c] & ETC1_DELTA_MASK;
            const int b = a + (code & ETC1_DELTA_SIGN ? code - ETC1_DELTA_RANGE : code);
            if (b < 0 || b > ETC1_BASE_MAX)
            {
                return FVM_INVALID_ARGUMENT;
            }
            base[0][c] = (a << 3U) | (a >> 2U);
            base[1][c] = (b << 3U) | (b >> 2U);
        }
        else
        {
            const int a = p[c] >> 4U;
            const int b = p[c] & 15U;
            base[0][c] = a * 17;
            base[1][c] = b * 17;
        }
    }
    return FVM_OK;
}


/* EN: Read selector bit k (column-major x*4+y) from two big-endian planes.
 * Resolve size and sign through the selected subblock intensity table.
 * RU: Прочитать бит k (по столбцам x*4+y) из двух BE-плоскостей.
 * Выбрать величину и знак из таблицы подблока. */
static int adjustment(const unsigned char *p, unsigned int table, unsigned int k)
{
    const unsigned int small_big = (p[7U - k / 8U] >> (k % 8U)) & 1U;
    const unsigned int negative = (p[5U - k / 8U] >> (k % 8U)) & 1U;
    const int magnitude = modifiers[table][small_big];
    return negative ? -magnitude : magnitude;
}


/* EN: Clamp one signed expanded color component to normalized byte range.
 * RU: Ограничить знаковую компоненту цветовым диапазоном байта. */
static unsigned char clamp_color(int value)
{
    if (value < 0)
    {
        return 0;
    }
    if (value > 255)
    {
        return 255U;
    }
    return (unsigned char)value;
}


/* EN: Decode one readable RGB block p and optional separate alpha block a
 * at bx/by into level's clipped mip, row-major output rgba. Validate both
 * blocks (all endpoint channels) before writing any pixels in this block.
 * RU: Декодировать доступный RGB-блок p и необязательный блок альфы a
 * в позиции bx/by в обрезанный mip level, вывод rgba по строкам. Проверить
 * оба блока (все компоненты цветов) до записи пикселей блока. */
FVM_Result fvm_atf_decode_etc1_block(const FvmAtfLevel *level, unsigned int bx, unsigned int by,
    const unsigned char *p, const unsigned char *a, unsigned char *rgba)
{
    int base[2][3];
    int alpha_base[2][3];
    unsigned int tables[2];
    unsigned int alpha_tables[2];
    unsigned int x, y;
    const FVM_Result result = endpoints(p, base);
    if (result != FVM_OK)
    {
        return result;
    }
    if (a)
    {
        const FVM_Result alpha_result = endpoints(a, alpha_base);
        if (alpha_result != FVM_OK)
        {
            return alpha_result;
        }
        alpha_tables[0] = a[3] >> 5U;
        alpha_tables[1] = (a[3] >> 2U) & ETC1_TABLE_MASK;
    }
    tables[0] = p[3] >> 5U;
    tables[1] = (p[3] >> 2U) & ETC1_TABLE_MASK;
    for (y = 0; y < ATF_BLOCK_SIDE && by + y < level->height; ++y)
    {
        for (x = 0; x < ATF_BLOCK_SIDE && bx + x < level->width; ++x)
        {
            const unsigned int sub = (p[3] & ETC1_FLIP_BIT ? y : x) / ETC1_SUBBLOCK_SIDE;
            const unsigned int k = x * ATF_BLOCK_SIDE + y;
            const int delta = adjustment(p, tables[sub], k);
            unsigned char *out = rgba + ((size_t)(by + y) * level->width + bx + x) * ATF_RGBA_BYTES;
            unsigned int c;
            for (c = 0; c < ETC1_RGB_COMPONENTS; ++c)
            {
                out[c] = clamp_color(base[sub][c] + delta);
            }
            if (a)
            {
                const unsigned int alpha_sub = (a[3] & ETC1_FLIP_BIT ? y : x) / ETC1_SUBBLOCK_SIDE;
                out[3] = clamp_color(alpha_base[alpha_sub][0] + adjustment(a, alpha_tables[alpha_sub], k));
            }
            else
            {
                out[3] = ETC1_OPAQUE_ALPHA;
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract/Договор — graphics_atf_private.h. */
FVM_Result fvm_atf_decode_etc1(const FvmAtfLevel *level,
    FVM_GraphicsAtfFormat format, unsigned char *rgba)
{
    const unsigned char *p = level->etc;
    const unsigned char *a = NULL;
    unsigned int y;
    if (format == FVM_GRAPHICS_ATF_RAW_DXT5)
    {
        /* EN: Plane size is exact from the validated mip dimensions; never
         * interleave color/alpha blocks or split the output allocation.
         * RU: Размер плоскости точен по проверенным размерам mip; блоки
         * цвета и альфы не чередуются, выход не разделяется. */
        const size_t bx = (level->width + ATF_BLOCK_SIDE - 1U) / ATF_BLOCK_SIDE;
        const size_t by = (level->height + ATF_BLOCK_SIDE - 1U) / ATF_BLOCK_SIDE;
        a = p + bx * by * ETC1_BYTES;
    }
    for (y = 0; y < level->height; y += ATF_BLOCK_SIDE)
    {
        unsigned int x;
        for (x = 0; x < level->width; x += ATF_BLOCK_SIDE)
        {
            const FVM_Result result = fvm_atf_decode_etc1_block(level, x, y, p, a, rgba);
            if (result != FVM_OK)
            {
                return result;
            }
            p += ETC1_BYTES;
            if (a)
            {
                a += ETC1_BYTES;
            }
        }
    }
    return FVM_OK;
}
