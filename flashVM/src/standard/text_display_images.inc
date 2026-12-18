/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve image boxes from the current revision of the field.
 * RU: Получать прямоугольники изображений из текущей версии поля.
 */


/* EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_image_boxes(FVM_Object &object, const FVM_TextFieldScrollInfo &viewport,
                                    fvm_detail::vector<FVM_TextFieldImageBox> &boxes)
{
    if (!fvm_textfield_wraps_markup(object))
    {
        return FVM_OK;
    }
    Field &field = *static_cast<Field *>(object.resource);
    FVM_Object *markup = field_markup(field);
    FVM_Object *table = 0;
    if (!markup || fvm_movieclip_storage::private_object(markup, FVM_TEXT_HTML_IMAGES, table) != FVM_OK)
    {
        return FVM_OK;
    }
    const FVM_Result result = ensure_layout(object.owner, &field);
    if (result != FVM_OK)
    {
        return result;
    }
    const fvm_detail::vector<FVM_TextLayoutImage> &images = fvm_text_layout_images(*field.layout);
    const double x = viewport.clip_x + viewport.offset_x + field.current.left_margin + field.current.block_indent;
    const double y = viewport.clip_y + viewport.offset_y;
    for (size_t i = 0; i < images.size(); ++i)
    {
        const FVM_TextLayoutImage &placed = images[i];
        const fvm_movieclip_storage::Slots::const_iterator descriptor = table->indexed.find(placed.byte);
        FVM_Object *content = 0;
        if (descriptor != table->indexed.end() && fvm_movieclip_storage::private_object(descriptor->second.object,
            FVM_TEXT_HTML_IMAGE_OBJECT, content) == FVM_OK && content)
        {
            const FVM_TextFieldImageBox box = {content, x + placed.x, y + placed.y, placed.width, placed.height};
            boxes.push_back(box);
        }
    }
    return FVM_OK;
}
