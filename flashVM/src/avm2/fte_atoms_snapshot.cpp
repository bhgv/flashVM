/* Copyright (c) 2026 bhgv
 * EN: Derive logical atom geometry and Unicode indices from the actual shaped run.
 * RU: Получить логическую геометрию атомов и индексы Unicode из реального шейпинга.
 */
#include "fte_atoms_snapshot.hpp"
#include "fte_unicode_boundaries.hpp"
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
/* EN: Append a finished cluster interval, merging a split grapheme into its predecessor.
 * Byte ranges are checked against scalar boundaries; end excludes consumed newline bytes.
 * RU: Добавить завершённый интервал кластера, сливая разрезанную графему с предыдущим.
 * Байтовые границы проверяются на границы скаляра; конец исключает перевод строки. */
FVM_Result append_atom(FVM_FTEAtomTable &table, size_t begin, size_t end, double x, double width,
    double ascent, double descent, const fvm_detail::vector<size_t> &units,
    const fvm_detail::vector<char> &words, const fvm_detail::vector<char> &graphemes,
    unsigned int level = 0)
{
    if (end >= units.size() || begin >= end || units[begin] == FVM_FTE_NO_BOUNDARY || units[end] == FVM_FTE_NO_BOUNDARY ||
        !(width >= 0 && width <= 1000000))
    {
        return FVM_UNSUPPORTED;
    }
    if (begin && !table.values.empty() && graphemes[begin - 1] != GRAPHEMEBREAK_BREAK)
    {
        FVM_FTEAtom &previous = table.values.back();
        if (previous.end != units[begin] || previous.bidi_level != level ||
            std::fabs((level & 1U) ? x + width - previous.x : previous.x + previous.width - x) > 1.0 / 64.0)
        {
            return FVM_UNSUPPORTED;
        }
        previous.end = units[end];
        previous.width += width;
        if (level & 1U)
        {
            previous.x = x;
            previous.word_boundary = end == words.size() || words[end - 1] == WORDBREAK_BREAK;
        }
        return FVM_OK;
    }
    const bool word = (level & 1U) ? end == words.size() || words[end - 1] == WORDBREAK_BREAK :
        begin == 0 || words[begin - 1] == WORDBREAK_BREAK;
    FVM_FTEAtom atom = {units[begin], units[end], x, -ascent, width, ascent + descent, word ? 1 : 0, level};
    table.values.push_back(atom);
    return FVM_OK;
}


/* EN: Temporary visual interval indexed by source byte, zero-initialized.
 * RU: Временный визуальный интервал по байту текста, изначально нулевой. */
struct BidiCluster
{
    double x, width;      /* Visual pen interval / Визуальный интервал пера. */
    unsigned int level;   /* Resolved bidi level / Уровень bidi. */
    bool present;         /* Encountered in the visual run / Встречен в визуальном проходе. */
};


/* EN: The shaper emits glyphs in visual order. Collect each contiguous
 * glyph cluster's visual interval, then enumerate its logical byte range in
 * ascending order. Reject discontiguous/mixed-level clusters, never guess.
 * The scratch array is bounded by the shaped line byte span.
 * RU: Шейпер выдаёт глифы визуально. Собрать интервал каждого непрерывного
 * кластера, затем перечислить логические байтовые диапазоны по возрастанию.
 * Разорванные кластеры и смешанные уровни внутри кластера отвергаются.
 * Временный массив ограничен байтовым диапазоном сформированной строки. */
FVM_Result snapshot_bidi(const FVM_TextLayout *layout, const FVM_TextLayoutLine &first, size_t offset,
    double ascent, double descent, FVM_ExecutionWorkScope &work, FVM_FTEAtomTable &table,
    const fvm_detail::vector<size_t> &units, const fvm_detail::vector<char> &words,
    const fvm_detail::vector<char> &graphemes)
{
    fvm_detail::vector<BidiCluster> cells(first.byte_end - first.byte_start);
    size_t last = cells.size();
    double pen = 0;
    for (size_t i = 0; i < first.glyph_count; ++i)
    {
        FVM_Result status = work.step();
        FVM_TextLayoutGlyph glyph;
        if (status == FVM_OK)
        {
            status = fvm_text_layout_glyph(layout, first.glyph_start + i, &glyph);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        const size_t byte = glyph.shaped.cluster - first.byte_start;
        if (glyph.shaped.cluster < first.byte_start || byte >= cells.size() ||
            units[offset + byte] == FVM_FTE_NO_BOUNDARY ||
            !(glyph.shaped.x_advance >= 0 && glyph.shaped.x_advance <= 1000000))
        {
            return FVM_UNSUPPORTED;
        }
        BidiCluster &cell = cells[byte];
        if (last != byte)
        {
            if (cell.present)
            {
                return FVM_UNSUPPORTED;
            }
            cell.present = true;
            cell.x = pen;
            cell.level = glyph.bidi_level;
            last = byte;
        }
        if (cell.level != glyph.bidi_level)
        {
            return FVM_UNSUPPORTED;
        }
        cell.width += glyph.shaped.x_advance;
        pen += glyph.shaped.x_advance;
    }
    if (std::fabs(pen - first.advance) > 1.0 / 64.0 || cells.empty() || !cells[0].present)
    {
        return FVM_UNSUPPORTED;
    }

    // EN: Enumerate logical boundaries; visual positions are never resorted.
    // RU: Перечислить логические границы; визуальные позиции не переставлять.
    last = 0;
    for (size_t byte = 1; byte <= cells.size(); ++byte)
    {
        FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (byte == cells.size() || cells[byte].present)
        {
            const BidiCluster &cell = cells[last];
            status = append_atom(table, offset + last, offset + byte, cell.x, cell.width, ascent, descent,
                units, words, graphemes, cell.level);
            if (status != FVM_OK)
            {
                return status;
            }
            last = byte;
        }
    }
    return FVM_OK;
}
#endif
}


/* EN/RU: Contract in fte_atoms_snapshot.hpp. / Контракт в fte_atoms_snapshot.hpp. */
FVM_Result fvm_fte_snapshot_atoms(const FVM_TextLayout *layout, const FVM_TextLayoutLine &first,
    const FVM_Value &text, size_t offset, const char *language, double ascent, double descent,
    FVM_ExecutionWorkScope &work, FVM_FTEAtomTable &table, bool bidi)
{
#ifdef FVM_HAS_FONTS
    if (!first.glyph_count)
    {
        return FVM_OK;
    }
    fvm_detail::vector<size_t> units;
    fvm_detail::vector<char> words, graphemes;
    FVM_Result status = fvm_fte_classify_boundaries(text, language, work, units, words, graphemes);
    if (status != FVM_OK)
    {
        return status;
    }
    if (offset >= units.size() || first.byte_end < first.byte_start ||
        first.byte_end - first.byte_start > units.size() - 1 - offset)
    {
        return FVM_UNSUPPORTED;
    }
    if (offset && graphemes[offset - 1] != GRAPHEMEBREAK_BREAK)
    {
        // EN: A detached atom snapshot cannot start inside a full-source grapheme.
        // RU: Независимый снимок атомов не может начинаться внутри графемы полного текста.
        return FVM_INVALID_ARGUMENT;
    }
    if (bidi)
    {
        return snapshot_bidi(layout, first, offset, ascent, descent, work, table, units, words, graphemes);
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
        const size_t byte = glyph.shaped.cluster - first.byte_start;
        if (glyph.bidi_level || glyph.shaped.cluster < first.byte_start ||
            byte >= first.byte_end - first.byte_start || (i && byte < cluster) ||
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
    return append_atom(table, offset + cluster, offset + first.byte_end - first.byte_start, left, pen - left,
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
    (void)bidi;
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
