/* Copyright (c) 2026 bhgv
 * EN: PVRTC1 4bpp legacy padded/wrapped decode, no extra image allocation.
 * RU: Декодирование PVRTC1 4bpp с дополнением/циклическим краем, без буфера изображения.
 */
#include "graphics_atf_private.h"

#define PV_SIDE 4U /* Modulation word side / Сторона слова модуляции. */
#define PV_CENTER 2U /* Color sample center / Центр цвета. */
#define PV_COLOR_A 4U /* Offset of color A LE16 / Смещение A. */
#define PV_COLOR_B 6U /* Offset of color B LE16 / Смещение B. */
#define PV_OPAQUE 0x8000U /* Opaque endpoint flag / Флаг непрозрачности. */
#define PV_MASK5 31U /* RGB five bits / Пять бит RGB. */
#define PV_MASK4 15U /* Four bits / Четыре бита. */
#define PV_MASK3 7U /* Three bits / Три бита. */
#define PV_MOD_MASK 3U /* Two bits per modulation / Два бита модуляции. */
#define PV_MOD_MODE 1U /* Punch-through interpolation / Режим punch-through. */
#define PV_WEIGHT_SUM 8U /* Modulation denominator / Знаменатель. */


/* EN/RU: Decoded endpoints in 5:5:5:4 component space, borrowed
 * modulation bytes / Цвета 5:5:5:4, заимствованные байты модуляции. */
typedef struct PvWord
{
    unsigned char a[4]; /* First RGBA endpoint / Первый цвет RGBA. */
    unsigned char b[4]; /* Second RGBA endpoint / Второй цвет RGBA. */
    const unsigned char *mod; /* Four modulation bytes / Четыре байта. */
    unsigned int punch; /* Word mode / Режим слова. */
} PvWord;


/* EN: Compute reflected Morton address in a validated power-of-two word
 * grid. Rectangular remainder is a row of square Morton tiles, Y low bit.
 * RU: Адрес отражённого Morton в сетке степеней двойки; прямоугольник
 * состоит из квадратных тайлов, младший бит Y. x,y: word / слово; w,h: grid / сетка. */
static size_t word_index(unsigned int x, unsigned int y, unsigned int w, unsigned int h)
{
    size_t index = 0;
    size_t place = 1;
    unsigned int short_side = w < h ? w : h;
    while (short_side > 1U)
    {
        index += place * ((x & 1U) * 2U + (y & 1U));
        x >>= 1U;
        y >>= 1U;
        place *= 4U;
        short_side >>= 1U;
    }
    return index + place * (x + y);
}


/* EN/RU: Expand endpoint to RGB5 and A4, retaining A's reserved low mode
 * bit / Развернуть цвет в RGB5/A4 с учётом младшего бита режима A.
 * word: LE16 value / значение; first: endpoint A / признак A; lanes: writable / выход. */
static void endpoint(unsigned int word, int first, unsigned char lanes[4])
{
    unsigned int r, g, b;
    if (word & PV_OPAQUE)
    {
        r = (word >> 10U) & PV_MASK5;
        g = (word >> 5U) & PV_MASK5;
        b = word & PV_MASK5;
        if (first)
        {
            b = (b & 30U) | (b >> 4U);
        }
        lanes[3] = PV_MASK4;
    }
    else
    {
        r = (word >> 8U) & PV_MASK4;
        g = (word >> 4U) & PV_MASK4;
        b = word & PV_MASK4;
        r = (r << 1U) | (r >> 3U);
        g = (g << 1U) | (g >> 3U);
        if (first)
        {
            b >>= 1U;
            b = (b << 2U) | (b >> 1U);
        }
        else
        {
            b = (b << 1U) | (b >> 3U);
        }
        lanes[3] = (unsigned char)(((word >> 12U) & PV_MASK3) << 1U);
    }
    lanes[0] = (unsigned char)r;
    lanes[1] = (unsigned char)g;
    lanes[2] = (unsigned char)b;
}


/* EN/RU: Read one validated eight-byte word without aligned loads /
 * Прочитать восемь проверенных байтов без выровненных загрузок.
 * block: source / вход; out: endpoints and borrowed selectors / результат. */
static void unpack(const unsigned char *block, PvWord *out)
{
    unsigned int a = block[PV_COLOR_A] | ((unsigned int)block[PV_COLOR_A + 1U] << 8U);
    unsigned int b = block[PV_COLOR_B] | ((unsigned int)block[PV_COLOR_B + 1U] << 8U);
    endpoint(a, 1, out->a);
    endpoint(b, 0, out->b);
    out->punch = a & PV_MOD_MODE;
    out->mod = block;
}


/* EN/RU: Convert weighted RGB5/A4 to 8 bits per Khronos fixed point /
 * Перевести взвешенные RGB5/A4 в 8 бит по фиксированной точке Khronos.
 * c: sum with factor 16 / сумма с множителем 16; alpha: lane A / канал A. */
static unsigned int expanded(unsigned int c, int alpha)
{
    return alpha ? c + c / 16U : c / 2U + c / 64U;
}


/* EN: Blend one logical pixel from four decoded word endpoints. Selector
 * is from the word containing pixel (local coordinates modulo 4).
 * RU: Смешать пиксель четырёх цветов; селектор из слова пикселя по модулю 4.
 * words: TL/TR/BL/BR / четыре слова; x,y: position in cell / позиция;
 * opaque: tag 3 / тег 3; dst: four writable bytes / выход. */
static void shade(const PvWord words[4], unsigned int x, unsigned int y,
    int opaque, unsigned char *dst)
{
    static const unsigned char standard[4] = {0, 3, 5, 8}; /* Normal weight / Обычный вес. */
    static const unsigned char punch[4] = {0, 4, 4, 8}; /* Punch weight / Вес punch. */
    unsigned int weights[4];
    unsigned int lane, n;
    unsigned int mx = (x + PV_CENTER) & PV_MOD_MASK;
    unsigned int my = (y + PV_CENTER) & PV_MOD_MASK;
    const PvWord *owner = &words[(x >= PV_CENTER ? 1U : 0U) +
        (y >= PV_CENTER ? 2U : 0U)];
    unsigned int selector = (owner->mod[my] >> (2U * mx)) & PV_MOD_MASK;
    unsigned int blend = owner->punch ? punch[selector] : standard[selector];
    weights[0] = (PV_SIDE - x) * (PV_SIDE - y);
    weights[1] = x * (PV_SIDE - y);
    weights[2] = (PV_SIDE - x) * y;
    weights[3] = x * y;
    for (lane = 0; lane < ATF_RGBA_BYTES; ++lane)
    {
        unsigned int a = 0;
        unsigned int b = 0;
        for (n = 0; n < 4U; ++n)
        {
            a += weights[n] * words[n].a[lane];
            b += weights[n] * words[n].b[lane];
        }
        a = expanded(a, lane == 3U);
        b = expanded(b, lane == 3U);
        dst[lane] = (unsigned char)((a * (PV_WEIGHT_SUM - blend) + b * blend) / PV_WEIGHT_SUM);
    }
    if (opaque)
    {
        dst[3] = 255U;
    }
    else if (owner->punch && selector == 2U)
    {
        dst[3] = 0;
    }
}


/* EN/RU: Decode validated padded Morton grid, clip to original mip /
 * Декодировать проверенную дополненную Morton-сетку с обрезкой до mip.
 * level, format, rgba: see private contract / см. внутренний договор. */
void fvm_atf_decode_pvrtc(const FvmAtfLevel *level, FVM_GraphicsAtfFormat format,
    unsigned char *rgba)
{
    unsigned int w = level->width < ATF_PVRTC_MIN_SIDE ? ATF_PVRTC_MIN_SIDE : level->width;
    unsigned int h = level->height < ATF_PVRTC_MIN_SIDE ? ATF_PVRTC_MIN_SIDE : level->height;
    unsigned int cols = w / PV_SIDE;
    unsigned int rows = h / PV_SIDE;
    unsigned int cx, cy, x, y, n;
    int opaque = format == FVM_GRAPHICS_ATF_RAW_DXT1;
    for (cy = 0; cy < rows; ++cy)
    {
        for (cx = 0; cx < cols; ++cx)
        {
            PvWord words[4];
            for (n = 0; n < 4U; ++n)
            {
                unsigned int wx = (cx + n % 2U) & (cols - 1U);
                unsigned int wy = (cy + n / 2U) & (rows - 1U);
                size_t index = word_index(wx, wy, cols, rows);
                unpack(level->pvrtc + index * ATF_PVRTC_WORD_BYTES, &words[n]);
            }
            for (y = 0; y < PV_SIDE; ++y)
            {
                unsigned int py = (cy * PV_SIDE + PV_CENTER + y) & (h - 1U);
                if (py >= level->height)
                {
                    continue;
                }
                for (x = 0; x < PV_SIDE; ++x)
                {
                    unsigned int px = (cx * PV_SIDE + PV_CENTER + x) & (w - 1U);
                    if (px < level->width)
                    {
                        shade(words, x, y, opaque, rgba + ((size_t)py * level->width + px) * ATF_RGBA_BYTES);
                    }
                }
            }
        }
    }
}
