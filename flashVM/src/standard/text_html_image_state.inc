/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep counted AS3 image attributes with the prepared HTML revision.
 * RU: Сохранять атрибуты изображений AS3 в подготовленной версии HTML.
 */


/* [GC:] EN: Copy images into rooted state in document order. Keep the first
 * occurrence of an ID. Return allocation errors before publishing the field.
 * RU: Скопировать images в удерживаемый state в порядке разметки. Сохранить
 * первое вхождение ID. Вернуть ошибки памяти до изменения поля. */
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
        if (table->properties.find(tag.id) != table->properties.end())
        {
            continue;
        }
        FVM_Object *image = 0;
        result = fvm_object_create(context, &image);
        if (result != FVM_OK)
        {
            return result;
        }
        table->properties[tag.id] = object(image);
        FVM_Value source;
        result = fvm_text_owned_bytes(context, tag.source.c_str(), tag.source.size(), source);
        if (result != FVM_OK)
        {
            return result;
        }
        image->properties[FVM_TEXT_HTML_IMAGE_SOURCE] = source;
    }
    return FVM_OK;
}
