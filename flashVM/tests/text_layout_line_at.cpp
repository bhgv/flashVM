/* Copyright (c) 2026 bhgv
 * EN: Direct paragraph-context line entry, independent of AVM2 and a window.
 * RU: Прямой вход строки с контекстом абзаца, без AVM2 и окна.
 */
#include "../src/capi/text_layout_internal.hpp"
#include <cstdio>

namespace
{
const unsigned char face[] = {
#include "fixtures/avm2/font4/face.inc"
};


struct FontOwner
{
    FVM_Font *value;
    FontOwner() : value(0) {}
    ~FontOwner() { fvm_font_destroy(value); }
private:
    FontOwner(const FontOwner &);
    FontOwner &operator=(const FontOwner &);
};


struct LayoutOwner
{
    FVM_TextLayout *value;
    LayoutOwner() : value(0) {}
    ~LayoutOwner() { fvm_text_layout_destroy(value); }
private:
    LayoutOwner(const LayoutOwner &);
    LayoutOwner &operator=(const LayoutOwner &);
};


/* EN: Hyphen leading the second line receives level 1 from full paragraph;
 * its glyph is visually after Bet and before final A. A suffix-only layout
 * would not have the same left context. All byte positions are original.
 * RU: Дефис в начале второй строки получает уровень 1 полного абзаца;
 * визуально он после Бет и перед последним A. У остатка нет левого контекста.
 * Все байтовые позиции относятся к исходному тексту. */
bool verify(FVM_Font *font)
{
    static const char text[] = "A\xd7\x90-\xd7\x91" "A";
    FVM_TextLayoutOptions options = {24, 0, FVM_TEXT_LTR, FVM_TEXT_ALIGN_LEFT, "en"};
    LayoutOwner first, second;
    FVM_TextLayoutLine line;
    FVM_TextLayoutMetrics metrics;
    FVM_TextLayoutGlyph glyph;
    if (fvm_text_layout_create_grid_line(font, text, sizeof(text) - 1, 0, &options,
            0, 0, 0, 36, &first.value) != FVM_OK ||
        fvm_text_layout_line(first.value, 0, &line) != FVM_OK ||
        line.byte_start != 0 || line.byte_next != 3 || line.advance != 24)
    {
        return false;
    }
    options.max_width = 36;
    if (fvm_text_layout_create_grid_line(font, text, sizeof(text) - 1, 3, &options,
            0, 0, 0, 36, &second.value) != FVM_OK ||
        fvm_text_layout_metrics(second.value, &metrics) != FVM_OK || metrics.line_count != 1 ||
        metrics.glyph_count != 3 || fvm_text_layout_line(second.value, 0, &line) != FVM_OK ||
        line.byte_start != 3 || line.byte_next != 7 || line.advance != 36 ||
        fvm_text_layout_glyph(second.value, 0, &glyph) != FVM_OK ||
        glyph.shaped.cluster != 4 || glyph.bidi_level != 1 ||
        fvm_text_layout_glyph(second.value, 1, &glyph) != FVM_OK ||
        glyph.shaped.cluster != 3 || glyph.bidi_level != 1)
    {
        return false;
    }

    LayoutOwner rejected;
    const char paragraph[] = "A\r\nA";
    return fvm_text_layout_create_grid_line(font, text, sizeof(text) - 1, 2, &options,
               0, 0, 0, 36, &rejected.value) == FVM_INVALID_ARGUMENT && !rejected.value &&
        fvm_text_layout_create_grid_line(font, paragraph, sizeof(paragraph) - 1, 2, &options,
               0, 0, 0, 36, &rejected.value) == FVM_INVALID_ARGUMENT && !rejected.value &&
        fvm_text_layout_create_grid_line(font, paragraph, sizeof(paragraph) - 1, 3, &options,
               0, 0, 0, 36, &rejected.value) == FVM_OK &&
        fvm_text_layout_line(rejected.value, 0, &line) == FVM_OK &&
        line.byte_start == 3 && line.byte_next == 4;
}
}


int main()
{
    FontOwner font;
    const FVM_Result status = fvm_font_read(face, sizeof(face), 0, 20, &font.value);
#ifdef FVM_HAS_FONTS
    const bool ok = status == FVM_OK && verify(font.value);
#else
    (void)verify;
    const FVM_TextLayoutOptions options = {24, 0, FVM_TEXT_LTR, FVM_TEXT_ALIGN_LEFT, "en"};
    LayoutOwner line;
    const bool ok = status == FVM_UNSUPPORTED &&
        fvm_text_layout_create_grid_line(0, "A", 1, 0, &options, 0, 0, 0, 36, &line.value) == FVM_UNSUPPORTED &&
        !line.value;
#endif
    if (ok)
    {
        std::puts("Paragraph-context single-line layout passed");
    }
    return ok ? 0 : 1;
}
