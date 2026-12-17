/* Copyright (c) 2026 bhgv
 * EN: Apply cached CSS paint values in the ordinary HTML parser's tag scopes.
 * RU: Применять сохранённые значения CSS внутри тегов штатного HTML-анализатора.
 */


/* EN: Fold the same counted ASCII selectors as the AS3 StyleSheet table.
 * RU: Привести к нижнему регистру селекторы ASCII по правилам таблицы StyleSheet. */
fvm_detail::string selector(const char *first, const char *last, bool by_class)
{
    fvm_detail::vector<char> key;
    if (by_class)
    {
        key.push_back('.');
    }
    for (; first < last; ++first)
    {
        key.push_back(lower(*first));
    }
    return fvm_detail::string(key.begin(), key.size());
}


/* EN: Apply a Boolean style choice to one inherited font bit.
 * RU: Применить логическое свойство стиля к одному флагу начертания. */
void css_bit(const FVM_Value &value, unsigned int bit, unsigned int &variant)
{
    if (value.type == FVM_VALUE_BOOLEAN)
    {
        variant = value.boolean ? variant | bit : variant & ~bit;
    }
}


/* [GC:] EN: Read previously converted values from one managed selector.
 * RU: Прочитать ранее преобразованные значения сохранённого селектора. */
void css_rule(const FVM_Object &sheet, const fvm_detail::string &key, FontStyle &style)
{
    using namespace fvm_movieclip_storage;
    const Properties::const_iterator rule = sheet.properties.find(key);
    if (rule == sheet.properties.end() || rule->second.type != FVM_VALUE_OBJECT)
    {
        return;
    }
    FVM_Object *entry = rule->second.object;
    if (!entry || !entry->resource_result_valid || entry->resource_result.type != FVM_VALUE_OBJECT)
    {
        return;
    }
    FVM_Object *format = entry->resource_result.object;
    FVM_Value value;
    if (field(format, "color", value) == FVM_OK && value.type == FVM_VALUE_NUMBER)
    {
        style.rgb = static_cast<unsigned long>(value.number);
    }
    if (field(format, "size", value) == FVM_OK && value.type == FVM_VALUE_NUMBER &&
        value.number >= 1 && value.number <= FVM_TEXT_HTML_MAX_SIZE)
    {
        style.size = static_cast<unsigned long>(value.number);
    }
    if (field(format, "font", value) == FVM_OK && value.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&value) <= FVM_TEXT_FONT_MAX_NAME)
    {
        style.face = fvm_detail::string(value.string, fvm_value_string_size(&value));
    }
    if (field(format, "bold", value) == FVM_OK)
    {
        css_bit(value, FVM_TEXT_FONT_BOLD, style.variant);
    }
    if (field(format, "italic", value) == FVM_OK)
    {
        css_bit(value, FVM_TEXT_FONT_ITALIC, style.variant);
    }
    if (field(format, "underline", value) == FVM_OK && value.type == FVM_VALUE_BOOLEAN)
    {
        style.underline = value.boolean ? FVM_TEXT_UNDERLINE_ON : FVM_TEXT_UNDERLINE_OFF;
    }
    if (entry->properties.find("kerning") != entry->properties.end() &&
        field(format, "kerning", value) == FVM_OK && value.type == FVM_VALUE_BOOLEAN)
    {
        style.kerning = value.boolean != 0;
    }
}


/* EN: Read the class attribute without treating tags or neighboring attributes as selectors.
 * RU: Прочитать атрибут class, не принимая теги и соседние атрибуты за селекторы. */
void css_classes(const FVM_Object &sheet, const char *cursor, const char *end, FontStyle &style)
{
    while (cursor < end)
    {
        while (cursor < end && space(*cursor))
        {
            ++cursor;
        }
        const char *key = cursor;
        while (cursor < end && !space(*cursor) && *cursor != '=')
        {
            ++cursor;
        }
        const char *key_end = cursor;
        while (cursor < end && space(*cursor))
        {
            ++cursor;
        }
        if (cursor >= end || *cursor != '=')
        {
            continue;
        }
        ++cursor;
        while (cursor < end && space(*cursor))
        {
            ++cursor;
        }
        const char quote = cursor < end && (*cursor == '"' || *cursor == '\'') ? *cursor++ : 0;
        const char *value = cursor;
        while (cursor < end && (quote ? *cursor != quote : !space(*cursor)))
        {
            ++cursor;
        }
        if (equal(key, key_end, "class"))
        {
            for (const char *name = value; name < cursor;)
            {
                if (space(*name))
                {
                    ++name;
                    continue;
                }
                const char *last = name;
                while (last < cursor && !space(*last))
                {
                    ++last;
                }
                css_rule(sheet, selector(name, last, true), style);
                name = last;
            }
            return;
        }
        if (quote && cursor < end)
        {
            ++cursor;
        }
    }
}


/* EN: Push inherited CSS for a tag or unwind its matching scope on close.
 * RU: Поместить наследуемый CSS тега в стек либо закрыть соответствующую область. */
bool stylesheet_scope(const FVM_Object &sheet, const char *name, const char *after, const char *end,
    bool close, bool font, unsigned long base_size, fvm_detail::vector<FontStyle> &styles,
    fvm_detail::vector<fvm_detail::string> &tags)
{
    const fvm_detail::string tag = selector(name, after, false);
    if (close)
    {
        for (size_t i = tags.size(); i; --i)
        {
            if (tags[i - 1] == tag)
            {
                tags.resize(i - 1);
                styles.resize(i);
                break;
            }
        }
        return true;
    }
    if (styles.size() >= FVM_TEXT_HTML_MAX_NESTING)
    {
        return false;
    }
    FontStyle style = styles.back();
    css_rule(sheet, tag, style);
    css_classes(sheet, after, end, style);
    styles.push_back(font ? attributes(after, end, style, base_size) : style);
    tags.push_back(tag);
    return true;
}
