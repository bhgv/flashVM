/* Copyright (c) 2026 bhgv
 * EN: Owned font loading, scalar metrics and detached outlines; NO_FONTS ABI.
 * RU: Загрузка шрифтов, скалярные метрики и независимые контуры; ABI NO_FONTS.
 */
#include "flashvm/font.h"
#include "font_face.hpp"
#include "font_shape_constants.h"
#include <cstring>
#include <climits>
#include <new>

#ifdef FVM_HAS_FONTS
#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H


/* Read font. */
extern "C" FVM_Result fvm_font_read(const void *bytes, size_t size, long index, double pixels, FVM_Font **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!bytes || !size || size > 32 * 1024 * 1024 || index < 0 || !(pixels > 0 && pixels <= 4096))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Font *font = new (std::nothrow) FVM_Font;
    if (!font)
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        font->bytes.resize(size);
    }
    catch (...)
    {
        delete font;
        return FVM_OUT_OF_MEMORY;
    }
    std::memcpy(font->bytes.begin(), bytes, size);
    FT_Error err = FT_Init_FreeType(&font->library);
    if (!err)
    {
        err = FT_New_Memory_Face(font->library, font->bytes.begin(), (FT_Long)size, index, &font->face);
    }
    if (!err)
    {
        err = FT_Set_Char_Size(font->face, 0, (FT_F26Dot6)(pixels * 64 + 0.5), 72, 72);
    }
    if (!err)
    {
        err = FT_Select_Charmap(font->face, FT_ENCODING_UNICODE);
    }
    if (err)
    {
        delete font;
        return err == FT_Err_Out_Of_Memory ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
    }
    font->shaper = hb_ft_font_create_referenced(font->face);
    if (font->shaper == hb_font_get_empty())
    {
        delete font;
        return FVM_OUT_OF_MEMORY;
    }

    /* Computation / Вычисление и обновление состояния. */
    hb_ft_font_set_load_flags(font->shaper, FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP);
    *out = font;
    return FVM_OK;
}


/* Destroy font. */
extern "C" void fvm_font_destroy(FVM_Font *font)
{
    delete font;
}


/* Compute and return font metrics. */
extern "C" FVM_Result fvm_font_metrics(const FVM_Font *font, FVM_FontMetrics *out)
{
    if (!font || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Computation / Вычисление и обновление состояния. */
    out->ascent = font->face->size->metrics.ascender / 64.0;
    out->descent = -font->face->size->metrics.descender / 64.0;
    out->line_height = font->face->size->metrics.height / 64.0;
    out->glyph_count = (unsigned int)font->face->num_glyphs;
    return FVM_OK;
}


/* Use the face's declared average horizontal advance, never a sampled string. */
extern "C" FVM_Result fvm_font_average_width(const FVM_Font *font, double *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!font)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!FT_IS_SCALABLE(font->face))
    {
        return FVM_UNSUPPORTED;
    }
    const TT_OS2 *table = (const TT_OS2 *)FT_Get_Sfnt_Table(font->face, ft_sfnt_os2);
    if (!table || table->version == FVM_FONT_OS2_MISSING_VERSION || table->xAvgCharWidth <= 0)
    {
        return FVM_UNSUPPORTED;
    }
    double width = FT_MulFix(table->xAvgCharWidth, font->face->size->metrics.x_scale) / FVM_FONT_METRIC_UNITS_PER_PIXEL;
    if (!(width > 0 && width <= FVM_FONT_AVERAGE_MAX_EXTENT))
    {
        return FVM_UNSUPPORTED;
    }
    *out = width;
    return FVM_OK;
}


/* Scale the face's underline center/thickness, keeping y-down output consistent
 * with glyph outlines. FreeType normalizes source-format post metrics for us. */
extern "C" FVM_Result fvm_font_underline_metrics(const FVM_Font *font, FVM_FontUnderlineMetrics *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    std::memset(out, 0, sizeof(*out));
    if (!font)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!FT_IS_SCALABLE(font->face))
    {
        return FVM_UNSUPPORTED;
    }
    double center = -FT_MulFix(font->face->underline_position, font->face->size->metrics.y_scale) / 64.0;
    double thickness = FT_MulFix(font->face->underline_thickness, font->face->size->metrics.y_scale) / 64.0;
    if (!(center >= -FVM_FONT_UNDERLINE_MAX_EXTENT && center <= FVM_FONT_UNDERLINE_MAX_EXTENT && thickness > 0 &&
          thickness <= FVM_FONT_UNDERLINE_MAX_EXTENT))
    {
        return FVM_UNSUPPORTED;
    }
    out->center_y = center;
    out->thickness = thickness;
    return FVM_OK;
}


/* Compute and return font char. */
extern "C" unsigned int fvm_font_char(const FVM_Font *font, unsigned int unicode)
{
    return font && unicode <= 0x10ffff ? FT_Get_Char_Index(font->face, unicode) : 0;
}


/* Define OutlineCopy struct and its representation. */
struct OutlineCopy
{
    FVM_Path *path;
    FVM_Result status;
    bool open;
};


/* Add outline. */
static int
add_outline(OutlineCopy *copy, FVM_PathVerb verb, const FT_Vector *a, const FT_Vector *b = 0, const FT_Vector *c = 0)
{
    FVM_PathCommand command;


    /* Computation / Вычисление и обновление состояния. */
    std::memset(&command, 0, sizeof(command));
    command.verb = verb;
    const FT_Vector *v[3] = {a, b, c};
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (v[i])
        {
            command.x[i] = v[i]->x / 64.0;
            command.y[i] = -v[i]->y / 64.0;
        }
    }
    copy->status = fvm_path_add(copy->path, &command);
    return copy->status == FVM_OK ? 0 : 1;
}


/* Compute and return outline move. */
static int outline_move(const FT_Vector *to, void *user)
{
    OutlineCopy *copy = (OutlineCopy *)user;
    if (copy->open && add_outline(copy, FVM_PATH_CLOSE, 0))
    {
        return 1;
    }
    copy->open = true;
    return add_outline(copy, FVM_PATH_MOVE, to);
}


/* Compute and return outline line. */
static int outline_line(const FT_Vector *to, void *user)
{
    return add_outline((OutlineCopy *)user, FVM_PATH_LINE, to);
}


/* Compute and return outline conic. */
static int outline_conic(const FT_Vector *control, const FT_Vector *to, void *user)
{
    return add_outline((OutlineCopy *)user, FVM_PATH_QUADRATIC, control, to);
}


/* Compute and return outline cubic. */
static int outline_cubic(const FT_Vector *a, const FT_Vector *b, const FT_Vector *to, void *user)
{
    return add_outline((OutlineCopy *)user, FVM_PATH_CUBIC, a, b, to);
}


/* Compute and return font glyph. */
extern "C" FVM_Result fvm_font_glyph(FVM_Font *font, unsigned int glyph, FVM_Path **out, double *ax, double *ay)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!font || glyph >= (unsigned long)font->face->num_glyphs || !ax || !ay)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FT_Error err = FT_Load_Glyph(font->face, glyph, FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP);
    if (err)
    {
        return err == FT_Err_Out_Of_Memory ? FVM_OUT_OF_MEMORY : FVM_ERROR;
    }
    if (font->face->glyph->format != FT_GLYPH_FORMAT_OUTLINE)
    {
        return FVM_UNSUPPORTED;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Path *path = 0;
    FVM_Result status = fvm_path_create(&path);
    if (status != FVM_OK)
    {
        return status;
    }

    /* Initialization / Инициализация локального состояния. */
    OutlineCopy copy = {path, FVM_OK, false};
    FT_Outline_Funcs callbacks = {outline_move, outline_line, outline_conic, outline_cubic, 0, 0};
    err = FT_Outline_Decompose(&font->face->glyph->outline, &callbacks, &copy);
    if (!err && copy.open)
    {
        err = add_outline(&copy, FVM_PATH_CLOSE, 0);
    }
    if (err)
    {
        fvm_path_destroy(path);
        return copy.status != FVM_OK ? copy.status : FVM_ERROR;
    }

    /* Computation / Вычисление и обновление состояния. */
    *ax = font->face->glyph->advance.x / 64.0;
    *ay = -font->face->glyph->advance.y / 64.0;
    *out = path;
    return FVM_OK;
}


#else
/* Read font. */
extern "C" FVM_Result fvm_font_read(const void *, size_t, long, double, FVM_Font **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return FVM_UNSUPPORTED;
}


/* Destroy font. */
extern "C" void fvm_font_destroy(FVM_Font *)
{
}


/* Compute and return font metrics. */
extern "C" FVM_Result fvm_font_metrics(const FVM_Font *, FVM_FontMetrics *)
{
    return FVM_UNSUPPORTED;
}


/* Disabled profiles return an empty scalar rather than an invented font metric. */
extern "C" FVM_Result fvm_font_average_width(const FVM_Font *, double *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return FVM_UNSUPPORTED;
}


/* Preserve the underline ABI with explicit empty output in a NO_FONTS build. */
extern "C" FVM_Result fvm_font_underline_metrics(const FVM_Font *, FVM_FontUnderlineMetrics *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    std::memset(out, 0, sizeof(*out));
    return FVM_UNSUPPORTED;
}


/* Compute and return font char. */
extern "C" unsigned int fvm_font_char(const FVM_Font *, unsigned int)
{
    return 0;
}


/* Compute and return font glyph. */
extern "C" FVM_Result fvm_font_glyph(FVM_Font *, unsigned int, FVM_Path **out, double *, double *)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return FVM_UNSUPPORTED;
}


#endif
