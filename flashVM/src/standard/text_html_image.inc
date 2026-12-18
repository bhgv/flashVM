/* Copyright (c) 2026 bhgv
 * EN: Collect named AS3 images during the existing bounded HTML parse.
 * RU: Собирать именованные изображения AS3 при ограниченном разборе HTML.
 */


/* EN: Parse IMG attributes in [first,last) and report whether src was present.
 * Append a descriptor with a nonempty id and src when images is supplied.
 * RU: Разобрать атрибуты IMG в [first,last) и сообщить, был ли указан src.
 * Если передан images, добавить запись с непустыми id и src. */
bool image_attributes(const char *first, const char *last, fvm_detail::vector<FVM_TextHTMLImage> *images)
{
    FVM_TextHTMLImage image;
    bool has_source = false;
    const char *cursor = first;
    while (cursor < last)
    {
        while (cursor < last && space(*cursor))
        {
            ++cursor;
        }
        const char *name = cursor;
        while (cursor < last && !space(*cursor) && *cursor != '=')
        {
            ++cursor;
        }
        const char *end = cursor;
        while (cursor < last && space(*cursor))
        {
            ++cursor;
        }
        if (cursor == last || *cursor != '=')
        {
            continue;
        }
        ++cursor;
        while (cursor < last && space(*cursor))
        {
            ++cursor;
        }
        const char quote = cursor < last && (*cursor == '"' || *cursor == '\'') ? *cursor++ : 0;
        const char *value = cursor;
        while (cursor < last && (quote ? *cursor != quote : !space(*cursor)))
        {
            ++cursor;
        }
        if (image.id.empty() && equal(name, end, "id"))
        {
            read_attribute(value, cursor, FVM_TEXT_HTML_MAX_BYTES, image.id);
        }
        else if (!has_source && equal(name, end, "src"))
        {
            has_source = true;
            read_attribute(value, cursor, FVM_TEXT_HTML_MAX_BYTES, image.source);
        }
        if (quote && cursor < last)
        {
            ++cursor;
        }
    }
    if (images && !image.id.empty() && !image.source.empty())
    {
        images->push_back(image);
    }
    return has_source;
}
