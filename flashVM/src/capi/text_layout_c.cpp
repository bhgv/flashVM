/* FlashVM: C embedding API: text layout.
 * File: src/capi/text_layout_c.cpp.
 */

#include "flashvm/text_layout.h"
#include "font_internal.hpp"
#include "text_layout_constants.h"
#include "text_layout_internal.hpp"
#include "../details/vector.hpp"
#include <cstring>
#include <new>
#include <cmath>


/* Define FVM_TextLayout struct and its representation. */
struct FVM_TextLayout
{
    fvm_detail::vector<FVM_TextLayoutLine> lines;
    fvm_detail::vector<FVM_TextLayoutGlyph> glyphs;
    fvm_detail::vector<FVM_Path *> outlines;
    FVM_TextLayoutMetrics metrics;
    FVM_Path *path;
    int underline_winding;   /* Immutable aggregate font-outline direction after construction. */
    bool underline_conflict; /* Reject bars when nondegenerate glyph directions disagree. */


    /* Initialize Text Layout and its owned state. */
    FVM_TextLayout() : path(0), underline_winding(FVM_TEXT_LAYOUT_WINDING_NONE), underline_conflict(false)
    {
        std::memset(&metrics, 0, sizeof(metrics));
    }


    /* Release the resources owned by this FVM_TextLayout instance. */
    ~FVM_TextLayout()
    {
        for (size_t i = 0; i < outlines.size(); ++i)
        {
            fvm_path_destroy(outlines[i]);
        }
        fvm_path_destroy(path);
    }
};


/* Small ownership guards keep partial layout failures and allocation exceptions
 * from leaking a glyph, shaping buffer or unfinished result. */
/* Define PathOwner struct and its representation. */
struct PathOwner
{
    FVM_Path *value;


    /* Initialize Path Owner and its owned state. */
    PathOwner() : value(0)
    {
    }


    /* Release the resources owned by this PathOwner instance. */
    ~PathOwner()
    {
        fvm_path_destroy(value);
    }

  private:

    /* Initialize Path Owner and its owned state. */
    PathOwner(const PathOwner &);
    PathOwner &operator=(const PathOwner &);
};


/* Copy path. */
static FVM_Result copy_path(const FVM_Path *source, const FVM_Affine *matrix, FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    *out = 0;
    PathOwner copy;
    FVM_Result result = fvm_path_create(&copy.value);
    if (result == FVM_OK)
    {
        result = fvm_path_append(copy.value, source, matrix);
    }
    if (result == FVM_OK)
    {
        *out = copy.value;
        copy.value = 0;
    }
    return result;
}


/* Destroy text layout. */
extern "C" void fvm_text_layout_destroy(FVM_TextLayout *layout)
{
    delete layout;
}


/* Compute and return text layout metrics. */
extern "C" FVM_Result fvm_text_layout_metrics(const FVM_TextLayout *layout, FVM_TextLayoutMetrics *out)
{
    if (!layout || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = layout->metrics;
    return FVM_OK;
}


/* Compute and return text layout line. */
extern "C" FVM_Result fvm_text_layout_line(const FVM_TextLayout *layout, size_t index, FVM_TextLayoutLine *out)
{
    if (!layout || !out || index >= layout->lines.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = layout->lines[index];
    return FVM_OK;
}


/* Compute and return text layout glyph. */
extern "C" FVM_Result fvm_text_layout_glyph(const FVM_TextLayout *layout, size_t index, FVM_TextLayoutGlyph *out)
{
    if (!layout || !out || index >= layout->glyphs.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = layout->glyphs[index];
    return FVM_OK;
}


/* Compute and return text layout path. */
extern "C" FVM_Result fvm_text_layout_path(const FVM_TextLayout *layout, FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return layout ? copy_path(layout->path, 0, out) : FVM_INVALID_ARGUMENT;
}


/* Compute and return text layout glyph path. */
extern "C" FVM_Result fvm_text_layout_glyph_path(const FVM_TextLayout *layout, size_t index, FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!layout || index >= layout->glyphs.size())
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    const FVM_TextLayoutGlyph &g = layout->glyphs[index];
    FVM_Affine matrix = {1, 0, 0, 1, g.x, g.y};
    return copy_path(layout->outlines[index], &matrix, out);
}


/* EN/RU: See text_layout_internal.hpp. / См. text_layout_internal.hpp. */
FVM_Result fvm_text_layout_append_glyph(const FVM_TextLayout *layout, size_t index, double x, double y,
    const FVM_PathBounds *clip, FVM_Path *path)
{
    if (!layout || index >= layout->glyphs.size() || !path)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Path *outline = layout->outlines[index];
    if (!fvm_path_count(outline))
    {
        return FVM_OK;
    }
    const FVM_TextLayoutGlyph &glyph = layout->glyphs[index];
    const FVM_Affine place = {1, 0, 0, 1, glyph.x + x, glyph.y + y};
    if (clip)
    {
        FVM_PathBounds ink;
        const FVM_Result status = fvm_path_bounds(outline, &ink);
        if (status != FVM_OK)
        {
            return status;
        }
        if (ink.x_max + place.x0 <= clip->x_min || ink.y_max + place.y0 <= clip->y_min ||
            ink.x_min + place.x0 >= clip->x_max || ink.y_min + place.y0 >= clip->y_max)
        {
            return FVM_OK;
        }
    }
    return fvm_path_append(path, outline, &place);
}


/* Reject ambiguous tables before shaping; all borrowed storage is consumed synchronously. */
static bool valid_tab_stops(const double *stops, size_t count)
{
    if (count > FVM_TEXT_LAYOUT_MAX_TAB_STOPS || (!stops && count))
    {
        return false;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (!(stops[i] >= 0 && stops[i] <= FVM_TEXT_LAYOUT_MAX_EXTENT) || (i && stops[i] <= stops[i - 1]))
        {
            return false;
        }
    }
    return true;
}

#ifdef FVM_HAS_FONTS


/* Capture control-polygon winding once while building owned glyph outlines.
 * The immutable layout then shares one direction across ink and whitespace lines,
 * avoiding repeated full-glyph scans for every exported underline bar. */
static FVM_Result outline_underline_direction(const FVM_Path *outline, int &direction)
{
    direction = FVM_TEXT_LAYOUT_WINDING_NONE;
    double area = 0, first_x = 0, first_y = 0, previous_x = 0, previous_y = 0;
    bool open = false;
    for (size_t i = 0; i < fvm_path_count(outline); ++i)
    {
        FVM_PathCommand command;
        FVM_Result result = fvm_path_get(outline, i, &command);
        if (result != FVM_OK)
        {
            return result;
        }
        if (command.verb == FVM_PATH_MOVE)
        {
            if (open)
            {
                area += previous_x * first_y - first_x * previous_y;
            }
            first_x = previous_x = command.x[0];
            first_y = previous_y = command.y[0];
            open = true;
        }
        else if (command.verb == FVM_PATH_CLOSE)
        {
            if (open)
            {
                area += previous_x * first_y - first_x * previous_y;
            }
            open = false;
        }
        else
        {
            unsigned points = command.verb == FVM_PATH_CUBIC       ? FVM_TEXT_LAYOUT_CUBIC_POINTS
                              : command.verb == FVM_PATH_QUADRATIC ? FVM_TEXT_LAYOUT_QUADRATIC_POINTS
                                                                   : FVM_TEXT_LAYOUT_LINE_POINTS;
            for (unsigned point = 0; point < points; ++point)
            {
                area += previous_x * command.y[point] - command.x[point] * previous_y;
                previous_x = command.x[point];
                previous_y = command.y[point];
            }
        }
    }
    if (open)
    {
        area += previous_x * first_y - first_x * previous_y;
    }
    if (area != 0)
    {
        direction = area < 0 ? FVM_TEXT_LAYOUT_WINDING_NEGATIVE : FVM_TEXT_LAYOUT_WINDING_POSITIVE;
    }
    return FVM_OK;
}
#endif


/* Copy a full logical-line underline into an owned path. The caller supplies
 * font-derived metrics so the immutable layout never retains a mutable font. */
extern "C" FVM_Result fvm_text_layout_line_underline_path(
    const FVM_TextLayout *layout, size_t index, double center, double thickness, FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!layout || index >= layout->lines.size() ||
        !(center >= -FVM_TEXT_LAYOUT_MAX_EXTENT && center <= FVM_TEXT_LAYOUT_MAX_EXTENT) ||
        !(thickness > 0 && thickness <= FVM_TEXT_LAYOUT_MAX_EXTENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_TextLayoutLine &line = layout->lines[index];
    PathOwner result;
    FVM_Result status = fvm_path_create(&result.value);
    if (status != FVM_OK)
    {
        return status;
    }
    if (line.advance > 0)
    {
        double left = line.x, right = line.x + line.advance;
        double top = line.baseline + center - thickness / 2;
        double bottom = top + thickness;
        if (!(left >= -FVM_TEXT_LAYOUT_MAX_EXTENT && right <= FVM_TEXT_LAYOUT_MAX_EXTENT &&
              top >= -FVM_TEXT_LAYOUT_MAX_EXTENT && bottom <= FVM_TEXT_LAYOUT_MAX_EXTENT))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (layout->underline_conflict)
        {
            return FVM_UNSUPPORTED;
        }
        bool reverse = layout->underline_winding == FVM_TEXT_LAYOUT_WINDING_NEGATIVE;
        FVM_PathCommand commands[FVM_TEXT_LAYOUT_RECT_COMMANDS];
        std::memset(commands, 0, sizeof(commands));
        commands[0].verb = FVM_PATH_MOVE;
        commands[0].x[0] = left;
        commands[0].y[0] = top;
        commands[1].verb = FVM_PATH_LINE;
        commands[1].x[0] = reverse ? left : right;
        commands[1].y[0] = reverse ? bottom : top;
        commands[2].verb = FVM_PATH_LINE;
        commands[2].x[0] = right;
        commands[2].y[0] = bottom;
        commands[3].verb = FVM_PATH_LINE;
        commands[3].x[0] = reverse ? right : left;
        commands[3].y[0] = reverse ? top : bottom;
        commands[4].verb = FVM_PATH_CLOSE;
        for (size_t i = 0; i < FVM_TEXT_LAYOUT_RECT_COMMANDS; ++i)
        {
            status = fvm_path_add(result.value, commands + i);
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    *out = result.value;
    result.value = 0;
    return FVM_OK;
}

#ifdef FVM_HAS_FONTS
#include "linebreak.h"
#include "graphemebreak.h"
#include "fribidi.h"


/* Define RunOwner struct and its representation. */
struct RunOwner
{
    FVM_TextRun *value;


    /* Run Owner. */
    RunOwner() : value(0)
    {
    }


    /* Release the resources owned by this RunOwner instance. */
    ~RunOwner()
    {
        fvm_text_run_destroy(value);
    }

  private:

    /* Run Owner. */
    RunOwner(const RunOwner &);
    RunOwner &operator=(const RunOwner &);
};


/* Define LayoutOwner struct and its representation. */
struct LayoutOwner
{
    FVM_TextLayout *value;


    /* Initialize Layout Owner and its owned state. */
    LayoutOwner() : value(0)
    {
    }


    /* Release the resources owned by this LayoutOwner instance. */
    ~LayoutOwner()
    {
        delete value;
    }

  private:

    /* Initialize Layout Owner and its owned state. */
    LayoutOwner(const LayoutOwner &);
    LayoutOwner &operator=(const LayoutOwner &);
};

/* Define Paragraph struct and its representation. */
struct Paragraph
{
    fvm_detail::vector<FriBidiChar> chars;
    fvm_detail::vector<FriBidiCharType> types;
    fvm_detail::vector<FriBidiLevel> levels;
    fvm_detail::vector<hb_script_t> scripts;
    fvm_detail::vector<size_t> bytes;
    fvm_detail::vector<const FVM_TextLayoutFaceSpan *> faces; /* Optional logical font per scalar. */
    FriBidiParType base;
};

#include "text_layout_faces.inc"


/* Compute and return separator. */
static bool separator(unsigned int c)
{
    return fvm_text_layout_separator(c);
}

/* Strict decoder: rejects overlong sequences, surrogates and truncated scalars.
 * Byte boundaries are retained, never inferred from shaped glyph counts. */


/* Decode the current value. */
static FVM_Result decode(
    const char *text, size_t size, fvm_detail::vector<FriBidiChar> &chars, fvm_detail::vector<size_t> &bytes, bool tabs)
{
    if ((!text && size) || size > 16384)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned char *input = (const unsigned char *)text;
    for (size_t i = 0; i < size;)
    {
        bytes.push_back(i);
        unsigned int c = input[i++], following = 0, minimum = 0;
        if (c >= 0xc2 && c <= 0xdf)
        {
            c &= 31;
            following = 1;
            minimum = 0x80;
        }
        else if (c >= 0xe0 && c <= 0xef)
        {
            c &= 15;
            following = 2;
            minimum = 0x800;
        }
        else if (c >= 0xf0 && c <= 0xf4)
        {
            c &= 7;
            following = 3;
            minimum = 0x10000;
        }
        else if (c >= 0x80)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (following > size - i)
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (unsigned int n = 0; n < following; ++n)
        {
            unsigned int b = input[i++];
            if ((b & 0xc0) != 0x80)
            {
                return FVM_INVALID_ARGUMENT;
            }
            c = (c << 6) | (b & 63);
        }
        if (c < minimum || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if ((c == FVM_TEXT_LAYOUT_TAB && !tabs) || c == 0xad)
        {
            return FVM_UNSUPPORTED;
        }
        if (chars.size() == 4096)
        {
            return FVM_UNSUPPORTED;
        }
        chars.push_back(c);
    }
    bytes.push_back(size);
    return FVM_OK;
}


/* Compute and return weak script. */
static bool weak_script(hb_script_t script)
{
    return script == HB_SCRIPT_COMMON || script == HB_SCRIPT_INHERITED || script == HB_SCRIPT_UNKNOWN;
}


/* Initialize paragraph. */
static FVM_Result paragraph_init(Paragraph &p,
                                 const fvm_detail::vector<FriBidiChar> &chars,
                                 const fvm_detail::vector<size_t> &bytes,
                                 size_t start,
                                 size_t end,
                                 FVM_TextDirection direction)
{
    size_t count = end - start;

    /* Computation / Вычисление и обновление состояния. */
    p.chars.resize(count);
    p.types.resize(count);
    p.levels.resize(count);
    p.scripts.resize(count);
    p.bytes.resize(count + 1);

    /* Initialization / Инициализация локального состояния. */
    hb_unicode_funcs_t *unicode = hb_unicode_funcs_get_default();
    hb_script_t previous = HB_SCRIPT_COMMON;
    for (size_t i = 0; i < count; ++i)
    {
        p.chars[i] = chars[start + i];
        p.bytes[i] = bytes[start + i];
        hb_script_t script = hb_unicode_script(unicode, p.chars[i]);
        if (weak_script(script))
        {
            script = previous;
        }
        else
        {
            previous = script;
        }
        p.scripts[i] = script;
    }
    /* Leading neutrals inherit the following script. Interior neutrals keep the
     * preceding one. Bidi levels still split numbers and opposite-direction runs. */
    hb_script_t next = HB_SCRIPT_COMMON;
    for (size_t i = count; i > 0; --i)
    {
        if (weak_script(p.scripts[i - 1]))
        {
            p.scripts[i - 1] = next;
        }
        else
        {
            next = p.scripts[i - 1];
        }
    }

    /* Computation / Вычисление и обновление состояния. */
    p.bytes[count] = bytes[end];
    p.base = direction == FVM_TEXT_AUTO  ? FRIBIDI_PAR_ON
             : direction == FVM_TEXT_RTL ? FRIBIDI_PAR_RTL
                                         : FRIBIDI_PAR_LTR;
    if (!count)
    {
        if (direction == FVM_TEXT_AUTO)
        {
            p.base = FRIBIDI_PAR_LTR;
        }
        return FVM_OK;
    }
    fvm_detail::vector<FriBidiBracketType> brackets(count);


    /* Computation / Вычисление и обновление состояния. */
    fribidi_get_bidi_types(p.chars.begin(), (FriBidiStrIndex)count, p.types.begin());
    fribidi_get_bracket_types(p.chars.begin(), (FriBidiStrIndex)count, p.types.begin(), brackets.begin());
    if (!fribidi_get_par_embedding_levels_ex(
            p.types.begin(), brackets.begin(), (FriBidiStrIndex)count, &p.base, p.levels.begin()))
    {
        return FVM_OUT_OF_MEMORY;
    }
    return FVM_OK;
}


/* Define Segment struct and its representation. */
struct Segment
{
    size_t start, end, rank;
    FriBidiLevel level;
};

/* Reorder whole shaped segments rather than codepoints or individual glyphs:
 * combining marks and ligature clusters keep HarfBuzz's within-run ordering. */


/* Resolve source scalars for synthetic tabs and tracked character admission. */
static size_t justify_scalar(const Paragraph &, size_t, size_t, unsigned int);


/* Compute and return shape line. */
static FVM_Result shape_line(FVM_Font *font,
                             const char *text,
                             const char *language,
                             const Paragraph &p,
                             size_t start,
                             size_t end,
                             unsigned int flags,
                             double spacing,
                             size_t &budget,
                             fvm_detail::vector<FVM_TextLayoutGlyph> &glyphs,
                             double &advance,
                             const double *stops,
                             size_t stop_count,
                             double indent,
                             double period,
                             bool *exhausted)
{

    /* Computation / Вычисление и обновление состояния. */
    if (exhausted)
    {
        *exhausted = false;
    }
    bool tabbed = false; /* Synthetic records are normalized with prior tracking below. */
    glyphs.clear();
    advance = 0;
    if (start == end)
    {
        return FVM_OK;
    }
    if (end - start > budget)
    {
        return FVM_UNSUPPORTED;
    }
    budget -= end - start;

    /* Initialization / Инициализация локального состояния. */
    fvm_detail::vector<FriBidiLevel> levels = p.levels;
    fvm_detail::vector<FriBidiStrIndex> map(p.chars.size());
    for (size_t i = 0; i < map.size(); ++i)
    {
        map[i] = (FriBidiStrIndex)i;
    }
    if (!fribidi_reorder_line(0,
                              p.types.begin(),
                              (FriBidiStrIndex)(end - start),
                              (FriBidiStrIndex)start,
                              p.base,
                              levels.begin(),
                              0,
                              map.begin()))
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_detail::vector<size_t> rank(p.chars.size());
    for (size_t i = start; i < end; ++i)
    {
        rank[(size_t)map[i]] = i;
    }
    fvm_detail::vector<Segment> segments;
    for (size_t i = start; i < end;)
    {
        Segment s;
        s.start = i;
        s.level = levels[i];
        s.rank = rank[i];
        const FVM_Font *face = glyph_font(p, s.start, font);
        for (++i; i < end && levels[i] == s.level && p.scripts[i] == p.scripts[s.start] &&
                  glyph_font(p, i, font) == face &&
                  p.chars[i] != FVM_TEXT_LAYOUT_TAB && p.chars[s.start] != FVM_TEXT_LAYOUT_TAB;
             ++i)
        {
            if (rank[i] < s.rank)
            {
                s.rank = rank[i];
            }
        }
        s.end = i;
        segments.push_back(s);
    }
    /* Reuse ranks to visit one segment at each of its distinct first visual positions. */
    for (size_t i = start; i < end; ++i)
    {
        rank[i] = segments.size();
    }
    for (size_t i = 0; i < segments.size(); ++i)
    {
        rank[segments[i].rank] = i;
    }
    const size_t first_byte = p.bytes[start], line_size = p.bytes[end] - first_byte;
    for (size_t n = start; n < end; ++n)
    {
        if (rank[n] == segments.size())
        {
            continue;
        }
        const Segment &s = segments[rank[n]];
        if (p.chars[s.start] == FVM_TEXT_LAYOUT_TAB)
        {
            if (glyphs.size() == FVM_TEXT_LAYOUT_MAX_GLYPHS)
            {
                return FVM_UNSUPPORTED;
            }
            FVM_TextLayoutGlyph tab;
            std::memset(&tab, 0, sizeof(tab));
            tab.shaped.cluster = (unsigned int)p.bytes[s.start];
            tab.x = advance;
            glyphs.push_back(tab);
            tabbed = true;
            continue;
        }
        RunOwner run;
        FVM_Result result = fvm_font_shape_segment_configured(glyph_font(p, s.start, font),
                                                              text + first_byte,
                                                              line_size,
                                                              p.bytes[s.start] - first_byte,
                                                              p.bytes[s.end] - p.bytes[s.start],
                                                              (s.level & 1) ? FVM_TEXT_RTL : FVM_TEXT_LTR,
                                                              p.scripts[s.start],
                                                              language,
                                                              flags,
                                                              &run.value);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < fvm_text_run_count(run.value); ++i)
        {
            FVM_TextLayoutGlyph g;
            std::memset(&g, 0, sizeof(g));
            result = fvm_text_run_get(run.value, i, &g.shaped);
            if (result != FVM_OK)
            {
                return result;
            }
            g.shaped.cluster += (unsigned int)first_byte;
            g.x = advance + g.shaped.x_offset;
            g.y = g.shaped.y_offset;
            g.bidi_level = (unsigned char)s.level;
            if (!(g.shaped.x_advance >= 0 && g.shaped.x_advance <= 1000000) || g.shaped.y_advance != 0)
            {
                return FVM_UNSUPPORTED;
            }
            advance += g.shaped.x_advance;
            if (!(advance <= 1000000) || glyphs.size() == FVM_TEXT_LAYOUT_MAX_GLYPHS)
            {
                return FVM_UNSUPPORTED;
            }
            glyphs.push_back(g);
        }
    }
    if (spacing != 0 && !tabbed)
    {
        /* Until complex-cluster tracking has a reference oracle, accept exactly
         * one glyph per scalar with unique source clusters. Never split a ligature
         * or silently add spacing inside a combining sequence. */
        if (glyphs.size() != end - start)
        {
            return FVM_UNSUPPORTED;
        }
        fvm_detail::vector<unsigned char> seen(end - start);
        std::memset(seen.begin(), 0, seen.size());
        for (size_t i = 0; i < glyphs.size(); ++i)
        {
            FVM_TextLayoutGlyph &g = glyphs[i];
            size_t low = start, high = end;
            while (low < high)
            {
                size_t middle = low + (high - low) / 2;
                if (p.bytes[middle] < g.shaped.cluster)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            if (low == end || p.bytes[low] != g.shaped.cluster || seen[low - start] ||
                !(g.shaped.x_advance + spacing >= 0))
            {
                return FVM_UNSUPPORTED;
            }
            seen[low - start] = 1;
            g.x += i * spacing;
            g.shaped.x_advance += spacing;
        }
        advance += glyphs.size() * spacing;
        if (!(advance >= 0 && advance <= FVM_TEXT_LAYOUT_MAX_EXTENT))
        {
            return FVM_UNSUPPORTED;
        }
    }
    if (tabbed)
    {
        /* Tracking still requires one independent glyph per scalar; no kerning or
         * ligature is silently split merely because a custom tab exists elsewhere. */
        if (spacing != 0 && glyphs.size() != end - start)
        {
            return FVM_UNSUPPORTED;
        }
        double shift = 0;
        size_t previous = end;
        for (size_t i = 0; i < glyphs.size(); ++i)
        {
            FVM_TextLayoutGlyph &g = glyphs[i];
            size_t scalar = justify_scalar(p, start, end, g.shaped.cluster);
            if (scalar == end || p.bytes[scalar] != g.shaped.cluster ||
                (spacing != 0 && previous != end && scalar != previous + 1))
            {
                return FVM_UNSUPPORTED;
            }
            previous = scalar;
            g.x += shift;
            if (p.chars[scalar] == FVM_TEXT_LAYOUT_TAB)
            {
                double pen = g.x + indent;
                double target;
                if (period > 0)
                {
                    /* Positive multiples restart at each visual line. An exact
                     * stop advances to the following one; negative indentation
                     * still selects the first positive stop. No table is built. */
                    double ordinal = std::floor(pen / period) + 1;
                    if (ordinal < 1)
                    {
                        ordinal = 1;
                    }
                    target = ordinal * period;
                    if (!(target > pen && target <= FVM_TEXT_LAYOUT_MAX_EXTENT))
                    {
                        /* A bounded trial may recover by restarting the tab on
                         * the next visual line, just like an exhausted table. */
                        if (exhausted)
                        {
                            *exhausted = true;
                        }
                        return FVM_UNSUPPORTED;
                    }
                }
                else
                {
                    size_t stop = 0;
                    while (stop < stop_count && stops[stop] <= pen)
                    {
                        ++stop;
                    }
                    if (stop == stop_count)
                    {
                        if (exhausted)
                        {
                            *exhausted = true;
                        }
                        return FVM_UNSUPPORTED;
                    }
                    target = stops[stop];
                }
                g.shaped.x_advance = target - pen;
                shift += g.shaped.x_advance;
            }
            else
            {
                if (!(g.shaped.x_advance + spacing >= 0))
                {
                    return FVM_UNSUPPORTED;
                }
                g.shaped.x_advance += spacing;
                shift += spacing;
            }
        }
        advance += shift;
        if (!(advance >= 0 && advance <= FVM_TEXT_LAYOUT_MAX_EXTENT))
        {
            return FVM_UNSUPPORTED;
        }
    }
    return FVM_OK;
}


/* Resolve an LTR source cluster without changing ligature/combining glyph order. */
static size_t justify_scalar(const Paragraph &p, size_t start, size_t end, unsigned int cluster)
{
    while (start < end)
    {
        size_t middle = start + (end - start) / 2;
        if (p.bytes[middle] < cluster)
        {
            start = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    return start;
}


/* Apply the same trailing-space measurement in trials and final lines. Expansion
 * changes only independent U+0020 advances; word clusters keep original shaping. */
static FVM_Result justify_line(const Paragraph &p,
                               size_t start,
                               size_t end,
                               fvm_detail::vector<FVM_TextLayoutGlyph> &glyphs,
                               double width,
                               bool expand,
                               double &advance)
{
    size_t first = start, visible = end, gaps = 0;
    while (first < end && p.chars[first] == FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
    {
        ++first;
    }
    while (visible > start && p.chars[visible - 1] == FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
    {
        --visible;
    }
    for (size_t scalar = start; scalar < end; ++scalar)
    {
        if (p.chars[scalar] != FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
        {
            continue;
        }
        size_t low = 0, high = glyphs.size();
        while (low < high)
        {
            size_t middle = low + (high - low) / 2;
            if (glyphs[middle].shaped.cluster < p.bytes[scalar])
            {
                low = middle + 1;
            }
            else
            {
                high = middle;
            }
        }
        if (low == glyphs.size() || glyphs[low].shaped.cluster != p.bytes[scalar] ||
            (low + 1 < glyphs.size() && glyphs[low + 1].shaped.cluster == p.bytes[scalar]))
        {
            return FVM_UNSUPPORTED;
        }
        if (scalar > first && scalar < visible)
        {
            ++gaps;
        }
    }
    /* Sum retained advances directly: subtracting rounded all-space sums can
     * create a tiny negative width under fractional tracking. */
    double natural = 0;
    for (size_t i = 0; i < glyphs.size(); ++i)
    {
        if (i && glyphs[i - 1].shaped.cluster > glyphs[i].shaped.cluster)
        {
            return FVM_UNSUPPORTED;
        }
        size_t scalar = justify_scalar(p, start, end, glyphs[i].shaped.cluster);
        if (scalar == end || p.bytes[scalar] != glyphs[i].shaped.cluster)
        {
            return FVM_UNSUPPORTED;
        }
        if (scalar < visible)
        {
            natural += glyphs[i].shaped.x_advance;
        }
    }
    if (!(natural >= 0 && natural <= FVM_TEXT_LAYOUT_MAX_EXTENT))
    {
        return FVM_UNSUPPORTED;
    }
    double extra = expand && gaps && width > natural ? (width - natural) / gaps : 0;
    double shift = 0;
    for (size_t i = 0; i < glyphs.size(); ++i)
    {
        FVM_TextLayoutGlyph &g = glyphs[i];
        size_t scalar = justify_scalar(p, start, end, g.shaped.cluster);
        if (scalar == end || p.bytes[scalar] != g.shaped.cluster)
        {
            return FVM_UNSUPPORTED;
        }
        g.x += shift;
        if (p.chars[scalar] != FVM_TEXT_LAYOUT_JUSTIFY_SPACE)
        {
            continue;
        }
        if (scalar >= visible)
        {
            shift -= g.shaped.x_advance;
            g.shaped.x_advance = 0;
        }
        else if (scalar > first)
        {
            g.shaped.x_advance += extra;
            shift += extra;
        }
    }
    advance = extra > 0 ? width : natural;
    return FVM_OK;
}


/* Compute and return allowed. */
static bool allowed(const fvm_detail::vector<char> &breaks, const Paragraph &p, size_t end)
{
    return end == p.chars.size() || breaks[p.bytes[end] - 1] == LINEBREAK_ALLOWBREAK ||
           breaks[p.bytes[end] - 1] == LINEBREAK_MUSTBREAK;
}


/* Compute and return choose line. */
static FVM_Result choose_line(FVM_Font *font,
                              const char *text,
                              const char *language,
                              const Paragraph &p,
                              size_t start,
                              double width,
                              bool justify,
                              unsigned int flags,
                              double spacing,
                              const fvm_detail::vector<char> &line,
                              const fvm_detail::vector<char> &grapheme,
                              size_t &budget,
                              size_t &end,
                              const double *stops,
                              size_t stop_count,
                              double indent,
                              double period)
{
    end = p.chars.size();
    if (!width || start == end)
    {
        return FVM_OK;
    }

    /* Initialization / Инициализация локального состояния. */
    size_t last = start, first_overflow = end;
    fvm_detail::vector<FVM_TextLayoutGlyph> trial;
    for (size_t candidate = start + 1; candidate <= p.chars.size(); ++candidate)
    {
        if (!allowed(line, p, candidate))
        {
            continue;
        }
        double advance;
        bool exhausted = false;
        FVM_Result result = shape_line(font,
                                       text,
                                       language,
                                       p,
                                       start,
                                       candidate,
                                       flags,
                                       spacing,
                                       budget,
                                       trial,
                                       advance,
                                       stops,
                                       stop_count,
                                       indent,
                                       period,
                                       &exhausted);
        if (result != FVM_OK && !exhausted)
        {
            return result;
        }
        if (exhausted)
        {
            advance = FVM_TEXT_LAYOUT_MAX_EXTENT + 1;
        }
        if (justify && !exhausted)
        {
            result = justify_line(p, start, candidate, trial, 0, false, advance);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (advance > width)
        {
            first_overflow = candidate;
            break;
        }
        last = candidate;
    }
    if (last != start)
    {
        end = last;
        return FVM_OK;
    }
    /* An oversized word falls back to grapheme boundaries; never split a base
     * from its combining mark. A single oversized cluster still makes progress. */
    last = start;
    for (size_t candidate = start + 1; candidate <= first_overflow; ++candidate)
    {
        if (candidate != p.chars.size() && grapheme[p.bytes[candidate] - 1] != GRAPHEMEBREAK_BREAK)
        {
            continue;
        }
        double advance;
        bool exhausted = false;
        FVM_Result result = shape_line(font,
                                       text,
                                       language,
                                       p,
                                       start,
                                       candidate,
                                       flags,
                                       spacing,
                                       budget,
                                       trial,
                                       advance,
                                       stops,
                                       stop_count,
                                       indent,
                                       period,
                                       &exhausted);
        if (result != FVM_OK && !exhausted)
        {
            return result;
        }
        if (exhausted)
        {
            advance = FVM_TEXT_LAYOUT_MAX_EXTENT + 1;
        }
        if (justify && !exhausted)
        {
            result = justify_line(p, start, candidate, trial, 0, false, advance);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (advance > width)
        {
            end = last == start ? candidate : last;
            return FVM_OK;
        }
        last = candidate;
    }
    end = last == start ? first_overflow : last;
    return FVM_OK;
}


/* Append line. */
static FVM_Result append_line(FVM_TextLayout &layout,
                              FVM_Font *font,
                              const char *text,
                              const FVM_TextLayoutOptions &options,
                              double baseline,
                              const Paragraph &p,
                              size_t start,
                              size_t end,
                              size_t next,
                              unsigned int flags,
                              double spacing,
                              double indent,
                              size_t &budget,
                              const double *stops,
                              size_t stop_count,
                              double period)
{

    /* Initialization / Инициализация локального состояния. */
    fvm_detail::vector<FVM_TextLayoutGlyph> glyphs;
    double advance;
    FVM_Result result = shape_line(font,
                                   text,
                                   options.language,
                                   p,
                                   start,
                                   end,
                                   flags,
                                   spacing,
                                   budget,
                                   glyphs,
                                   advance,
                                   stops,
                                   stop_count,
                                   indent,
                                   period,
                                   0);
    if (result != FVM_OK)
    {
        return result;
    }
    if (options.alignment == FVM_TEXT_ALIGN_JUSTIFY)
    {
        result = justify_line(p, start, end, glyphs, options.max_width, end < p.chars.size(), advance);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_TextLayoutLine line;


    /* Computation / Вычисление и обновление состояния. */
    std::memset(&line, 0, sizeof(line));
    line.byte_start = p.bytes[start];
    line.byte_end = p.bytes[end];
    line.byte_next = next;
    line.direction = FRIBIDI_IS_RTL(p.base) ? FVM_TEXT_RTL : FVM_TEXT_LTR;
    line.glyph_start = layout.glyphs.size();
    line.glyph_count = glyphs.size();
    line.advance = advance;
    line.baseline = baseline;
    if (!(line.baseline <= 1000000) || glyphs.size() > FVM_TEXT_LAYOUT_MAX_GLYPHS - layout.glyphs.size())
    {
        return FVM_UNSUPPORTED;
    }
    double available = options.max_width > advance ? options.max_width - advance : 0;
    if (options.alignment == FVM_TEXT_ALIGN_CENTER)
    {
        line.x = available / 2;
    }
    else if (options.alignment == FVM_TEXT_ALIGN_RIGHT ||
             (options.alignment == FVM_TEXT_ALIGN_START && line.direction == FVM_TEXT_RTL))
    {
        line.x = available;
    }
    line.x += indent; /* First-line offset is separate from glyph advance and alignment. */
    for (size_t i = 0; i < glyphs.size(); ++i)
    {
        FVM_TextLayoutGlyph g = glyphs[i];
        g.x += line.x;
        g.y += line.baseline;
        g.line = layout.lines.size();
        PathOwner outline;
        double ax, ay;
        size_t scalar = justify_scalar(p, start, end, g.shaped.cluster);
        if (scalar < end && p.chars[scalar] == FVM_TEXT_LAYOUT_TAB)
        {
            result = fvm_path_create(&outline.value); /* Tabs contribute spacing, never .notdef ink. */
        }
        else
        {
            if (!p.faces.empty() && scalar == end)
            {
                return FVM_UNSUPPORTED;
            }
            result = fvm_font_glyph(glyph_font(p, scalar, font), g.shaped.glyph, &outline.value, &ax, &ay);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        int direction;
        result = outline_underline_direction(outline.value, direction);
        if (result != FVM_OK)
        {
            return result;
        }
        if (direction != FVM_TEXT_LAYOUT_WINDING_NONE)
        {
            if (layout.underline_winding != FVM_TEXT_LAYOUT_WINDING_NONE && layout.underline_winding != direction)
            {
                layout.underline_conflict = true;
            }
            else
            {
                layout.underline_winding = direction;
            }
        }
        FVM_Affine matrix = {1, 0, 0, 1, g.x, g.y};
        result = fvm_path_append(layout.path, outline.value, &matrix);
        if (result != FVM_OK)
        {
            return result;
        }
        layout.outlines.push_back(outline.value);
        outline.value = 0;
        layout.glyphs.push_back(g);
    }
    layout.lines.push_back(line);
    double extent = advance + indent; /* Intrinsic pen extent excludes alignment padding. */
    if (!(extent <= FVM_TEXT_LAYOUT_MAX_EXTENT))
    {
        return FVM_UNSUPPORTED;
    }
    if (extent > layout.metrics.advance_width)
    {
        layout.metrics.advance_width = extent;
    }
    return FVM_OK;
}

/* A C caller can supply an out-of-range enum representation. Inspect its bytes
 * before any C++ scalar load, which would itself be undefined for that value. */


/* Compute and return valid option enums. */
static bool valid_option_enums(const FVM_TextLayoutOptions *options)
{
    bool direction = false, alignment = false;
    for (int i = 0; i <= 2; ++i)
    {
        FVM_TextDirection candidate = (FVM_TextDirection)i;
        if (std::memcmp(&options->direction, &candidate, sizeof(candidate)) == 0)
        {
            direction = true;
        }
    }
    for (int i = 0; i <= (int)FVM_TEXT_ALIGN_JUSTIFY; ++i)
    {
        FVM_TextAlignment candidate = (FVM_TextAlignment)i;
        if (std::memcmp(&options->alignment, &candidate, sizeof(candidate)) == 0)
        {
            alignment = true;
        }
    }
    return direction && alignment;
}


/* Create text layout. */
static FVM_Result create_tabs(FVM_Font *font,
                              const char *text,
                              size_t size,
                              const FVM_TextLayoutOptions *provided,
                              unsigned int flags,
                              double spacing,
                              double indent,
                              const double *stops,
                              size_t stop_count,
                              double period,
                              FVM_TextLayout **out,
                              const FVM_TextLayoutFaceSpan *faces = 0,
                              size_t face_count = 0,
                              double leading = 0)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!(period >= 0 && period <= FVM_TEXT_LAYOUT_MAX_EXTENT) || !valid_tab_stops(stops, stop_count) ||
        (flags & ~FVM_FONT_SHAPE_FLAGS) || !font ||
        !(spacing >= -FVM_TEXT_LAYOUT_MAX_SPACING && spacing <= FVM_TEXT_LAYOUT_MAX_SPACING) ||
        !(indent >= -FVM_TEXT_LAYOUT_MAX_INDENT && indent <= FVM_TEXT_LAYOUT_MAX_INDENT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_TextLayoutOptions options = {0, 0, FVM_TEXT_AUTO, FVM_TEXT_ALIGN_START, 0};
    if (provided)
    {
        if (!valid_option_enums(provided))
        {
            return FVM_INVALID_ARGUMENT;
        }
        options = *provided;
    }
    if (!(options.max_width >= 0 && options.max_width <= 1000000) ||
        !(options.line_height >= 0 && options.line_height <= 1000000) || options.direction < FVM_TEXT_AUTO ||
        options.direction > FVM_TEXT_RTL || options.alignment < FVM_TEXT_ALIGN_LEFT ||
        options.alignment > FVM_TEXT_ALIGN_JUSTIFY)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* Tracking needs independently placed characters: suppress only optional
     * ligatures in both trial shaping and final lines. Required clusters still
     * pass through the existing unambiguous-cluster admission below. */
    if (spacing != 0)
    {
        flags |= FVM_FONT_SHAPE_NO_OPTIONAL_LIGATURES;
    }
    try
    {
        fvm_detail::vector<FriBidiChar> chars;
        fvm_detail::vector<size_t> bytes;
        FVM_Result result = decode(text, size, chars, bytes, stop_count != 0 || period > 0);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_FontMetrics metrics;
        result = fvm_font_metrics(font, &metrics);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!options.line_height)
        {
            options.line_height = metrics.line_height;
        }
        if (!(options.line_height > 0))
        {
            return FVM_UNSUPPORTED;
        }
        LayoutOwner layout;
        layout.value = new FVM_TextLayout;
        result = fvm_path_create(&layout.value->path);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_detail::vector<char> line(size), grapheme(size);
        if (size)
        {
            result = fvm_text_breaks(text, size, options.language, line.begin(), 0, grapheme.begin());
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (!text)
        {
            text = "";
        }
        size_t budget = 1000000, face_cursor = 0;
        double mixed_bottom = 0;
        for (size_t start = 0;;)
        {
            size_t end = start;
            while (end < chars.size() && !separator(chars[end]))
            {
                ++end;
            }
            size_t next = end;
            if (next < chars.size())
            {
                ++next;
                if (chars[end] == 13 && next < chars.size() && chars[next] == 10)
                {
                    ++next;
                }
            }
            Paragraph p;
            result = paragraph_init(p, chars, bytes, start, end, options.direction);
            if (result != FVM_OK)
            {
                return result;
            }
            const FVM_TextLayoutFaceSpan *paragraph_face = 0;
            if (faces)
            {
                paragraph_face = &face_at(faces, face_count, bytes[start], face_cursor);
                result = paragraph_faces(p, faces, face_count, face_cursor, grapheme);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            bool has_tabs = false;
            for (size_t i = 0; i < p.chars.size(); ++i)
            {
                if (p.chars[i] == FVM_TEXT_LAYOUT_TAB)
                {
                    has_tabs = true;
                }
            }
            if (has_tabs && options.alignment == FVM_TEXT_ALIGN_JUSTIFY)
            {
                return FVM_UNSUPPORTED;
            }
            if (has_tabs || indent != 0 || options.alignment == FVM_TEXT_ALIGN_JUSTIFY)
            {
                if (FRIBIDI_IS_RTL(p.base))
                {
                    return FVM_UNSUPPORTED;
                }
                for (size_t i = 0; i < p.levels.size(); ++i)
                {
                    if (p.levels[i] != 0)
                    {
                        return FVM_UNSUPPORTED;
                    }
                }
            }
            size_t line_start = 0;
            do
            {
                size_t line_end;
                double offset = line_start == 0 && !p.chars.empty() ? indent : 0;
                FVM_TextLayoutOptions placed = options;
                if (placed.max_width > 0)
                {
                    placed.max_width -= offset;
                    if (placed.max_width <= 0)
                    {
                        placed.max_width = FVM_TEXT_LAYOUT_MIN_WIDTH;
                    }
                    if (placed.max_width > FVM_TEXT_LAYOUT_MAX_EXTENT)
                    {
                        return FVM_UNSUPPORTED;
                    }
                }
                result = choose_line(font,
                                     text,
                                     options.language,
                                     p,
                                     line_start,
                                     placed.max_width,
                                     options.alignment == FVM_TEXT_ALIGN_JUSTIFY,
                                     flags,
                                     spacing,
                                     line,
                                     grapheme,
                                     budget,
                                     line_end,
                                     stops,
                                     stop_count,
                                     offset,
                                     period);
                if (result != FVM_OK)
                {
                    return result;
                }
                size_t next_byte = line_end == p.chars.size() ? bytes[next] : p.bytes[line_end];
                double baseline = metrics.ascent + layout.value->lines.size() * options.line_height;
                if (paragraph_face)
                {
                    double ascent, descent;
                    line_face_metrics(p, line_start, line_end, paragraph_face->metrics, ascent, descent);
                    baseline = ascent;
                    if (!layout.value->lines.empty())
                    {
                        baseline += mixed_bottom + leading;
                        if (!(baseline > layout.value->lines.back().baseline))
                        {
                            return FVM_UNSUPPORTED;
                        }
                    }
                    mixed_bottom = baseline + descent;
                }
                result = append_line(*layout.value,
                                     font,
                                     text,
                                     placed,
                                     baseline,
                                     p,
                                     line_start,
                                     line_end,
                                     next_byte,
                                     flags,
                                     spacing,
                                     offset,
                                     budget,
                                     stops,
                                     stop_count,
                                     period);
                if (result != FVM_OK)
                {
                    return result;
                }
                line_start = line_end;
            } while (line_start < p.chars.size());
            if (end == chars.size())
            {
                break;
            }
            start = next;
        }
        layout.value->metrics.line_count = layout.value->lines.size();
        layout.value->metrics.glyph_count = layout.value->glyphs.size();
        layout.value->metrics.height =
            faces ? mixed_bottom :
                metrics.ascent + metrics.descent + (layout.value->lines.size() - 1) * options.line_height;
        if (!(layout.value->metrics.height <= 1000000))
        {
            return FVM_UNSUPPORTED;
        }
        result = fvm_path_bounds(layout.value->path, &layout.value->metrics.ink);
        if (result != FVM_OK)
        {
            return result;
        }
        *out = layout.value;
        layout.value = 0;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
#else

/* Create text layout. */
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
    double indent, const double *stops, size_t stop_count, double period, FVM_TextLayout **out)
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
        out, spans, count, leading);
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
