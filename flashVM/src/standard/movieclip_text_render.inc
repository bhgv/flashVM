/* Copyright (c) 2026 bhgv
 * EN: Paint owner-local TextField contours at a MovieClip depth, clipped to the transformed viewport.
 * RU: Отрисовка контуров TextField на глубине MovieClip с отсечением по преобразованной области.
 */

/* EN: Emit one text layer through the selected painter.
 * RU: Передать слой текста выбранному растеру. */
FVM_Result paint_text_layer(FVM_Context *c, const FVM_Path *path, const FVM_Affine &world,
    const FVM_TextFieldScrollInfo &viewport, FVM_RasterColor ink, FVM_RasterSurface *surface,
    FVM_MovieRaster *recording = 0, const fvm_detail::vector<size_t> *row_ends = 0)
{
    const bool aa = c->stage_quality != FVM_STAGE_QUALITY_LOW;
    const unsigned long limit = c->runtime->config.memory_limit_bytes;
#ifdef FVM_HAS_AGG
    if (recording && row_ends && !row_ends->empty() && !c->text_row_cache)
    {
        c->text_row_cache = fvm_raster_cache_create(limit, true);
    }
#endif
    return recording ? fvm_movie_raster_text(recording, path, world, viewport, ink, aa, limit,
                           c->text_row_cache, row_ends, c->text_halo_cache)
                     : fvm_paint_text_tile(aa, limit, path, world, viewport, ink, surface);
}

#include "movieclip_text_colors.inc"
#include "movieclip_text_html.inc"


/* [GC:] EN: Paint loaded markup images inside the field's viewport.
 * RU: Отрисовать готовые изображения разметки в области поля. */
FVM_Result render_text_html_images(FVM_Context *context, FVM_Object &field, const FVM_Affine &world,
    const FVM_TextFieldScrollInfo &viewport, const ColorAffine &color, unsigned int depth,
    FVM_RasterSurface *surface, FVM_MovieRaster *recording);


/* [GC:] EN: Export one rooted field into temporary paths and paint through its parent's transform.
 * RU: Скопировать контуры удерживаемого TextField и отрисовать с преобразованием родителя. */
FVM_Result render_text(FVM_Context *c, FVM_Object *field, const FVM_Affine &parent_world,
                       const ColorAffine &parent_color, unsigned int depth, FVM_RasterSurface *surface,
                       FVM_RasterSurface *coverage, FVM_MovieRaster *recording)
{
    const Properties::const_iterator visible = field->properties.find("_visible");
    if (visible != field->properties.end() && visible->second.type == FVM_VALUE_BOOLEAN && !visible->second.boolean)
    {
        return FVM_OK;
    }
    double x, y, rgb;
    FVM_Result result = fvm_textfield_pull(c, field);
    if (result == FVM_OK)
    {
        result = numeric(c, field, "_x", x);
    }
    if (result == FVM_OK)
    {
        result = numeric(c, field, "_y", y);
    }
    if (result == FVM_OK)
    {
        result = numeric(c, field, "textColor", rgb);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_TextFieldScrollInfo viewport;
    viewport.struct_size = sizeof(viewport);
    result = fvm_textfield_scroll_info(c, field, &viewport);
    if (result != FVM_OK || !viewport.clip_width || !viewport.clip_height)
    {
        return result;
    }
    const FVM_Affine offset = {1, 0, 0, 1, x, y};
    const FVM_Affine world = multiply(parent_world, offset);
    ColorAffine transform = parent_color;
    const Properties::const_iterator alpha = field->properties.find("_alpha");
    if (alpha != field->properties.end() && alpha->second.type == FVM_VALUE_NUMBER)
    {
        const double percent = alpha->second.number;
        transform.multiply[3] *= (percent >= 100 ? 100 : percent > 0 ? percent : 0) / 100;
    }
    const Properties::const_iterator authored = field->properties.find("_authorTextAlpha");
    const double opacity = authored != field->properties.end() && authored->second.type == FVM_VALUE_NUMBER ?
        authored->second.number : 100;
    result = paint_text_box(c, field, world, transform, surface, recording);
    if (result == FVM_OK)
    {
        result = render_text_html_images(c, *field, world, viewport, transform, depth, surface, recording);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Path *selection = 0, *caret = 0;
    double selection_rgb = 0, caret_rgb = 0;
    result = fvm_textfield_preview_paths(c, field, &selection, &caret, selection_rgb, caret_rgb);
    OwnedPath selection_owner(selection), caret_owner(caret);
    if (result == FVM_OK && selection && fvm_path_count(selection))
    {
        result = paint_text_layer(c, selection, world, viewport, color(selection_rgb, 100, transform), surface, recording);
    }
    FVM_Path *glyphs = 0;
    fvm_detail::vector<size_t> row_ends;
    bool colored = false;
    if (result == FVM_OK)
    {
        result = paint_html_colors(c, field, world, viewport, transform, rgb, opacity, surface, coverage,
            recording, colored);
    }
    if (result == FVM_OK && !colored)
    {
        result = paint_text_colors(c, field, world, viewport, transform, surface, coverage, recording, colored);
    }
    if (result == FVM_OK && !colored)
    {
        result = fvm_textfield_visible_path(c, field, 0, 0, &glyphs, recording ? &row_ends : 0);
    }
    OwnedPath owner(glyphs);
#if defined(FVM_HAS_FONTS) && defined(FVM_HAS_AGG) && defined(RENDER_JOBS)
    if (result == FVM_OK && recording && (colored || !row_ends.empty()))
    {
        fvm_textfield_prepare_halo(*c, *field, world, viewport, *recording, rgb);
    }
#endif
    if (result == FVM_OK && glyphs && fvm_path_count(glyphs))
    {
        result = paint_text_layer(c, glyphs, world, viewport, color(rgb, opacity, transform), surface, recording, &row_ends);
        if (result == FVM_OK && coverage)
        {
            const FVM_RasterColor opaque = {255, 255, 255, 255};
            result = paint_text_layer(c, glyphs, world, viewport, opaque, coverage);
        }
    }
    if (result == FVM_OK && caret && fvm_path_count(caret))
    {
        result = paint_text_layer(c, caret, world, viewport, color(caret_rgb, 100, transform), surface, recording);
    }
    return result;
}
