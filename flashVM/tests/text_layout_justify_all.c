/* Copyright (c) 2026 bhgv
 * EN: Check both natural and stretched widths without changing the existing ABI.
 * RU: Проверить естественную и растянутую ширину без изменения прежнего ABI.
 */
#include "flashvm/text_layout.h"
#include "fixtures/font_data.h"
#include <stdio.h>
#include <math.h>


#ifdef FVM_HAS_FONTS
/* EN: Compare both line widths and glyph positions for a two-line layout.
 * RU: Сравнить обе ширины строк и позиции глифов двухстрочной раскладки.
 * font is borrowed, mode is an alignment, last is expected final advance.
 * font заимствуется, mode — выравнивание, last — ожидаемая ширина последней строки.
 */
static int check_lines(FVM_Font *font, FVM_TextAlignment mode, double last)
{
    FVM_TextLayoutOptions options = {90, 0, FVM_TEXT_LTR, FVM_TEXT_ALIGN_LEFT, "en"};
    FVM_TextLayout *layout = 0;
    FVM_TextLayoutLine line;
    FVM_TextLayoutGlyph glyph;
    double natural = -1;
    int passed;
    options.alignment = mode;
    passed = fvm_text_layout_create_configured(font, "A V A V", 7, &options,
        FVM_FONT_SHAPE_NO_KERNING, &layout) == FVM_OK &&
        fvm_text_layout_line_unjustified_advance(layout, 0, &natural) == FVM_OK &&
        fabs(natural - 60) < 0.02 &&
        fvm_text_layout_line(layout, 0, &line) == FVM_OK &&
        line.byte_end == 4 && fabs(line.advance - 90) < 0.02 &&
        fvm_text_layout_line(layout, 1, &line) == FVM_OK &&
        line.byte_start == 4 && fabs(line.advance - last) < 0.02 &&
        fvm_text_layout_line_unjustified_advance(layout, 1, &natural) == FVM_OK &&
        fabs(natural - 60) < 0.02 &&
        fvm_text_layout_glyph(layout, 6, &glyph) == FVM_OK &&
        fabs(glyph.x - (last - 24)) < 0.02 &&
        fvm_text_layout_line_unjustified_advance(layout, 2, &natural) == FVM_INVALID_ARGUMENT &&
        fabs(natural - 60) < 0.02;
    fvm_text_layout_destroy(layout);
    return passed;
}


/* EN: Public JUSTIFY still leaves every paragraph-final line natural,
 * unlike FTE's block-scoped allButLast. Borrow font; own/release layout.
 * RU: Публичный JUSTIFY сохраняет естественную ширину конца каждого абзаца,
 * в отличие от allButLast блока FTE. Заимствует font; владеет раскладкой. */
static int check_paragraphs(FVM_Font *font)
{
    FVM_TextLayoutOptions options = {90, 0, FVM_TEXT_LTR, FVM_TEXT_ALIGN_JUSTIFY, "en"};
    FVM_TextLayout *layout = 0;
    FVM_TextLayoutLine first, last;
    int passed = fvm_text_layout_create_configured(font, "A V\nA V", 7, &options,
        FVM_FONT_SHAPE_NO_KERNING, &layout) == FVM_OK &&
        fvm_text_layout_line(layout, 0, &first) == FVM_OK &&
        first.byte_next == 4 && first.advance == 60 &&
        fvm_text_layout_line(layout, 1, &last) == FVM_OK && last.advance == 60;
    fvm_text_layout_destroy(layout);
    return passed;
}

#endif


/* EN: Run both modes when fonts exist and verify failure output in all profiles.
 * RU: Проверить оба режима при наличии шрифтов и выход при ошибке во всех профилях.
 */
int main(void)
{
    double natural = 99;
    if (fvm_text_layout_line_unjustified_advance(0, 0, &natural) != FVM_INVALID_ARGUMENT ||
        natural != 99)
    {
        fprintf(stderr, "Invalid natural width query mutated output\n");
        return 1;
    }
#ifdef FVM_HAS_FONTS
    {
        FVM_Font *font = 0;
        int passed;
        if (fvm_font_read(fvm_test_font, sizeof(fvm_test_font), 0, 40, &font) != FVM_OK)
        {
            return 1;
        }
        passed = check_lines(font, FVM_TEXT_ALIGN_JUSTIFY, 60) &&
            check_lines(font, FVM_TEXT_ALIGN_JUSTIFY_ALL, 90) && check_paragraphs(font);
        fvm_font_destroy(font);
        if (!passed)
        {
            fprintf(stderr, "Natural or justified line geometry mismatch\n");
            return 1;
        }
    }
#endif
    return 0;
}
