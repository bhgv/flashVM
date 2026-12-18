/* Copyright (c) 2026 bhgv
 * EN: Collect named AS3 images during the existing bounded HTML parse.
 * RU: Собирать именованные изображения AS3 при ограниченном разборе HTML.
 */


/* EN: Decode the first id and src attributes of IMG in [first,last).
 * Append valid descriptors to images in document order.
 * RU: Декодировать первые id и src тега IMG в [first,last).
 * Добавить правильные записи в images в порядке следования в документе. */
void image_attributes(const char *first, const char *last, fvm_detail::vector<FVM_TextHTMLImage> &images)
{
    FVM_TextHTMLImage image;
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
        else if (image.source.empty() && equal(name, end, "src"))
        {
            read_attribute(value, cursor, FVM_TEXT_HTML_MAX_BYTES, image.source);
        }
        if (quote && cursor < last)
        {
            ++cursor;
        }
    }
    if (!image.id.empty() && !image.source.empty())
    {
        images.push_back(image);
    }
}
