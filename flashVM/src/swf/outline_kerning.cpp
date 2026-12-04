/* Copyright (c) 2026 bhgv
 * EN: Convert SWF character pairs to sorted TrueType glyph kerning subtables.
 * RU: Преобразование пар кодов SWF в упорядоченные подтаблицы кернинга глифов.
 */
#include "outline_kerning.hpp"
#include "outline_face_constants.h"
#include <cstdlib>

namespace
{
typedef fvm_detail::vector<unsigned char> Bytes; /* Big-endian table bytes. */


/* EN: Hold one normalized glyph pair, ordered by pair and wire position.
 * RU: Хранить нормализованную пару, упорядоченную по глифам и позиции в SWF. */
struct Pair
{
    unsigned long glyphs; /* Left glyph ID in high bits, right glyph ID in low bits. */
    size_t index;         /* Source ordinal, for deterministic duplicate handling. */
    long adjustment;      /* Signed normalized advance increment. */
};


/* EN: Compare two pair entries as required by the sfnt lookup.
 * RU: Сравнить две пары в порядке поиска sfnt. */
int compare_pair(const void *left, const void *right)
{
    const Pair &a = *static_cast<const Pair *>(left), &b = *static_cast<const Pair *>(right);
    if (a.glyphs != b.glyphs)
    {
        return a.glyphs < b.glyphs ? -1 : 1;
    }
    return a.index < b.index ? -1 : a.index > b.index ? 1 : 0;
}


/* EN: Append the low width bytes in sfnt order.
 * RU: Добавить width младших байтов в порядке sfnt. */
void integer(Bytes &bytes, unsigned long value, unsigned int width)
{
    while (width)
    {
        bytes.push_back((unsigned char)(value >> (--width * 8)));
    }
}


/* EN: Append one bounded horizontal subtable for a consecutive run of pairs.
 * RU: Дописать ограниченную горизонтальную подтаблицу для последовательности пар. */
void subtable(const Pair *pairs, size_t count, Bytes &table)
{
    size_t power = 1, selector = 0;
    while (power * 2 <= count)
    {
        power *= 2;
        ++selector;
    }
    integer(table, 0, 2);
    integer(table, FVM_SFNT_KERN_HEADER_BYTES + count * FVM_SFNT_KERN_PAIR_BYTES, 2);
    integer(table, FVM_SFNT_KERN_HORIZONTAL, 2);
    integer(table, count, 2);
    integer(table, power * FVM_SFNT_KERN_PAIR_BYTES, 2);
    integer(table, selector, 2);
    integer(table, (count - power) * FVM_SFNT_KERN_PAIR_BYTES, 2);
    for (size_t i = 0; i < count; ++i)
    {
        integer(table, pairs[i].glyphs, 4);
        integer(table, (unsigned long)pairs[i].adjustment, 2);
    }
}
}


/* EN/RU: See outline_kerning.hpp. / См. outline_kerning.hpp. */
void fvm_swf_outline_kerning(const FVM_SWFFont &font, const fvm_detail::vector<unsigned int> &glyphs, Bytes &table)
{
    fvm_detail::vector<Pair> pairs;
    const long divisor = font.tag == FVM_SWF_TAG_DEFINE_FONT3 ? 2 : 1;
    for (size_t i = 0; i < font.pairs.size(); ++i)
    {
        const FVM_SWFFontPair &source = font.pairs[i];
        const unsigned int left = glyphs[source.left], right = glyphs[source.right];
        if (left && right && source.adjustment)
        {
            const Pair pair = {(static_cast<unsigned long>(left) << 16) | right, i, source.adjustment / divisor};
            pairs.push_back(pair);
        }
    }
    if (pairs.empty())
    {
        return;
    }
    std::qsort(pairs.begin(), pairs.size(), sizeof(Pair), compare_pair);
    size_t used = 1;
    for (size_t i = 1; i < pairs.size(); ++i)
    {
        if (pairs[i].glyphs != pairs[used - 1].glyphs)
        {
            pairs[used++] = pairs[i];
        }
    }
    integer(table, 0, 2);
    integer(table, (used + FVM_SFNT_KERN_MAX_PAIRS - 1) / FVM_SFNT_KERN_MAX_PAIRS, 2);
    for (size_t start = 0; start < used; start += FVM_SFNT_KERN_MAX_PAIRS)
    {
        const size_t count = used - start > FVM_SFNT_KERN_MAX_PAIRS ? FVM_SFNT_KERN_MAX_PAIRS : used - start;
        subtable(pairs.begin() + start, count, table);
    }
}
