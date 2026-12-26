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


/* EN: Copy counted bytes, open face index at pixels and transfer the handle via out.
 * RU: Скопировать bytes размера size, открыть index при pixels и передать дескриптор в out. */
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


/* EN: Delete caller-owned font or null on the owner thread; release native resources.
 * RU: Удалить font (или null) в потоке владельца и освободить нативные ресурсы. */
extern "C" void fvm_font_destroy(FVM_Font *font)
{
    delete font;
}


/* EN: Copy ascender, descender, line height and glyph count from borrowed font to out.
 * RU: Скопировать высоты, шаг строк и число глифов заимствованного font в out. */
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


/* EN: Read declared average horizontal advance from borrowed font, not sampled text.
 * Write out in pixels; clear on failure. RU: Читать среднюю ширину из font, а не строки;
 * записать out в пикселях, сбросить при отказе. */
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


/* EN: Copy underline center/thickness into out, y down, using FreeType-normalized data.
 * RU: Скопировать центр/толщину в out, ось y вниз, из нормализованных FreeType метрик. */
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


/* EN: Read glyph ID for a Unicode scalar or zero if absent; borrow font.
 * RU: Прочитать ID глифа для unicode либо ноль, заимствовать font. */
extern "C" unsigned int fvm_font_char(const FVM_Font *font, unsigned int unicode)
{
    return font && unicode <= 0x10ffff ? FT_Get_Char_Index(font->face, unicode) : 0;
}


/* EN: Outline callback state; path owns contours, status records failure.
 * RU: Состояние обратного вызова; path хранит контуры, status фиксирует отказ. */
struct OutlineCopy
{
    FVM_Path *path;
    FVM_Result status;
    bool open;
};


/* EN: Append verb and up to three FT vectors to the borrowed builder, return FT status.
 * RU: Добавить verb и до трёх векторов FT в builder, вернуть статус FT. */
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


/* EN: Start a contour at to, using borrowed callback user state.
 * RU: Начать контур в to, заимствовать состояние user. */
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


/* EN: Append a line to to using the callback state user.
 * RU: Добавить отрезок до to через состояние user. */
static int outline_line(const FT_Vector *to, void *user)
{
    return add_outline((OutlineCopy *)user, FVM_PATH_LINE, to);
}


/* EN: Append quadratic curve control/to through user; report FT failure.
 * RU: Добавить квадратичную кривую control/to через user, сообщить отказ FT. */
static int outline_conic(const FT_Vector *control, const FT_Vector *to, void *user)
{
    return add_outline((OutlineCopy *)user, FVM_PATH_QUADRATIC, control, to);
}


/* EN: Append cubic controls and endpoint through the borrowed state user.
 * RU: Добавить кубическую кривую с контрольными точками и концом через user. */
static int outline_cubic(const FT_Vector *a, const FT_Vector *b, const FT_Vector *to, void *user)
{
    return add_outline((OutlineCopy *)user, FVM_PATH_CUBIC, a, b, to);
}


/* EN: Copy glyph from owner-thread font to an owned path out, with advances ax/ay.
 * RU: Скопировать glyph из font в независимый path out и продвижения ax/ay. */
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
/* EN: Copy counted bytes, open face index at pixels and transfer the handle via out.
 * RU: Скопировать bytes размера size, открыть index при pixels и передать дескриптор в out. */
extern "C" FVM_Result fvm_font_read(const void *, size_t, long, double, FVM_Font **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return FVM_UNSUPPORTED;
}


/* EN: Delete caller-owned font or null on the owner thread; release native resources.
 * RU: Удалить font (или null) в потоке владельца и освободить нативные ресурсы. */
extern "C" void fvm_font_destroy(FVM_Font *)
{
}


/* EN: Copy ascender, descender, line height and glyph count from borrowed font to out.
 * RU: Скопировать высоты, шаг строк и число глифов заимствованного font в out. */
extern "C" FVM_Result fvm_font_metrics(const FVM_Font *, FVM_FontMetrics *)
{
    return FVM_UNSUPPORTED;
}


/* EN: NO_FONTS clears out and returns UNSUPPORTED for a valid result pointer.
 * RU: NO_FONTS сбрасывает out и возвращает UNSUPPORTED. */
extern "C" FVM_Result fvm_font_average_width(const FVM_Font *, double *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    return FVM_UNSUPPORTED;
}


/* EN: NO_FONTS preserves underline ABI and clears valid out.
 * RU: NO_FONTS сохраняет ABI подчёркивания и сбрасывает out. */
extern "C" FVM_Result fvm_font_underline_metrics(const FVM_Font *, FVM_FontUnderlineMetrics *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    std::memset(out, 0, sizeof(*out));
    return FVM_UNSUPPORTED;
}


/* EN: Read glyph ID for a Unicode scalar or zero if absent; borrow font.
 * RU: Прочитать ID глифа для unicode либо ноль, заимствовать font. */
extern "C" unsigned int fvm_font_char(const FVM_Font *, unsigned int)
{
    return 0;
}


/* EN: Copy glyph from owner-thread font to an owned path out, with advances ax/ay.
 * RU: Скопировать glyph из font в независимый path out и продвижения ax/ay. */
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
