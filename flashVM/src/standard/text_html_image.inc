/* Copyright (c) 2026 bhgv
 * EN: Collect named AS3 images during the existing bounded HTML parse.
 * RU: Собирать именованные изображения AS3 при ограниченном разборе HTML.
 */


/* EN: Read a nonnegative pixel prefix from an IMG attribute, truncating fractions.
 * RU: Прочитать неотрицательное число пикселей из атрибута IMG, отбрасывая дробь. */
double image_pixels(const char *first, const char *last, double fallback)
{
    while (first < last && space(*first))
    {
        ++first;
    }
    if (first < last && *first == '+')
    {
        ++first;
    }
    if (first == last || *first < '0' || *first > '9')
    {
        return fallback;
    }
    const double limit = 1000000; /* Shared layout extent limit. */
    double value = 0;
    while (first < last && *first >= '0' && *first <= '9')
    {
        value = value * 10 + (*first++ - '0');
        if (value > limit)
        {
            return limit;
        }
    }
    return value;
}


/* EN: Report whether IMG supplies src. Retain the descriptor at byte when src is nonempty.
 * RU: Проверить наличие src у IMG и сохранить запись для позиции byte, если src непуст. */
bool image_attributes(const char *first, const char *last, size_t byte, fvm_detail::vector<FVM_TextHTMLImage> *images)
{
    FVM_TextHTMLImage image = {fvm_detail::string(), fvm_detail::string(), byte, 0, 0, 8, 8, false};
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
        else if (equal(name, end, "width"))
        {
            image.width = image_pixels(value, cursor, 0);
        }
        else if (equal(name, end, "height"))
        {
            image.height = image_pixels(value, cursor, 0);
        }
        else if (equal(name, end, "hspace"))
        {
            image.hspace = image_pixels(value, cursor, 8);
        }
        else if (equal(name, end, "vspace"))
        {
            image.vspace = image_pixels(value, cursor, 8);
        }
        else if (equal(name, end, "align"))
        {
            image.right = equal(value, cursor, "right");
        }
        if (quote && cursor < last)
        {
            ++cursor;
        }
    }
    if (images && !image.source.empty())
    {
        images->push_back(image);
    }
    return has_source;
}
