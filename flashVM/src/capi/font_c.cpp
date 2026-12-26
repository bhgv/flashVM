/* Copyright (c) 2026 bhgv
 * EN: Shaped text runs, outlines of whole runs and Unicode break opportunities.
 * RU: Шейпинг, контуры целых текстовых фрагментов и позиции разрывов Unicode.
 */
#include "flashvm/font.h"
#include "font_internal.hpp"
#include "font_face.hpp"
#include "font_shape_constants.h"
#include "font_direction.hpp"
#include "../details/vector.hpp"
#include <cstring>
#include <climits>
#include <new>


#ifdef FVM_HAS_FONTS
#include "linebreak.h"
#include "wordbreak.h"
#include "graphemebreak.h"


/* Define FVM_TextRun struct and its representation. */
struct FVM_TextRun
{
    fvm_detail::vector<FVM_ShapedGlyph> glyphs;
};

/* Enforce a bounded Unicode input before passing it to the shaping/break APIs. */


/* Compute and return valid utf8. */
static bool valid_utf8(const char *text, size_t size)
{
    if (size > 4 * 1024 * 1024 || (!text && size))
    {
        return false;
    }
    const unsigned char *s = (const unsigned char *)text;
    for (size_t i = 0; i < size;)
    {
        unsigned int c = s[i++], n = 0, min = 0;
        if (c < 0x80)
        {
            continue;
        }
        if (c >= 0xc2 && c <= 0xdf)
        {
            c &= 31;
            n = 1;
            min = 0x80;
        }
        else if (c >= 0xe0 && c <= 0xef)
        {
            c &= 15;
            n = 2;
            min = 0x800;
        }
        else if (c >= 0xf0 && c <= 0xf4)
        {
            c &= 7;
            n = 3;
            min = 0x10000;
        }
        else
        {
            return false;
        }
        if (n > size - i)
        {
            return false;
        }
        for (unsigned int k = 0; k < n; ++k)
        {
            unsigned int v = s[i++];
            if ((v & 0xc0) != 0x80)
            {
                return false;
            }
            c = (c << 6) | (v & 63);
        }
        if (c < min || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
        {
            return false;
        }
    }
    return true;
}


/* Compute and return shape segment. */
static FVM_Result shape_segment(FVM_Font *font,
                                const char *text,
                                size_t size,
                                size_t offset,
                                size_t length,
                                FVM_TextDirection direction,
                                hb_script_t script,
                                const char *language,
                                bool remove_ignorables,
                                unsigned int flags,
                                FVM_TextRun **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if ((flags & ~FVM_FONT_SHAPE_FLAGS) || !font || !valid_utf8(text, size) || offset > size ||
        length > size - offset || direction < FVM_TEXT_AUTO || direction > FVM_TEXT_RTL)
    {
        return FVM_INVALID_ARGUMENT;
    }
    hb_buffer_t *buffer = hb_buffer_create();
    if (buffer == hb_buffer_get_empty())
    {
        return FVM_OUT_OF_MEMORY;
    }
    hb_buffer_add_utf8(buffer, text ? text : "", (int)size, (unsigned int)offset, (int)length);
    if (script != HB_SCRIPT_INVALID)
    {
        hb_buffer_set_script(buffer, script);
    }
    if (remove_ignorables)
    {
        hb_buffer_set_flags(buffer, HB_BUFFER_FLAG_REMOVE_DEFAULT_IGNORABLES);
    }
    if (direction != FVM_TEXT_AUTO)
    {
        hb_buffer_set_direction(buffer, direction == FVM_TEXT_LTR ? HB_DIRECTION_LTR : HB_DIRECTION_RTL);
    }
    if (language)
    {
        hb_buffer_set_language(buffer, hb_language_from_string(language, -1));
    }


    /* Computation / Вычисление и обновление состояния. */
    hb_buffer_guess_segment_properties(buffer);
    /* Explicit whole-run overrides preserve required substitutions and mark positioning. */
    hb_feature_t features[FVM_FONT_FEATURE_CAPACITY];
    unsigned int feature_count = 0;
    if (flags & FVM_FONT_SHAPE_NO_KERNING)
    {
        features[feature_count++].tag = FVM_FONT_KERN_TAG;
    }
    if (flags & FVM_FONT_SHAPE_NO_OPTIONAL_LIGATURES)
    {
        features[feature_count++].tag = FVM_FONT_LIGA_TAG;
        features[feature_count++].tag = FVM_FONT_CLIG_TAG;
    }
    for (unsigned int i = 0; i < feature_count; ++i)
    {
        features[i].value = 0;
        features[i].start = FVM_FONT_FEATURE_BEGIN;
        features[i].end = FVM_FONT_FEATURE_END;
    }
    hb_shape(font->shaper, buffer, feature_count ? features : 0, feature_count);
    if (!hb_buffer_allocation_successful(buffer))
    {
        hb_buffer_destroy(buffer);
        return FVM_OUT_OF_MEMORY;
    }

    /* Initialization / Инициализация локального состояния. */
    unsigned int count = 0;
    hb_glyph_info_t *info = hb_buffer_get_glyph_infos(buffer, &count);
    hb_glyph_position_t *pos = hb_buffer_get_glyph_positions(buffer, 0);
    FVM_TextRun *run = new (std::nothrow) FVM_TextRun;
    if (!run)
    {
        hb_buffer_destroy(buffer);
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        run->glyphs.resize(count);
    }
    catch (...)
    {
        delete run;
        hb_buffer_destroy(buffer);
        return FVM_OUT_OF_MEMORY;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        FVM_ShapedGlyph &g = run->glyphs[i];
        g.glyph = info[i].codepoint;
        g.cluster = info[i].cluster;
        g.x_advance = pos[i].x_advance / 64.0;
        g.y_advance = -pos[i].y_advance / 64.0;
        g.x_offset = pos[i].x_offset / 64.0;
        g.y_offset = -pos[i].y_offset / 64.0;
    }
    hb_buffer_destroy(buffer);
    *out = run;
    return FVM_OK;
}


/* Compute and return font shape. */
extern "C" FVM_Result fvm_font_shape(
    FVM_Font *font, const char *text, size_t size, FVM_TextDirection direction, const char *language, FVM_TextRun **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!valid_shape_direction(direction))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return shape_segment(font, text, size, 0, size, direction, HB_SCRIPT_INVALID, language, false, 0, out);
}


/* Shape one owned native run with an explicit, bounded feature selection. */
extern "C" FVM_Result fvm_font_shape_configured(FVM_Font *font,
                                                const char *text,
                                                size_t size,
                                                FVM_TextDirection direction,
                                                const char *language,
                                                unsigned int flags,
                                                FVM_TextRun **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!valid_shape_direction(direction))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return shape_segment(font, text, size, 0, size, direction, HB_SCRIPT_INVALID, language, false, flags, out);
}


/* Shape a layout segment using the same selected features as width measurement. */
FVM_Result fvm_font_shape_segment_configured(FVM_Font *font,
                                             const char *text,
                                             size_t size,
                                             size_t offset,
                                             size_t length,
                                             FVM_TextDirection direction,
                                             hb_script_t script,
                                             const char *language,
                                             unsigned int flags,
                                             FVM_TextRun **out)
{
    return shape_segment(font, text, size, offset, length, direction, script, language, true, flags, out);
}


/* Compute and return font shape segment. */
FVM_Result fvm_font_shape_segment(FVM_Font *font,
                                  const char *text,
                                  size_t size,
                                  size_t offset,
                                  size_t length,
                                  FVM_TextDirection direction,
                                  hb_script_t script,
                                  const char *language,
                                  FVM_TextRun **out)
{
    return shape_segment(font, text, size, offset, length, direction, script, language, true, 0, out);
}


/* Return the number of glyph entries in the shaped run. */
extern "C" size_t fvm_text_run_count(const FVM_TextRun *run)
{
    return run ? run->glyphs.size() : 0;
}


/* Read one glyph placement and its source cluster from the shaped run. */
extern "C" FVM_Result fvm_text_run_get(const FVM_TextRun *run, size_t index, FVM_ShapedGlyph *out)
{
    if (!run || !out || index >= run->glyphs.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = run->glyphs[index];
    return FVM_OK;
}


/* Release a shaped run and its retained glyph data. */
extern "C" void fvm_text_run_destroy(FVM_TextRun *run)
{
    delete run;
}


/* Export the positioned glyph outlines of a shaped run as one path. */
extern "C" FVM_Result fvm_text_run_path(FVM_Font *font, const FVM_TextRun *run, FVM_Path **out, double *ax, double *ay)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!font || !run || !ax || !ay)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Path *path = 0;
    FVM_Result status = fvm_path_create(&path);
    if (status != FVM_OK)
    {
        return status;
    }
    double x = 0, y = 0;
    for (size_t i = 0; i < run->glyphs.size(); ++i)
    {
        const FVM_ShapedGlyph &g = run->glyphs[i];
        FVM_Path *glyph = 0;
        double gx, gy;
        status = fvm_font_glyph(font, g.glyph, &glyph, &gx, &gy);
        if (status == FVM_OK)
        {
            FVM_Affine place = {1, 0, 0, 1, x + g.x_offset, y + g.y_offset};
            status = fvm_path_append(path, glyph, &place);
        }
        fvm_path_destroy(glyph);
        if (status != FVM_OK)
        {
            fvm_path_destroy(path);
            return status;
        }
        x += g.x_advance;
        y += g.y_advance;
    }

    /* Computation / Вычисление и обновление состояния. */
    *ax = x;
    *ay = y;
    *out = path;
    return FVM_OK;
}


/* Compute and return text breaks. */
extern "C" FVM_Result
fvm_text_breaks(const char *text, size_t size, const char *language, char *line, char *word, char *grapheme)
{
    if (!valid_utf8(text, size) || (!line && !word && !grapheme))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (size)
    {
        if (line)
        {
            set_linebreaks_utf8((const utf8_t *)text, size, language, line);
        }
        if (word)
        {
            set_wordbreaks_utf8((const utf8_t *)text, size, language, word);
        }
        if (grapheme)
        {
            set_graphemebreaks_utf8((const utf8_t *)text, size, language, grapheme);
        }
    }
    return FVM_OK;
}


#else
/* Compute and return font shape. */
extern "C" FVM_Result
fvm_font_shape(FVM_Font *, const char *, size_t, FVM_TextDirection direction, const char *, FVM_TextRun **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return valid_shape_direction(direction) ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
}


/* Preserve feature validation and ownership publication when font support is absent. */
extern "C" FVM_Result fvm_font_shape_configured(
    FVM_Font *, const char *, size_t, FVM_TextDirection direction, const char *, unsigned int flags, FVM_TextRun **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return (flags & ~FVM_FONT_SHAPE_FLAGS) || !valid_shape_direction(direction) ? FVM_INVALID_ARGUMENT
                                                                                : FVM_UNSUPPORTED;
}


/* Return the number of glyph entries in the shaped run. */
extern "C" size_t fvm_text_run_count(const FVM_TextRun *)
{
    return 0;
}


/* Read one glyph placement and its source cluster from the shaped run. */
extern "C" FVM_Result fvm_text_run_get(const FVM_TextRun *, size_t, FVM_ShapedGlyph *)
{
    return FVM_UNSUPPORTED;
}


/* Release a shaped run and its retained glyph data. */
extern "C" void fvm_text_run_destroy(FVM_TextRun *)
{
}


/* Export the positioned glyph outlines of a shaped run as one path. */
extern "C" FVM_Result fvm_text_run_path(FVM_Font *, const FVM_TextRun *, FVM_Path **out, double *, double *)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return FVM_UNSUPPORTED;
}


/* Compute and return text breaks. */
extern "C" FVM_Result fvm_text_breaks(const char *, size_t, const char *, char *, char *, char *)
{
    return FVM_UNSUPPORTED;
}


#endif
