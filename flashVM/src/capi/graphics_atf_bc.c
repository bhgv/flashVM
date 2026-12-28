/* Copyright (c) 2026 bhgv
 * EN: Scalar raw BC1 RGB/BC3 straight RGBA block expansion, portable C90.
 * RU: Скалярное разворачивание raw BC1 RGB/BC3 прямой RGBA, C90.
 */
#include "graphics_atf_private.h"


/* EN: Decode little-endian RGB565 with replicated high bits, opaque alpha.
 * RU: Декодировать RGB565 LE с повтором старших битов, непрозрачная альфа. */
static unsigned int endpoint(const unsigned char *p, unsigned char *rgba)
{
    unsigned int value = p[0] | ((unsigned int)p[1] << 8U);
    unsigned int r = (value >> 11U) & 31U;
    unsigned int g = (value >> 5U) & 63U;
    unsigned int b = value & 31U;
    rgba[0] = (unsigned char)((r << 3U) | (r >> 2U));
    rgba[1] = (unsigned char)((g << 2U) | (g >> 4U));
    rgba[2] = (unsigned char)((b << 3U) | (b >> 2U));
    rgba[3] = 255U;
    return value;
}


/* EN: Build four color entries. BC1 RGB uses opaque black as fourth in
 * three-color mode; BC3 always uses four-color interpolation.
 * RU: Построить четыре цвета. BC1 RGB: непрозрачный чёрный в трёхцветном
 * режиме; BC3 всегда интерполирует четыре цвета. */
static void colors(const unsigned char *p, int bc3, unsigned char table[4][4])
{
    unsigned int c0 = endpoint(p, table[0]);
    unsigned int c1 = endpoint(p + 2U, table[1]);
    unsigned int lane;
    for (lane = 0; lane < 3U; ++lane)
    {
        unsigned int a = table[0][lane];
        unsigned int b = table[1][lane];
        if (bc3 || c0 > c1)
        {
            table[2][lane] = (unsigned char)((2U * a + b) / 3U);
            table[3][lane] = (unsigned char)((a + 2U * b) / 3U);
        }
        else
        {
            table[2][lane] = (unsigned char)((a + b) / 2U);
            table[3][lane] = 0;
        }
    }
    table[2][3] = table[3][3] = 255U;
}


/* EN: Build the BC3 alpha table from two endpoints and the two wire modes.
 * RU: Построить таблицу альфы BC3 по двум endpoints и двум режимам. */
static void alphas(const unsigned char *p, unsigned char *table)
{
    unsigned int i;
    table[0] = p[0];
    table[1] = p[1];
    if (table[0] > table[1])
    {
        for (i = 1; i < 7U; ++i)
        {
            table[i + 1U] = (unsigned char)(((7U - i) * table[0] + i * table[1]) / 7U);
        }
    }
    else
    {
        for (i = 1; i < 5U; ++i)
        {
            table[i + 1U] = (unsigned char)(((5U - i) * table[0] + i * table[1]) / 5U);
        }
        table[6] = 0;
        table[7] = 255U;
    }
}


/* EN: Extract one 3-bit BC3 alpha index from its six little-endian bytes
 * without requiring a 64-bit C type; never read beyond the six bytes.
 * RU: Извлечь индекс альфы BC3 из шести байтов LE без 64-битного типа C;
 * чтение строго внутри шести байтов. */
static unsigned int alpha_index(const unsigned char *p, unsigned int texel)
{
    unsigned int bit = texel * 3U;
    unsigned int offset = bit / 8U;
    unsigned int shift = bit % 8U;
    unsigned int value = p[offset];
    if (shift > 5U)
    {
        value |= (unsigned int)p[offset + 1U] << 8U;
    }
    return (value >> shift) & 7U;
}


/* EN: Expand one block into the clipped destination rectangle, top row
 * first. Coordinates are within a validated logical mip.
 * RU: Развернуть блок в обрезанный прямоугольник, верхняя строка первой;
 * координаты внутри проверенного mip. */
static void block(const FvmAtfLevel *level, unsigned int bx, unsigned int by,
    const unsigned char *p, int bc3, unsigned char *rgba)
{
    unsigned char color[4][4];
    unsigned char alpha[8];
    const unsigned char *cp = bc3 ? p + ATF_BC1_BYTES : p;
    unsigned int y;
    colors(cp, bc3, color);
    if (bc3)
    {
        alphas(p, alpha);
    }
    for (y = 0; y < ATF_BLOCK_SIDE && by + y < level->height; ++y)
    {
        unsigned int x;
        for (x = 0; x < ATF_BLOCK_SIDE && bx + x < level->width; ++x)
        {
            unsigned int index = (cp[4U + y] >> (2U * x)) & 3U;
            unsigned char *out = rgba + ((size_t)(by + y) * level->width + bx + x) * ATF_RGBA_BYTES;
            out[0] = color[index][0];
            out[1] = color[index][1];
            out[2] = color[index][2];
            out[3] = bc3 ? alpha[alpha_index(p + 2U, y * ATF_BLOCK_SIDE + x)] : 255U;
        }
    }
}


/* EN/RU: Contract/Договор — graphics_atf_private.h. */
void fvm_atf_decode_level(const FvmAtfLevel *level, FVM_GraphicsAtfFormat format,
    unsigned char *rgba)
{
    int bc3 = format == FVM_GRAPHICS_ATF_RAW_DXT5;
    const unsigned char *data = level->data;
    unsigned int y;
    for (y = 0; y < level->height; y += ATF_BLOCK_SIDE)
    {
        unsigned int x;
        for (x = 0; x < level->width; x += ATF_BLOCK_SIDE)
        {
            block(level, x, y, data, bc3, rgba);
            data += bc3 ? ATF_BC3_BYTES : ATF_BC1_BYTES;
        }
    }
}
