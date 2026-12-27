/* FlashVM: Public embedding API declarations: text layout.
 * File: include/flashvm/text_layout.h.
 */

#ifndef FLASHVM_TEXT_LAYOUT_H
/* Define FLASHVM TEXT LAYOUT H constant or compilation switch. */
#define FLASHVM_TEXT_LAYOUT_H
#include "flashvm/font.h"
#ifdef __cplusplus
extern "C"
{
#endif
/* Bound the borrowed custom tab table for synchronous layout. */
#define FVM_TEXT_LAYOUT_MAX_TAB_STOPS 64U
/* Horizontal, single-font layout. Whitespace is preserved. Width zero disables
     * wrapping; an indivisible oversized grapheme is allowed to exceed the width.
     * START follows the resolved paragraph direction. Coordinates are x right/y down. */
typedef struct FVM_TextLayout FVM_TextLayout;


/* Define FVM_TextAlignment enum and its representation. */
typedef enum FVM_TextAlignment
{
    FVM_TEXT_ALIGN_LEFT /* Text alignment: left. */,
    FVM_TEXT_ALIGN_CENTER /* Text alignment: center. */,
    FVM_TEXT_ALIGN_RIGHT /* Text alignment: right. */,
    FVM_TEXT_ALIGN_START /* Text alignment: start. */,
    FVM_TEXT_ALIGN_JUSTIFY,     /* LTR interword expansion on nonfinal wrapped lines. */
    FVM_TEXT_ALIGN_JUSTIFY_ALL /* LTR interword expansion including final line. */
} FVM_TextAlignment;


/* Define FVM_TextLayoutOptions struct and its representation. */
typedef struct FVM_TextLayoutOptions
{
    double max_width /* Width constraint used to choose line breaks. */,
        line_height;             /* Recommended or configured distance between baselines. */
    FVM_TextDirection direction; /* Direction of text or a recognized gesture. */
    FVM_TextAlignment alignment; /* Requested horizontal text alignment. */
    const char *language;        /* Language tag used for shaping or line breaking. */
} FVM_TextLayoutOptions;


/* Define FVM_TextLayoutLine struct and its representation. */
typedef struct FVM_TextLayoutLine
{
    size_t byte_start /* First input byte offset of this span. */,
        byte_end /* Input byte offset past the end of this span. */,
        byte_next;   /* Input byte offset where the next span starts. */
    size_t glyph_start /* Index of the first glyph in this span. */,
        glyph_count; /* Number of glyph entries. */
    double x /* Horizontal coordinate. */,
        baseline /* Vertical coordinate of the line baseline. */,
        advance;                 /* Logical pen advance. */
    FVM_TextDirection direction; /* Direction of text or a recognized gesture. */
} FVM_TextLayoutLine;


/* Define FVM_TextLayoutGlyph struct and its representation. */
typedef struct FVM_TextLayoutGlyph
{
    FVM_ShapedGlyph shaped;                   /* Shaped glyph run owned by the layout. */
    double x /* Horizontal coordinate. */, y; /* Vertical coordinate. */
    size_t line;                              /* Source line number associated with this entry. */
    unsigned char bidi_level;                 /* Resolved bidirectional embedding level. */
} FVM_TextLayoutGlyph;


/* Define FVM_TextLayoutMetrics struct and its representation. */
typedef struct FVM_TextLayoutMetrics
{
    double advance_width /* Logical horizontal advance of the text. */,
        height;         /* Vertical extent in the API coordinate system. */
    FVM_PathBounds ink; /* Geometric bounds of the glyph outlines. */
    size_t line_count /* Number of laid-out lines. */,
        glyph_count;    /* Number of glyph entries. */
} FVM_TextLayoutMetrics;

/* JUSTIFY currently accepts LTR paragraphs with unambiguous U+0020 glyphs.
     * It trims trailing U+0020 advances, expands internal spaces on nonfinal
     * wrapped lines and leaves final/hard-ended lines at natural width. Leading
     * spaces retain their advances; no-gap and oversized lines are not stretched.
     * Other alignment values preserve their existing whitespace semantics.
     * Unsupported bidi/space clusters clear out and return UNSUPPORTED. */
/* Options NULL selects unlimited width, natural line height, AUTO/START.
     * Owns glyph outlines and metadata: font, input and options may then be freed.
     * Limits: 4096 Unicode scalars / 16384 bytes, 1,000,000 trial-shaped scalars;
     * complexity overflow, tab stops and discretionary soft hyphens -> UNSUPPORTED.
     * CRLF is one separator; CR/LF/VT/FF/NEL/LS/PS create hard lines, including empty
     * trailing lines. Clusters and line byte ranges refer to the original UTF-8.
     * On failure, *out is NULL. No fonts profile -> UNSUPPORTED. */


/* Create text layout. */
FVM_API FVM_Result fvm_text_layout_create(FVM_Font *, const char *, size_t,
                                          const FVM_TextLayoutOptions *, FVM_TextLayout **out);


/* Destroy text layout. */
FVM_API void fvm_text_layout_destroy(FVM_TextLayout *);


/* Like text_layout_create, with the font shaping feature flags applied consistently
     * during wrapping and final placement/path export. Zero preserves the legacy API.
     * Unknown flags are INVALID_ARGUMENT; failures clear out. Layout owns copied glyphs
     * and paths and may outlive the borrowed font. Font/thread/GC restrictions match create. */
FVM_API FVM_Result fvm_text_layout_create_configured(FVM_Font *, const char *, size_t,
                                                     const FVM_TextLayoutOptions *, unsigned int flags,
                                                     FVM_TextLayout **out);


/* Configured layout with signed extra pixels after each supported character,
     * including the final character of each line. Finite spacing in [-4096,4096].
     * Zero exactly preserves configured shaping. Nonzero spacing currently requires
     * one glyph per scalar with unique clusters, and nonnegative adjusted advances.
     * Nonzero spacing disables optional liga/clig substitutions; required ligatures
     * and ambiguous combining clusters still return UNSUPPORTED. Wrapping, alignment,
     * glyph advances and exported paths use the same spacing. Failures clear out.
     * Font/input/options are borrowed only for the call; owned layout outlives them.
     * No VM or GC state; a mutable font handle requires caller serialization.
     * Invalid spacing/flags -> INVALID_ARGUMENT, allocation failure -> OUT_OF_MEMORY;
     * NO_FONTS validates spacing/flags then returns UNSUPPORTED. */
FVM_API FVM_Result fvm_text_layout_create_spaced(FVM_Font *, const char *, size_t,
                                                 const FVM_TextLayoutOptions *, unsigned int flags,
                                                 double letter_spacing, FVM_TextLayout **out);


/* Spaced layout with a signed first-line offset for every nonempty hard paragraph.
     * Finite indent in [-4096,4096] native pixels; fractional values are accepted here.
     * Nonzero indent requires LTR paragraphs with bidi levels zero; otherwise UNSUPPORTED.
     * Wrapping/alignment use width-indent on the first line only, clamped to 1/64px.
     * Subsequent lines use the original width; empty paragraphs have no offset.
     * Line.x/glyph positions/paths include indent; line.advance excludes it.
     * Metrics.advance_width is max(0, line.advance + first-line indent), without
     * alignment padding. A negative indent may place owned paths at negative x.
     * Zero exactly preserves spaced layout. Font/input/options borrowed during call;
     * output independently owns glyphs/paths and is destroyed by text_layout_destroy.
     * No VM/GC state; serialize mutable font access; immutable layout readers may run
     * concurrently. Invalid indent/spacing/flags/options -> INVALID_ARGUMENT;
     * bidi/complexity/extent limits -> UNSUPPORTED; allocation failure -> OUT_OF_MEMORY.
     * Every failure clears out. NO_FONTS validates indent/spacing/flags only and
     * returns UNSUPPORTED. Other shaping/byte/ownership limits match spaced layout. */
FVM_API FVM_Result fvm_text_layout_create_indented(FVM_Font *, const char *, size_t,
                                                   const FVM_TextLayoutOptions *, unsigned int flags,
                                                   double letter_spacing, double first_line_indent,
                                                   FVM_TextLayout **out);


/* Indented layout with explicit increasing custom tab stops, measured from the
     * unaligned paragraph content origin. Borrow stops[0..count) only during this call;
     * 0..64 finite strictly increasing positions in [0,1000000], NULL only if count=0.
     * Count zero exactly preserves indented layout, including unsupported ASCII tabs.
     * Custom U+0009 advances to the first stop strictly beyond the current pen,
     * including first-line indent and prior tracking; it receives no extra tracking.
     * Tables restart on each visual line. Exhausted stops may force wrapping;
     * an unrepresentable first tab returns UNSUPPORTED. No implicit repeating stops.
     * Tab paragraphs currently require LTR levels zero and reject JUSTIFY.
     * Each tab retains a source cluster and a synthetic glyph-0 record with empty
     * outline and real advance. Word shaping remains unchanged across other segments.
     * Lifetime/thread/GC, spacing/indent/byte bounds and owned output match indented.
     * Invalid table/count/geometry -> INVALID_ARGUMENT; unsupported layout -> UNSUPPORTED;
     * allocation failure -> OUT_OF_MEMORY. Failures clear out. NO_FONTS validates
     * table/flags/spacing/indent, then returns UNSUPPORTED without reading text/options. */
FVM_API FVM_Result fvm_text_layout_create_tabbed(FVM_Font *, const char *, size_t,
                                                 const FVM_TextLayoutOptions *, unsigned int flags,
                                                 double letter_spacing, double first_line_indent,
                                                 const double *stops, size_t count, FVM_TextLayout **out);


/* Like create_tabbed, but U+0009 selects the first positive multiple of
     * period strictly beyond the logical pen (including indent/tracking).
     * Finite period must be in (0,1000000]. Stops restart on each visual line.
     * No stop table is allocated; glyph/work/extent limits still apply.
     * Actual tabs require LTR level zero and non-JUSTIFY. Borrow all inputs
     * synchronously; owned output and independent paths use normal destructors.
     * Serialize mutable font access; no VM/GC. Invalid input -> INVALID_ARGUMENT,
     * unavailable shaping/extent -> UNSUPPORTED, allocation -> OUT_OF_MEMORY.
     * out is required and cleared. NO_FONTS validates period/flags/spacing/indent
     * then UNSUPPORTED without inspecting font/text/options. Existing ABI intact. */
FVM_API FVM_Result fvm_text_layout_create_periodic(FVM_Font *font, const char *text, size_t size,
                                                   const FVM_TextLayoutOptions *options, unsigned int flags, double spacing, double indent,
                                                   double period, FVM_TextLayout **out);


/* Implement text layout metrics for this subsystem. */
FVM_API FVM_Result fvm_text_layout_metrics(const FVM_TextLayout *, FVM_TextLayoutMetrics *);


/* Implement text layout line for this subsystem. */
FVM_API FVM_Result fvm_text_layout_line(const FVM_TextLayout *, size_t, FVM_TextLayoutLine *);

/* EN: Return the natural logical width of line index in pixels, before interword
 * expansion. When justification trims trailing spaces, the natural width excludes
 * them. Nonjustified lines return their regular advance. The immutable layout
 * stays borrowed; bad index or null argument leaves out unchanged.
 * RU: Вернуть естественную логическую ширину строки index в пикселях до
 * растяжения пробелов. При выравнивании конечные пробелы не учитываются.
 * Без выравнивания возвращается обычное advance. Раскладка заимствуется;
 * неверный индекс или null оставляет out неизменным. */
FVM_Result fvm_text_layout_line_unjustified_advance(const FVM_TextLayout *layout,
    size_t index, double *out);



/* Implement text layout glyph for this subsystem. */
FVM_API FVM_Result fvm_text_layout_glyph(const FVM_TextLayout *, size_t, FVM_TextLayoutGlyph *);
/* Return independent editable paths. Glyph paths include final positioning.
     * To select a word, use original byte clusters and append its glyph paths. */


/* Implement text layout path for this subsystem. */
FVM_API FVM_Result fvm_text_layout_path(const FVM_TextLayout *, FVM_Path **out);


/* Return an independently owned rectangular underline for one placed line.
     * center_y is relative to baseline; positive thickness is the full bar height.
     * Accept finite center/thickness within +/-1,000,000 / (0,1,000,000] pixels.
     * Spans the full logical line advance, including whitespace/tracking; zero
     * advance gives an owned empty path. Glyph outlines and layout metrics stay unchanged.
     * Bar winding matches nondegenerate layout glyphs for nonzero compound filling;
     * conflicting glyph orientations return UNSUPPORTED. Even-odd fill is not a union.
     * Borrow layout only for this call; output can outlive layout/font. No VM/GC;
     * immutable layout readers may run concurrently. Missing layout/output, invalid
     * index/geometry -> INVALID_ARGUMENT; allocation failure -> OUT_OF_MEMORY.
     * All failures clear out. Caller destroys the returned path. */
FVM_API FVM_Result fvm_text_layout_line_underline_path(const FVM_TextLayout *, size_t line,
                                                       double center_y, double thickness, FVM_Path **out);


/* Implement text layout glyph path for this subsystem. */
FVM_API FVM_Result fvm_text_layout_glyph_path(const FVM_TextLayout *, size_t, FVM_Path **out);
#ifdef __cplusplus
}
#endif
#endif
