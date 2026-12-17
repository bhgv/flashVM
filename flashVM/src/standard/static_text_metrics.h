/* Copyright (c) 2026 bhgv
 * EN: Share the private SWF text metrics graph between the importer and TextSnapshot.
 * RU: Согласовать закрытый граф метрик SWF между импортом и TextSnapshot.
 */
#ifndef FVM_STATIC_TEXT_METRICS_H
#define FVM_STATIC_TEXT_METRICS_H

#define FVM_STATIC_TEXT_METRICS "static_text_metrics" /* Optional authored metrics on a text symbol. */
#define FVM_STATIC_TEXT_MATRIX 0U /* Text-space affine matrix stored in the definition graph. */
#define FVM_STATIC_TEXT_GLYPHS 1U /* Ordered glyph metrics excluding line delimiters. */
#define FVM_STATIC_TEXT_GLYPH_X 0U /* Glyph's text-space pen position, in pixels. */
#define FVM_STATIC_TEXT_GLYPH_Y 1U /* Glyph's text-space baseline, in pixels. */
#define FVM_STATIC_TEXT_GLYPH_HEIGHT 2U /* Authored text size, in pixels. */
#define FVM_STATIC_TEXT_GLYPH_ADVANCE 3U /* Signed next-pen delta, in pixels. */
#define FVM_STATIC_TEXT_GLYPH_COLOR 4U /* Straight ARGB authored text color. */
#define FVM_STATIC_TEXT_GLYPH_INDEX 5U /* Zero-based glyph order within a text record. */
#define FVM_STATIC_TEXT_GLYPH_FONT 6U /* Counted face name from the embedded font. */
#define FVM_STATIC_TEXT_GLYPH_TOP 7U /* Optional layout top relative to the baseline. */
#define FVM_STATIC_TEXT_GLYPH_BOTTOM 8U /* Optional layout bottom relative to the baseline. */
#endif
