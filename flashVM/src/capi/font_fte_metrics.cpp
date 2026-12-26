/* Copyright (c) 2026 bhgv
 * EN: Convert OpenType design metrics without rendering or guessed decorations.
 * RU: Преобразовать метрики OpenType без отрисовки или вымышленных оформлений.
 */
#include "font_fte_metrics.h"
#include "font_face.hpp"
#include <limits>

#ifdef FVM_HAS_FONTS
#include FT_TRUETYPE_TABLES_H
#endif


/* EN/RU: Contract in font_fte_metrics.h. / Контракт в font_fte_metrics.h. */
extern "C" FVM_Result fvm_font_fte_metrics(const FVM_Font *font, double pixels,
    FVM_FTEFontMetrics *out)
{
    if (!out || !(pixels >= 0 && pixels <= 4096))
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifndef FVM_HAS_FONTS
    (void)font;
    return FVM_UNSUPPORTED;
#else
    if (!font)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FT_Face face = font->face;
    if (!FT_IS_SCALABLE(face) || !face->units_per_EM)
    {
        return FVM_UNSUPPORTED;
    }
    const double units = face->units_per_EM;
    const double scale = pixels / units;
    const double unknown = std::numeric_limits<double>::quiet_NaN();
    FVM_FTEFontMetrics metrics;
    /* EN: Anchor a design em square at the face ascender, relative to the Roman baseline.
     * RU: Привязать проектный квадрат em к высоте ascender относительно базовой линии. */
    metrics.em_y = -face->ascender * scale;
    metrics.em_size = pixels;
    metrics.strikethrough_offset = unknown;
    metrics.strikethrough_size = unknown;
    metrics.underline_offset = unknown;
    metrics.underline_size = unknown;
    metrics.subscript_offset = unknown;
    metrics.subscript_scale = unknown;
    metrics.superscript_offset = unknown;
    metrics.superscript_scale = unknown;
    metrics.line_gap = (face->height - face->ascender + face->descender) * scale;
    if (face->underline_thickness > 0)
    {
        metrics.underline_offset = -face->underline_position * scale;
        metrics.underline_size = face->underline_thickness * scale;
    }
    const TT_OS2 *os2 = (const TT_OS2 *)FT_Get_Sfnt_Table(face, ft_sfnt_os2);
    if (os2 && os2->version != 0xffffU)
    {
        if (os2->yStrikeoutSize > 0)
        {
            metrics.strikethrough_offset = -os2->yStrikeoutPosition * scale;
            metrics.strikethrough_size = os2->yStrikeoutSize * scale;
        }
        if (os2->ySubscriptYSize > 0)
        {
            metrics.subscript_offset = os2->ySubscriptYOffset * scale;
            metrics.subscript_scale = os2->ySubscriptYSize / units;
        }
        if (os2->ySuperscriptYSize > 0)
        {
            metrics.superscript_offset = -os2->ySuperscriptYOffset * scale;
            metrics.superscript_scale = os2->ySuperscriptYSize / units;
        }
        metrics.line_gap = os2->sTypoLineGap * scale;
    }
    *out = metrics;
    return FVM_OK;
#endif
}
