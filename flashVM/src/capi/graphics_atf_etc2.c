/* Copyright (c) 2026 bhgv
 * EN: ETC2 T/H/planar color modes and EAC eight-bit alpha; no full-image scratch.
 * RU: Цветовые режимы ETC2 T/H/planar и восьмибитная альфа EAC без временного изображения.
 */
#include "graphics_atf_private.h"

#define ETC2_DIFF_BIT 2U /* Differential/mode escape bit / Бит режима. */
#define ETC2_DELTA_MASK 7U /* Three-bit delta / Дельта. */
#define ETC2_DELTA_SIGN 4U /* Delta sign / Знак. */
#define ETC2_MAX_BASE 31 /* Largest five-bit endpoint / Верхняя граница. */
#define ETC2_COLOR_BYTES 8U /* Encoded color block / Цветовой блок. */
#define ETC2_ALPHA_BYTES 8U /* EAC alpha block / Блок альфы. */
#define ETC2_RGB_CHANNELS 3U /* R/G/B / RGB. */
#define ETC2_MAX_BYTE 255 /* Maximum channel / Максимум канала. */

/* EN: Distance codes and alpha modifiers from Khronos Data Format ch. 22.
 * RU: Коды расстояний и модификаторы альфы из Khronos Data Format, гл. 22. */
static const int distances[8] = {3,6,11,16,23,32,41,64};
static const int alpha_table[16][8] = {
    {-3,-6,-9,-15,2,5,8,14}, {-3,-7,-10,-13,2,6,9,12},
    {-2,-5,-8,-13,1,4,7,12}, {-2,-4,-6,-13,1,3,5,12},
    {-3,-6,-8,-12,2,5,7,11}, {-3,-7,-9,-11,2,6,8,10},
    {-4,-7,-8,-11,3,6,7,10}, {-3,-5,-8,-11,2,4,7,10},
    {-2,-6,-8,-10,1,5,7,9},  {-2,-5,-8,-10,1,4,7,9},
    {-2,-4,-8,-10,1,3,7,9},  {-2,-5,-7,-10,1,4,6,9},
    {-3,-4,-7,-10,2,3,6,9},  {-1,-2,-3,-10,0,1,2,9},
    {-4,-6,-8,-9,3,5,7,8},   {-3,-5,-7,-9,2,4,6,8}
};


/* EN: Expanded RGB components in natural channel order / Компоненты RGB. */
typedef struct Color
{
    int rgb[ETC2_RGB_CHANNELS]; /* Signed for arithmetic / Знаковые для вычислений. */
} Color;


/* EN: Return one byte, saturating signed color arithmetic.
 * RU: Вернуть байт с насыщением знаковой арифметики. */
static unsigned char clamp(int v)
{
    if (v < 0)
    {
        return 0;
    }
    return v > ETC2_MAX_BYTE ? ETC2_MAX_BYTE : (unsigned char)v;
}


/* EN: Construct expanded RGB444 endpoint from validated nibbles.
 * RU: Создать развёрнутый RGB444 из проверенных тетрад. */
static Color rgb4(unsigned int r, unsigned int g, unsigned int b)
{
    Color c;
    c.rgb[0] = (int)r * 17;
    c.rgb[1] = (int)g * 17;
    c.rgb[2] = (int)b * 17;
    return c;
}


/* EN: Construct expanded RGB676 endpoint by bit replication.
 * RU: Создать развёрнутый RGB676 повтором старших битов. */
static Color rgb676(unsigned int r, unsigned int g, unsigned int b)
{
    Color c;
    c.rgb[0] = (int)((r << 2U) | (r >> 4U));
    c.rgb[1] = (int)((g << 1U) | (g >> 6U));
    c.rgb[2] = (int)((b << 2U) | (b >> 4U));
    return c;
}


/* EN: Return true when a differential endpoint encoded by byte v escapes
 * the ETC1 range. Red, green, then blue escape indicate T, H, planar.
 * RU: Истина, если дифференциальный цвет v выходит из ETC1.
 * Выход красного, зелёного, синего означает T, H, planar. */
static int escape(unsigned int v)
{
    const int d = (int)(v & ETC2_DELTA_MASK);
    const int second = (int)(v >> 3U) + (d & ETC2_DELTA_SIGN ? d - 8 : d);
    return second < 0 || second > ETC2_MAX_BASE;
}


/* EN: Fill output RGB with a single endpoint plus signed distance;
 * out points at writable packed RGBA8. Preserve alpha.
 * RU: Заполнить RGB цветом с прибавлением знакового расстояния;
 * out — доступный RGBA8. Альфа сохраняется. */
static void paint(unsigned char *out, const Color *c, int d)
{
    unsigned int i;
    for (i = 0; i < ETC2_RGB_CHANNELS; ++i)
    {
        out[i] = clamp(c->rgb[i] + d);
    }
}


/* EN: Decode the T/H palette of eight readable bytes p; h selects H.
 * Output contains four saturated paint colors.
 * RU: Декодировать палитру T/H восьми доступных байтов p; h выбирает H.
 * Выход — четыре цвета с насыщением. */
static void palette(const unsigned char *p, int h, unsigned char colors[4][4])
{
    Color a, b;
    unsigned int index;
    int d;
    if (h)
    {
        unsigned int va, vb;
        a = rgb4((p[0] >> 3U) & 15U, ((p[0] & 7U) << 1U) | ((p[1] >> 4U) & 1U),
            (p[1] & 8U) | ((p[1] & 3U) << 1U) | (p[2] >> 7U));
        b = rgb4((p[2] >> 3U) & 15U, ((p[2] & 7U) << 1U) | (p[3] >> 7U),
            (p[3] >> 3U) & 15U);
        /* EN: RGB lexicographic value determines the last distance bit.
         * RU: Лексикографическое RGB определяет младший бит расстояния. */
        va = ((unsigned int)a.rgb[0] << 16U) |
            ((unsigned int)a.rgb[1] << 8U) | (unsigned int)a.rgb[2];
        vb = ((unsigned int)b.rgb[0] << 16U) |
            ((unsigned int)b.rgb[1] << 8U) | (unsigned int)b.rgb[2];
        index = (p[3] & 4U) | ((p[3] & 1U) << 1U) | (va >= vb ? 1U : 0U);
        d = distances[index];
        paint(colors[0], &a, d);
        paint(colors[1], &a, -d);
        paint(colors[2], &b, d);
        paint(colors[3], &b, -d);
    }
    else
    {
        a = rgb4(((p[0] & 24U) >> 1U) | (p[0] & 3U), p[1] >> 4U, p[1] & 15U);
        b = rgb4(p[2] >> 4U, p[2] & 15U, p[3] >> 4U);
        index = ((p[3] & 12U) >> 1U) | (p[3] & 1U);
        d = distances[index];
        paint(colors[0], &a, 0);
        paint(colors[1], &b, d);
        paint(colors[2], &b, 0);
        paint(colors[3], &b, -d);
    }
}


/* EN: Read RGB676 O, H, V endpoints in planar mode from p (8 bytes).
 * RU: Прочитать RGB676 точки O, H, V режима planar из p (8 байтов). */
static void plane(const unsigned char *p, Color c[3])
{
    c[0] = rgb676((p[0] >> 1U) & 63U, ((p[0] & 1U) << 6U) | ((p[1] >> 1U) & 63U),
        ((p[1] & 1U) << 5U) | (p[2] & 24U) | ((p[2] & 3U) << 1U) | (p[3] >> 7U));
    c[1] = rgb676(((p[3] & 124U) >> 1U) | (p[3] & 1U), p[4] >> 1U,
        ((p[4] & 1U) << 5U) | (p[5] >> 3U));
    c[2] = rgb676(((p[5] & 7U) << 3U) | (p[6] >> 5U), ((p[6] & 31U) << 2U) | (p[7] >> 6U),
        p[7] & 63U);
}


/* EN: Read color selector k (column-major) from two BE bit planes.
 * RU: Прочитать цветовой селектор k по столбцам из двух плоскостей BE. */
static unsigned int selector(const unsigned char *p, unsigned int k)
{
    return ((p[7U-k/8U] >> (k%8U)) & 1U) |
        (((p[5U-k/8U] >> (k%8U)) & 1U) << 1U);
}


/* EN: Decode new color modes from p into clipped block at x0/y0 in level.
 * Treat ordinary patterns through shared ETC1; p is 8 readable bytes, rgba
 * is full level. Return status from shared block (must be valid here).
 * RU: Декодировать новые режимы из p в обрезанный блок x0/y0 уровня.
 * Обычные режимы через общий ETC1; p — 8 байтов, rgba — весь уровень.
 * Вернуть статус общего блока (здесь допустим). */
static FVM_Result color_block(const FvmAtfLevel *level, unsigned int x0,
    unsigned int y0, const unsigned char *p, unsigned char *rgba)
{
    unsigned int x, y;
    unsigned char colors[4][4];
    Color c[3];
    int is_plane;
    if (!(p[3] & ETC2_DIFF_BIT))
    {
        return fvm_atf_decode_etc1_block(level,x0,y0,p,NULL,rgba);
    }
    if (escape(p[0]))
    {
        palette(p,0,colors);
        is_plane = 0;
    }
    else if (escape(p[1]))
    {
        palette(p,1,colors);
        is_plane = 0;
    }
    else if (escape(p[2]))
    {
        plane(p,c);
        is_plane = 1;
    }
    else
    {
        return fvm_atf_decode_etc1_block(level,x0,y0,p,NULL,rgba);
    }
    for (y = 0; y < ATF_BLOCK_SIDE && y0+y < level->height; ++y)
    {
        for (x = 0; x < ATF_BLOCK_SIDE && x0+x < level->width; ++x)
        {
            unsigned int i;
            unsigned char *out = rgba + ((size_t)(y0+y)*level->width+x0+x)*ATF_RGBA_BYTES;
            for (i = 0; i < ETC2_RGB_CHANNELS; ++i)
            {
                if (is_plane)
                {
                    int n = (int)x*(c[1].rgb[i]-c[0].rgb[i]) +
                        (int)y*(c[2].rgb[i]-c[0].rgb[i]) + 4*c[0].rgb[i]+2;
                    /* EN: Negative values clamp before division; no signed shift.
                     * RU: Отрицательные значения обрезать до деления; без знакового сдвига. */
                    out[i] = n < 0 ? 0 : clamp(n/4);
                }
                else
                {
                    out[i] = colors[selector(p,x*4U+y)][i];
                }
            }
            out[3] = ETC2_MAX_BYTE;
        }
    }
    return FVM_OK;
}


/* EN: Read three consecutive alpha selector bits from p (8 bytes),
 * k is a column-major texel index 0..15. No 64-bit integer dependence.
 * RU: Прочитать три бита альфы из p (8 байтов), k — индекс по столбцам.
 * Без зависимости от 64-битного целого. */
static unsigned int alpha_selector(const unsigned char *p, unsigned int k)
{
    unsigned int b, value = 0;
    for (b = 3U*k; b < 3U*k+3U; ++b)
    {
        value = (value << 1U) | ((p[2U+b/8U] >> (7U-b%8U)) & 1U);
    }
    return value;
}


/* EN: Decode 8-bit EAC alpha from p, write only alpha into the clipped
 * block at x0/y0, rgba is full level. Multiplier zero is constant alpha.
 * RU: Декодировать восьмибитную альфу EAC из p; записать только альфу
 * обрезанного блока x0/y0 уровня. Нулевой множитель — постоянная альфа. */
static void alpha_block(const FvmAtfLevel *level, unsigned int x0, unsigned int y0,
    const unsigned char *p, unsigned char *rgba)
{
    unsigned int x, y;
    const int *mod = alpha_table[p[1] & 15U];
    const int multiplier = (int)(p[1] >> 4U);
    for (y = 0; y < ATF_BLOCK_SIDE && y0+y < level->height; ++y)
    {
        for (x = 0; x < ATF_BLOCK_SIDE && x0+x < level->width; ++x)
        {
            unsigned char *out = rgba + ((size_t)(y0+y)*level->width+x0+x)*ATF_RGBA_BYTES;
            out[3] = clamp(p[0]+multiplier*mod[alpha_selector(p,x*4U+y)]);
        }
    }
}


/* EN/RU: Contract/Договор — graphics_atf_private.h. */
FVM_Result fvm_atf_decode_etc2(const FvmAtfLevel *level,
    FVM_GraphicsAtfFormat format, unsigned char *rgba)
{
    const unsigned char *p = level->etc2;
    const int alpha = format == FVM_GRAPHICS_ATF_RAW_DXT5;
    unsigned int y;
    for (y = 0; y < level->height; y += ATF_BLOCK_SIDE)
    {
        unsigned int x;
        for (x = 0; x < level->width; x += ATF_BLOCK_SIDE)
        {
            FVM_Result result = color_block(level,x,y,p+(alpha ? ETC2_ALPHA_BYTES : 0U),rgba);
            if (result != FVM_OK)
            {
                return result;
            }
            if (alpha)
            {
                alpha_block(level,x,y,p,rgba);
                p += ETC2_ALPHA_BYTES;
            }
            p += ETC2_COLOR_BYTES;
        }
    }
    return FVM_OK;
}
