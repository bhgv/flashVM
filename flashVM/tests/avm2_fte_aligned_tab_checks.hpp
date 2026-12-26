/* Copyright (c) 2026 bhgv
 * EN: Verify shaped field anchors, explicit misses and repeated START tail.
 * RU: Проверить привязки полей, промахи явной сетки и периодический хвост START.
 */
#ifndef FVM_TEST_AVM2_FTE_ALIGNED_TAB_CHECKS_HPP
#define FVM_TEST_AVM2_FTE_ALIGNED_TAB_CHECKS_HPP
#include "../src/capi/text_layout_internal.hpp"
#include <cstdio>
#include <cstring>

namespace avm2_fte_line_test
{


/* EN: Measure one line using the original 12 px-advance CFF. Check all
 * synthetic and visible glyph pen positions, full line advance and consumed
 * bytes; release layout on every return. Positions include wrap decisions.
 * RU: Измерить строку собственным CFF с продвижением 12 px. Проверить перо
 * синтетических и видимых глифов, полную ширину и поглощённые байты;
 * освободить раскладку при любом выходе. Позиции учитывают переносы. */
inline bool aligned_grid(FVM_Font *font, const char *text, double width,
    const double *stops, const FVM_TextTabAlignment *alignments, size_t count,
    const double *pens, size_t glyph_count, double advance, size_t consumed)
{
    const FVM_TextLayoutOptions options = {width, 0, FVM_TEXT_LTR, FVM_TEXT_ALIGN_LEFT, "en"};
    FVM_TextLayout *layout = 0;
    FVM_TextLayoutLine line;
    bool ok = fvm_text_layout_create_grid(font, text, std::strlen(text), &options,
        0, stops, count, 36, &layout, alignments) == FVM_OK &&
        fvm_text_layout_line(layout, 0, &line) == FVM_OK &&
        line.advance == advance && line.byte_next == consumed && line.glyph_count == glyph_count;
    for (size_t i = 0; ok && i < glyph_count; ++i)
    {
        FVM_TextLayoutGlyph glyph;
        ok = fvm_text_layout_glyph(layout, line.glyph_start + i, &glyph) == FVM_OK &&
            glyph.x - glyph.shaped.x_offset == pens[i];
    }
    if (!ok)
    {
        std::fprintf(stderr, "Aligned tab grid failed for expected advance %g\n", advance);
    }
    fvm_text_layout_destroy(layout);
    return ok;
}


/* EN: Test field center, end, counted multi-scalar Unicode token, missing
 * and empty token, overlapping stops and wrapping; use exact source font.
 * RU: Проверить центр/конец поля, многосимвольный токен Unicode, отсутствующий
 * и пустой токен, перекрывающиеся позиции и перенос; точный исходный шрифт. */
inline bool aligned_grids(const unsigned char *data, size_t size)
{
    FVM_Font *font = 0;
    if (fvm_font_read(data, size, 0, 20, &font) != FVM_OK)
    {
        return false;
    }
    const double stops[] = {40, 100, 160};
    const FVM_TextTabAlignment mixed[] = {
        {FVM_TEXT_TAB_CENTER, 0, 0},
        {FVM_TEXT_TAB_DECIMAL, "\xd0\x91" "A", 3},
        {FVM_TEXT_TAB_END, 0, 0}
    };
    const char text[] = "A\tAA\tA\xd0\x91" "A\tAA\tA";
    const double pens[] = {0, 12, 28, 40, 52, 88, 100, 112, 124, 136, 148, 160, 196};
    const bool main_grid = aligned_grid(font, text, 250, stops, mixed, 3,
        pens, sizeof(pens) / sizeof(*pens), 208, sizeof(text) - 1);
    const double colliding[] = {20, 50};
    const FVM_TextTabAlignment center[] = {
        {FVM_TEXT_TAB_CENTER, 0, 0}, {FVM_TEXT_TAB_CENTER, 0, 0}
    };
    const double skip_pens[] = {0, 12, 38, 50};
    const bool skip = aligned_grid(font, "A\tAA", 100, colliding, center, 2, skip_pens, 4, 62, 4);
    const FVM_TextTabAlignment missing[] = {{FVM_TEXT_TAB_DECIMAL, "\xd0\x91", 2}};
    const FVM_TextTabAlignment empty[] = {{FVM_TEXT_TAB_DECIMAL, 0, 0}};
    const double fallback_pens[] = {0, 12, 16, 28};
    const bool fallback = aligned_grid(font, "A\tAA", 100, stops, missing, 1, fallback_pens, 4, 40, 4) &&
        aligned_grid(font, "A\tAA", 100, stops, empty, 1, fallback_pens, 4, 40, 4);
    /* When 20 is too near for CENTER, the exhausted table repeats START at
     * 56, not another centered field. / После промаха CENTER — START в 56. */
    const double tail_pens[] = {0, 12, 56, 68};
    const bool tail = aligned_grid(font, "A\tAA", 100, colliding, center, 1, tail_pens, 4, 80, 4);
    const double wrap_pens[] = {0, 12};
    const bool wrapped = aligned_grid(font, "A\tAA", 45, stops, mixed, 1, wrap_pens, 2, 40, 2);
    fvm_font_destroy(font);
    return main_grid && skip && fallback && tail && wrapped;
}
}
#endif
