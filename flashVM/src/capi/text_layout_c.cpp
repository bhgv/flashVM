/* Copyright (c) 2026 bhgv
 * EN: FlashVM text layout entry points and ordered implementation modules.
 * RU: Входы раскладки текста FlashVM и упорядоченные модули реализации.
 */

#include "flashvm/text_layout.h"
#include "font_internal.hpp"
#include "text_layout_constants.h"
#include "text_layout_tab_grid.hpp"
#include "text_layout_internal.hpp"
#include "../details/vector.hpp"
#include "../../ports/channel_sync.h"
#include <cstring>
#include <new>
#include <cmath>


#include "text_layout_snapshot.inc"


#ifdef FVM_HAS_FONTS
#include "linebreak.h"
#include "graphemebreak.h"
#include "fribidi.h"


#include "text_layout_paragraph.inc"

#include "text_layout_shape.inc"

#include "text_layout_justify.inc"


#include "text_layout_lines.inc"

#include "text_layout_create.inc"
#else

/* EN: Validate layout arguments in a profile without fonts.
 * RU: Проверить аргументы раскладки в профиле без шрифтов. */
static FVM_Result create_tabs(FVM_Font *,
                              const char *,
                              size_t,
                              const FVM_TextLayoutOptions *,
                              unsigned int flags,
                              double spacing,
                              double indent,
                              const double *stops,
                              size_t stop_count,
                              double period,
                              FVM_TextLayout **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return !(period >= 0 && period <= FVM_TEXT_LAYOUT_MAX_EXTENT) || !valid_tab_stops(stops, stop_count) ||
                   (flags & ~FVM_FONT_SHAPE_FLAGS) ||
                   !(spacing >= -FVM_TEXT_LAYOUT_MAX_SPACING && spacing <= FVM_TEXT_LAYOUT_MAX_SPACING) ||
                   !(indent >= -FVM_TEXT_LAYOUT_MAX_INDENT && indent <= FVM_TEXT_LAYOUT_MAX_INDENT)
               ? FVM_INVALID_ARGUMENT
               : FVM_UNSUPPORTED;
}
#endif


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
FVM_Result fvm_text_layout_create_spans(const FVM_TextLayoutFaceSpan *spans, size_t count, const char *text,
    size_t size, const FVM_TextLayoutOptions *options, unsigned int flags, double spacing, double leading,
    double indent, const double *stops, size_t stop_count, double period, FVM_TextLayout **out,
    const fvm_detail::vector<FVM_TextLayoutImage> *images, const FVM_TextTabAlignment *alignments, bool justify_block)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
#ifdef FVM_HAS_FONTS
    if (!spans || !count || spans[count - 1].last != size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return create_tabs(spans[0].font, text, size, options, flags, spacing, indent, stops, stop_count, period,
        out, spans, count, leading, images, alignments, justify_block);
#else
    (void)spans;
    (void)count;
    (void)text;
    (void)size;
    (void)options;
    (void)flags;
    (void)spacing;
    (void)leading;
    (void)indent;
    (void)stops;
    (void)stop_count;
    (void)period;
    (void)images;
    (void)alignments;
    (void)justify_block;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
const fvm_detail::vector<FVM_TextLayoutImage> &fvm_text_layout_images(const FVM_TextLayout &layout)
{
    return layout.images;
}


/* EN/RU: Contract in text_layout_internal.hpp. / Контракт в text_layout_internal.hpp. */
FVM_Result fvm_text_layout_create_grid(FVM_Font *font, const char *text, size_t size,
    const FVM_TextLayoutOptions *options, unsigned int flags, const double *stops,
    size_t count, double period, FVM_TextLayout **out, const FVM_TextTabAlignment *alignments, bool justify_block)
{
#ifdef FVM_HAS_FONTS
    return create_tabs(font, text, size, options, flags, 0, 0, stops, count, period, out,
        0, 0, 0, 0, alignments, justify_block);
#else
    (void)alignments;
    (void)justify_block;
    return create_tabs(font, text, size, options, flags, 0, 0, stops, count, period, out);
#endif
}


/* EN/RU: Contract in text_layout_internal.hpp. / Контракт в text_layout_internal.hpp. */
FVM_Result fvm_text_layout_create_grid_line(FVM_Font *font, const char *text, size_t size,
    size_t byte_start, const FVM_TextLayoutOptions *options, unsigned int flags,
    const double *stops, size_t count, double period, FVM_TextLayout **out,
    const FVM_TextTabAlignment *alignments, bool justify_block)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (byte_start >= size)
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_HAS_FONTS
    return create_tabs(font, text, size, options, flags, 0, 0, stops, count, period, out,
        0, 0, 0, 0, alignments, justify_block, byte_start, true);
#else
    (void)alignments;
    (void)justify_block;
    return create_tabs(font, text, size, options, flags, 0, 0, stops, count, period, out);
#endif
}


/* EN/RU: Contract in text_layout_internal.hpp. / Контракт в text_layout_internal.hpp. */
FVM_Result fvm_text_layout_create_spans_line(const FVM_TextLayoutFaceSpan *spans, size_t span_count,
    const char *text, size_t size, size_t byte_start, const FVM_TextLayoutOptions *options,
    unsigned int flags, double leading, const double *stops, size_t count, double period,
    FVM_TextLayout **out, const FVM_TextTabAlignment *alignments, bool justify_block)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (byte_start >= size || !spans || !span_count || spans[span_count - 1].last != size)
    {
        return FVM_INVALID_ARGUMENT;
    }
#ifdef FVM_HAS_FONTS
    size_t previous = 0;
    for (size_t i = 0; i < span_count; ++i)
    {
        if (!spans[i].font || spans[i].last <= previous)
        {
            return FVM_INVALID_ARGUMENT;
        }
        previous = spans[i].last;
    }
    return create_tabs(spans[0].font, text, size, options, flags, 0, 0, stops, count, period,
        out, spans, span_count, leading, 0, alignments, justify_block, byte_start, true);
#else
    (void)text;
    (void)options;
    (void)flags;
    (void)leading;
    (void)stops;
    (void)count;
    (void)period;
    (void)alignments;
    (void)justify_block;
    return FVM_UNSUPPORTED;
#endif
}


/* Explicit tables retain their bounded, nonrepeating historical contract. */
extern "C" FVM_Result fvm_text_layout_create_tabbed(FVM_Font *font,
                                                    const char *text,
                                                    size_t size,
                                                    const FVM_TextLayoutOptions *options,
                                                    unsigned int flags,
                                                    double spacing,
                                                    double indent,
                                                    const double *stops,
                                                    size_t stop_count,
                                                    FVM_TextLayout **out)
{
    return create_tabs(font, text, size, options, flags, spacing, indent, stops, stop_count, 0, out);
}


/* Construct repeated positive stops arithmetically, without a finite table limit. */
extern "C" FVM_Result fvm_text_layout_create_periodic(FVM_Font *font,
                                                      const char *text,
                                                      size_t size,
                                                      const FVM_TextLayoutOptions *options,
                                                      unsigned int flags,
                                                      double spacing,
                                                      double indent,
                                                      double period,
                                                      FVM_TextLayout **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!(period > 0 && period <= FVM_TEXT_LAYOUT_MAX_EXTENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return create_tabs(font, text, size, options, flags, spacing, indent, 0, 0, period, out);
}


/* Preserve the existing indented ABI through an empty custom table. */
extern "C" FVM_Result fvm_text_layout_create_indented(FVM_Font *font,
                                                      const char *text,
                                                      size_t size,
                                                      const FVM_TextLayoutOptions *options,
                                                      unsigned int flags,
                                                      double spacing,
                                                      double indent,
                                                      FVM_TextLayout **out)
{
    return fvm_text_layout_create_tabbed(font, text, size, options, flags, spacing, indent, 0, 0, out);
}


/* Preserve all existing spaced callers through the zero-indent path. */
extern "C" FVM_Result fvm_text_layout_create_spaced(FVM_Font *font,
                                                    const char *text,
                                                    size_t size,
                                                    const FVM_TextLayoutOptions *options,
                                                    unsigned int flags,
                                                    double spacing,
                                                    FVM_TextLayout **out)
{
    return fvm_text_layout_create_indented(font, text, size, options, flags, spacing, 0, out);
}


/* Preserve native callers' default HarfBuzz behavior without changing any option layout. */
extern "C" FVM_Result fvm_text_layout_create(
    FVM_Font *font, const char *text, size_t size, const FVM_TextLayoutOptions *options, FVM_TextLayout **out)
{
    return fvm_text_layout_create_configured(font, text, size, options, 0, out);
}


/* Keep the legacy configured ABI and its zero-spacing shaping behavior unchanged. */
extern "C" FVM_Result fvm_text_layout_create_configured(FVM_Font *font,
                                                        const char *text,
                                                        size_t size,
                                                        const FVM_TextLayoutOptions *options,
                                                        unsigned int flags,
                                                        FVM_TextLayout **out)
{
    return fvm_text_layout_create_spaced(font, text, size, options, flags, 0, out);
}
