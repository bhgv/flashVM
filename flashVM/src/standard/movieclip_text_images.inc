/* Copyright (c) 2026 bhgv
 * [GC:] EN: Paint a field's markup images at layout positions without moving their instances.
 * RU: Отрисовывать изображения разметки в позициях раскладки без перемещения их экземпляров.
 */


/* [GC:] EN: Clip the image layer to the transformed field viewport.
 * RU: Отсечь слой изображений по преобразованной области поля. */
FVM_Result render_text_html_images(FVM_Context *context, FVM_Object &field, const FVM_Affine &world,
    const FVM_TextFieldScrollInfo &viewport, const ColorAffine &color, unsigned int depth,
    FVM_RasterSurface *surface, FVM_MovieRaster *recording)
{
    fvm_detail::vector<FVM_TextFieldImageBox> boxes;
    FVM_Result result = fvm_textfield_image_boxes(field, viewport, boxes);
    if (result != FVM_OK || boxes.empty())
    {
        return result;
    }
    FVM_PathBounds clip_box = {};
    clip_box.x_min = viewport.clip_x;
    clip_box.y_min = viewport.clip_y;
    clip_box.x_max = viewport.clip_x + viewport.clip_width;
    clip_box.y_max = viewport.clip_y + viewport.clip_height;
    MaskRecording temporary;
    bool clipped = false;
    for (size_t i = 0; i < boxes.size(); ++i)
    {
        const FVM_TextFieldImageBox &box = boxes[i];
        if (box.x >= clip_box.x_max || box.y >= clip_box.y_max ||
            box.x + box.width <= clip_box.x_min || box.y + box.height <= clip_box.y_min)
        {
            continue;
        }
        FVM_PathBounds source;
        result = fvm_movieclip_query_bounds(context, box.object, identity(), true, true, source);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!(source.x_max > source.x_min && source.y_max > source.y_min))
        {
            continue;
        }
        if (!clipped)
        {
            result = viewport_group(surface, clip_box, world, temporary, recording);
            if (result != FVM_OK)
            {
                return result;
            }
            clipped = true;
        }
        const double sx = box.width / (source.x_max - source.x_min);
        const double sy = box.height / (source.y_max - source.y_min);
        const FVM_Affine local = {sx, 0, 0, sy, box.x - source.x_min * sx, box.y - source.y_min * sy};
        const FVM_Affine matrix = multiply(world, local);
        result = render(context, box.object, surface, color, depth + 1, &matrix, 0, 0, 0, 0, recording);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return finish_viewport(context, temporary, surface, FVM_OK);
}
