/* Copyright (c) 2026 bhgv
 * EN: Parse FONT attributes, including counted faces and relative sizes.
 * RU: Разбирать атрибуты FONT, включая имена шрифтов и относительные размеры.
 */


/* EN: Decode the attribute [first,last) into text, bounded by limit UTF-8 bytes.
 * RU: Декодировать атрибут [first,last) в text, ограничив его limit байтами UTF-8. */
void read_attribute(const char *first, const char *last, size_t limit, fvm_detail::string &text)
{
    while (first < last && space(*first))
    {
        ++first;
    }
    while (first < last && space(last[-1]))
    {
        --last;
    }
    fvm_detail::vector<char> decoded;
    const char *p = first;
    while (p < last && decoded.size() < limit)
    {
        if (*p == '&')
        {
            const char *end = p + 1;
            while (end < last && end - p < 16 && *end != ';' && !space(*end))
            {
                ++end;
            }
            unsigned long scalar = 0;
            char encoded[4];
            size_t length = 0;
            if (end < last && *end == ';' && entity(p + 1, end, scalar) && scalar &&
                fvm_utf8_write(scalar, encoded, sizeof(encoded), &length) == FVM_UTF8_OK)
            {
                for (size_t i = 0; i < length; ++i)
                {
                    decoded.push_back(encoded[i]);
                }
                p = end + 1;
                continue;
            }
        }
        if (!*p)
        {
            return;
        }
        decoded.push_back(*p++);
    }
    if (p == last && !decoded.empty() && decoded.size() <= limit &&
        fvm_utf8_validate(decoded.begin(), decoded.size(), 0) == FVM_UTF8_OK)
    {
        text = fvm_detail::string(decoded.begin(), decoded.size());
    }
}


/* EN: Parse a Flash decimal prefix and resolve a leading relative sign against the inherited size.
 * RU: Прочитать десятичный префикс Flash и применить начальный относительный знак к размеру родителя. */
unsigned long font_size(const char *first, const char *last, unsigned long inherited)
{
    const bool relative = first < last && (*first == '+' || *first == '-');
    while (first < last && space(*first))
    {
        ++first;
    }
    const bool negative = first < last && *first == '-';
    if (first < last && (*first == '+' || negative))
    {
        ++first;
    }
    if (first == last || *first < '0' || *first > '9')
    {
        return 0;
    }
    unsigned long size = 0;
    for (const char *p = first; p < last && *p >= '0' && *p <= '9'; ++p)
    {
        size = (size * 10 + static_cast<unsigned long>(*p - '0')) & FVM_UINT32_MASK;
    }
    size = ((negative ? 0UL - size : size) + (relative ? inherited : 0)) & FVM_UINT32_MASK;
    if (!size || (size & FVM_UINT32_SIGN_BIT))
    {
        return 1;
    }
    return size > FVM_TEXT_HTML_FLASH_MAX_SIZE ? FVM_TEXT_HTML_FLASH_MAX_SIZE : size;
}


/* EN: Read quoted or unquoted color, kerning, size and face from a FONT tag.
 * RU: Прочитать атрибуты цвета, кернинга, размера и шрифта FONT. */
FontStyle attributes(const char *first, const char *last, FontStyle inherited, unsigned long base_size)
{
    bool color_seen = false, kerning_seen = false, size_seen = false, face_seen = false;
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
        if (cursor == last)
        {
            break;
        }
        if (*cursor != '=')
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
        if (!color_seen && equal(name, end, "color") && cursor - value == 7 && *value == '#')
        {
            color_seen = true;
            unsigned long color = 0;
            const char *p = value + 1;
            for (; p < cursor; ++p)
            {
                const unsigned nibble = digit(*p);
                if (nibble >= 16)
                {
                    break;
                }
                color = color * 16 + nibble;
            }
            if (p == cursor)
            {
                inherited.rgb = color;
            }
        }
        if (!kerning_seen && equal(name, end, "kerning") && cursor - value == 1 && (*value == '0' || *value == '1'))
        {
            kerning_seen = true;
            inherited.kerning = *value == '1';
        }
        if (!size_seen && equal(name, end, "size"))
        {
            size_seen = true;
            const unsigned long size = font_size(value, cursor, inherited.size ? inherited.size : base_size);
            if (size)
            {
                inherited.size = size;
            }
        }
        if (!face_seen && equal(name, end, "face"))
        {
            face_seen = true;
            read_attribute(value, cursor, FVM_TEXT_FONT_MAX_NAME, inherited.face);
        }
        if (quote && cursor < last)
        {
            ++cursor;
        }
    }
    return inherited;
}
