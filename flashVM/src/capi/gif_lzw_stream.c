/* Copyright (c) 2026 bhgv
 * EN: Expand GIF codes as their bits arrive, retaining only a bounded dictionary.
 * RU: Раскрывать коды GIF по мере поступления битов в ограниченном словаре.
 */
#include "gif_lzw_stream.h"

#ifdef FVM_HAS_IMAGE_CODECS


/* EN: Reset dictionary width and identities without touching pending bits.
 * RU: Сбросить ширину и номера словаря, сохранив необработанные биты. */
static void reset(FVM_GifLzw *lzw)
{
    lzw->width = lzw->minimum + 1U;
    lzw->next = lzw->clear + 2U;
    lzw->previous = FVM_GIF_LZW_CODES;
}


/* EN/RU: See gif_lzw_stream.h. / См. gif_lzw_stream.h. */
void fvm_gif_lzw_begin(FVM_GifLzw *lzw, unsigned minimum)
{
    lzw->minimum = minimum;
    lzw->clear = 1U << minimum;
    lzw->pending = 0;
    lzw->bits = 0;
    lzw->ended = 0;
    reset(lzw);
}


/* EN: Expand one data code through earlier entries and emit palette indices in order.
 * RU: Раскрыть код через более ранние записи и выдать индексы палитры по порядку. */
static int expand(FVM_GifLzw *lzw, unsigned code, FVM_GifLzwPixel pixel, void *state)
{
    unsigned cursor = code;
    unsigned count = 0;
    if (code > lzw->next || code >= FVM_GIF_LZW_CODES)
    {
        return 0;
    }
    if (code == lzw->next)
    {
        if (lzw->previous == FVM_GIF_LZW_CODES)
        {
            return 0;
        }
        /* EN: New code repeats the previous string plus its first index.
         * RU: Новый код повторяет предыдущую строку с её первым индексом. */
        lzw->reverse[count++] = (unsigned char)lzw->first;
        cursor = lzw->previous;
    }
    while (cursor >= lzw->clear + 2U)
    {
        lzw->reverse[count++] = lzw->suffix[cursor];
        cursor = lzw->prefix[cursor];
    }
    lzw->reverse[count++] = (unsigned char)cursor;
    if (lzw->previous != FVM_GIF_LZW_CODES && lzw->next < FVM_GIF_LZW_CODES)
    {
        lzw->prefix[lzw->next] = (unsigned short)lzw->previous;
        lzw->suffix[lzw->next++] = (unsigned char)cursor;
        if (lzw->next == (1U << lzw->width) && lzw->width < FVM_GIF_LZW_MAX_BITS)
        {
            ++lzw->width;
        }
    }
    lzw->first = cursor;
    lzw->previous = code;
    while (count)
    {
        if (!pixel(state, lzw->reverse[--count]))
        {
            return 0;
        }
    }
    return 1;
}


/* EN/RU: See gif_lzw_stream.h. / См. gif_lzw_stream.h. */
int fvm_gif_lzw_feed(FVM_GifLzw *lzw, const unsigned char *bytes, size_t count,
                     FVM_GifLzwPixel pixel, void *state)
{
    while (count && !lzw->ended)
    {
        lzw->pending |= (unsigned long)*bytes++ << lzw->bits;
        lzw->bits += 8U;
        --count;
        while (lzw->bits >= lzw->width && !lzw->ended)
        {
            const unsigned code = (unsigned)(lzw->pending & ((1UL << lzw->width) - 1));
            lzw->pending >>= lzw->width;
            lzw->bits -= lzw->width;
            if (code == lzw->clear)
            {
                reset(lzw);
            }
            else if (code == lzw->clear + 1U)
            {
                lzw->ended = 1;
            }
            else if (!expand(lzw, code, pixel, state))
            {
                return 0;
            }
        }
    }
    return 1;
}
#endif
