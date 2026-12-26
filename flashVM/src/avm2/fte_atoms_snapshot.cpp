/* Copyright (c) 2026 bhgv
 * EN: Derive logical atom geometry and Unicode indices from the actual shaped run.
 * RU: Получить логическую геометрию атомов и индексы Unicode из реального шейпинга.
 */
#include "fte_atoms_snapshot.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/string_internal.hpp"
#include <cmath>
#ifdef FVM_HAS_FONTS
#include "wordbreak.h"
#include "graphemebreak.h"
#endif

namespace
{
#ifdef FVM_HAS_FONTS
const size_t NoBoundary = static_cast<size_t>(-1); /* Mid-scalar byte / Байт внутри скаляра. */


/* EN: Count full UTF-16 indices once and classify full text word/grapheme boundaries.
 * Work is charged per scalar. The layout already admitted a bounded valid UTF-8 leaf.
 * RU: Один раз посчитать полные индексы UTF-16 и границы слов/графем.
 * Работа учитывается на скаляр. Раскладка уже допустила ограниченный корректный лист UTF-8. */
FVM_Result boundaries(const FVM_Value &text, const char *language, FVM_ExecutionWorkScope &work,
    fvm_detail::vector<size_t> &units, fvm_detail::vector<char> &words,
    fvm_detail::vector<char> &graphemes)
{
    const size_t size = fvm_value_string_size(&text);
    if (!size || size > 16384)
    {
        return FVM_UNSUPPORTED;
    }
    units.resize(size + 1);
    for (size_t i = 0; i <= size; ++i)
    {
        units[i] = NoBoundary;
    }
    words.resize(size);
    graphemes.resize(size);
    size_t at = 0, index = 0;
    while (at < size)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        units[at] = index;
        unsigned long cp = 0;
        status = fvm_string_read(text.string, size, at, cp);
        if (status != FVM_OK)
        {
            return status;
        }
        index += cp >= 0x10000UL ? 2 : 1;
    }
    units[size] = index;
    return fvm_text_breaks(text.string, size, language, 0, words.begin(), graphemes.begin());
}


/* EN: Append a finished cluster interval, merging a split grapheme into its predecessor.
 * Byte ranges are checked against scalar boundaries; end excludes consumed newline bytes.
 * RU: Добавить завершённый интервал кластера, сливая разрезанную графему с предыдущим.
 * Байтовые границы проверяются на границы скаляра; конец исключает перевод строки. */
FVM_Result append_atom(FVM_FTEAtomTable &table, size_t begin, size_t end, double x, double width,
    double ascent, double descent, const fvm_detail::vector<size_t> &units,
    const fvm_detail::vector<char> &words, const fvm_detail::vector<char> &graphemes)
{
    if (end >= units.size() || begin >= end || units[begin] == NoBoundary || units[end] == NoBoundary ||
        !(width >= 0 && width <= 1000000))
    {
        return FVM_UNSUPPORTED;
    }
    if (begin && !table.values.empty() && graphemes[begin - 1] != GRAPHEMEBREAK_BREAK)
    {
        FVM_FTEAtom &previous = table.values.back();
        if (previous.end != units[begin])
        {
            return FVM_UNSUPPORTED;
        }
        previous.end = units[end];
        previous.width += width;
        return FVM_OK;
    }
    FVM_FTEAtom atom = {units[begin], units[end], x, -ascent, width, ascent + descent,
        begin == 0 || words[begin - 1] == WORDBREAK_BREAK ? 1 : 0};
    table.values.push_back(atom);
    return FVM_OK;
}
#endif
}


/* EN/RU: Contract in fte_atoms_snapshot.hpp. / Контракт в fte_atoms_snapshot.hpp. */
FVM_Result fvm_fte_snapshot_atoms(const FVM_TextLayout *layout, const FVM_TextLayoutLine &first,
    const FVM_Value &text, size_t offset, const char *language, double ascent, double descent,
    FVM_ExecutionWorkScope &work, FVM_FTEAtomTable &table)
{
#ifdef FVM_HAS_FONTS
    if (!first.glyph_count)
    {
        return FVM_OK;
    }
    fvm_detail::vector<size_t> units;
    fvm_detail::vector<char> words, graphemes;
    FVM_Result status = boundaries(text, language, work, units, words, graphemes);
    if (status != FVM_OK)
    {
        return status;
    }
    if (offset >= units.size() || first.byte_end > units.size() - 1 - offset)
    {
        return FVM_UNSUPPORTED;
    }
    if (offset && graphemes[offset - 1] != GRAPHEMEBREAK_BREAK)
    {
        // EN: A detached atom snapshot cannot start inside a full-source grapheme.
        // RU: Независимый снимок атомов не может начинаться внутри графемы полного текста.
        return FVM_INVALID_ARGUMENT;
    }
    size_t cluster = 0;
    double pen = 0, left = 0;
    for (size_t i = 0; i < first.glyph_count; ++i)
    {
        status = work.step();
        FVM_TextLayoutGlyph glyph;
        if (status == FVM_OK)
        {
            status = fvm_text_layout_glyph(layout, first.glyph_start + i, &glyph);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        const size_t byte = glyph.shaped.cluster;
        if (glyph.bidi_level || byte >= first.byte_end || (i && byte < cluster) ||
            !(glyph.shaped.x_advance >= 0 && glyph.shaped.x_advance <= 1000000))
        {
            return FVM_UNSUPPORTED;
        }
        if (i && byte != cluster)
        {
            status = append_atom(table, offset + cluster, offset + byte, left, pen - left,
                ascent, descent, units, words, graphemes);
            if (status != FVM_OK)
            {
                return status;
            }
            left = pen;
        }
        cluster = byte;
        pen += glyph.shaped.x_advance;
    }
    if (std::fabs(pen - first.advance) > 1.0 / 64.0)
    {
        return FVM_UNSUPPORTED;
    }
    return append_atom(table, offset + cluster, offset + first.byte_end, left, pen - left,
        ascent, descent, units, words, graphemes);
#else
    (void)layout;
    (void)first;
    (void)text;
    (void)offset;
    (void)language;
    (void)ascent;
    (void)descent;
    (void)work;
    (void)table;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" size_t fvm_fte_atom_table_count(const FVM_FTEAtomTable *table)
{
    return table ? table->values.size() : 0;
}


/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" FVM_Result fvm_fte_atom_table_get(const FVM_FTEAtomTable *table, size_t index, FVM_FTEAtom *out)
{
    if (!table || !out || index >= table->values.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = table->values[index];
    return FVM_OK;
}


/* EN/RU: Contract in fte_atoms.h. / Контракт в fte_atoms.h. */
extern "C" void fvm_fte_atom_table_destroy(FVM_FTEAtomTable *table)
{
    delete table;
}
