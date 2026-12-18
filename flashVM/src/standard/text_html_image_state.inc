/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep counted AS3 image attributes with the prepared HTML revision.
 * RU: Сохранять атрибуты изображений AS3 в подготовленной версии HTML.
 */


/* [GC:] EN: Store images by text position and index the first occurrence of each ID.
 * RU: Сохранить изображения по позиции в тексте и индекс первого вхождения ID. */
FVM_Result store_images(FVM_Object &state, const fvm_detail::vector<FVM_TextHTMLImage> &images)
{
    if (images.empty())
    {
        return FVM_OK;
    }
    FVM_Context *context = state.owner;
    FVM_Object *table = 0;
    FVM_Result result = fvm_object_create(context, &table);
    if (result != FVM_OK)
    {
        return result;
    }
    state.properties[FVM_TEXT_HTML_IMAGES] = object(table);
    for (size_t i = 0; i < images.size(); ++i)
    {
        const FVM_TextHTMLImage &tag = images[i];
        FVM_Object *image = 0;
        result = fvm_object_create(context, &image);
        if (result != FVM_OK)
        {
            return result;
        }
        table->indexed[static_cast<unsigned long>(tag.byte)] = object(image);
        if (!tag.id.empty() && table->properties.find(tag.id) == table->properties.end())
        {
            table->properties[tag.id] = object(image);
        }
        FVM_Value source;
        result = fvm_text_owned_bytes(context, tag.source.c_str(), tag.source.size(), source);
        if (result != FVM_OK)
        {
            return result;
        }
        image->properties[FVM_TEXT_HTML_IMAGE_SOURCE] = source;
        image->properties[FVM_TEXT_HTML_IMAGE_WIDTH] = fvm_movieclip_storage::number(tag.width);
        image->properties[FVM_TEXT_HTML_IMAGE_HEIGHT] = fvm_movieclip_storage::number(tag.height);
        image->properties[FVM_TEXT_HTML_IMAGE_HSPACE] = fvm_movieclip_storage::number(tag.hspace);
        image->properties[FVM_TEXT_HTML_IMAGE_VSPACE] = fvm_movieclip_storage::number(tag.vspace);
        fvm_value_boolean(&image->properties[FVM_TEXT_HTML_IMAGE_RIGHT], tag.right);
    }
    return FVM_OK;
}
