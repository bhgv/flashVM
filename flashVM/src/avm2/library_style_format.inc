/* Copyright (c) 2026 bhgv
 * EN: Convert CSS style values into the native AS3 TextFormat representation.
 * RU: Преобразовать значения стиля CSS в нативный TextFormat AS3.
 */

#define FVM_AVM2_CSS_RGB_MASK 0xFFFFFFUL /* Color in a CSS text style occupies 24 bits. */
#define FVM_AVM2_CSS_COLOR_BASE 16       /* Radix of a # color literal. */


/* EN: Select the conversion for each CSS property.
 * RU: Выбрать преобразование для каждого свойства CSS. */
enum CssValue
{
    CssText, CssFamily, CssColor, CssSize, CssInteger, CssDecimal, CssKerning, CssChoice
};


/* EN: Map a style member to a TextFormat property and its value rules.
 * RU: Связать член стиля со свойством TextFormat и правилами преобразования. */
struct CssProperty
{
    const char *input;  /* ActionScript camel-case spelling. */
    const char *output; /* Name consumed by the ordinary TextFormat setter. */
    CssValue kind;      /* Conversion applied before the setter. */
    const char *on;     /* Positive spelling for a two-way choice. */
    const char *off;    /* Negative spelling for a two-way choice. */
};

const CssProperty CssProperties[] = {
    {"color", "color", CssColor, 0, 0}, {"display", "display", CssText, 0, 0},
    {"fontFamily", "font", CssFamily, 0, 0}, {"fontSize", "size", CssSize, 0, 0},
    {"fontStyle", "italic", CssChoice, "italic", "normal"},
    {"fontWeight", "bold", CssChoice, "bold", "normal"},
    {"kerning", "kerning", CssKerning, 0, 0}, {"leading", "leading", CssInteger, 0, 0},
    {"letterSpacing", "letterSpacing", CssDecimal, 0, 0},
    {"marginLeft", "leftMargin", CssInteger, 0, 0}, {"marginRight", "rightMargin", CssInteger, 0, 0},
    {"textAlign", "align", CssText, 0, 0}, {"textDecoration", "underline", CssChoice, "underline", "none"},
    {"textIndent", "indent", CssInteger, 0, 0}
}; /* CSS property names and TextFormat fields supported by StyleSheet.transform. */


/* EN: Normalize generic device fonts and retain each named fallback in order.
 * RU: Подставить общие семейства устройств и сохранить порядок списков шрифтов. */
FVM_Result css_fonts(Script &script, FVM_Value &text)
{
    const size_t count = fvm_value_string_size(&text);
    fvm_detail::vector<char> fonts;
    for (size_t first = 0; first < count;)
    {
        const FVM_Result result = script.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        while (first < count && text.string[first] && std::strchr(" \t\r\n\f", text.string[first]))
        {
            ++first;
        }
        const size_t last = separator(text.string, first, count, ",");
        if (first < last)
        {
            const fvm_detail::string family(text.string + first, last - first);
            if (!fonts.empty())
            {
                fonts.push_back(',');
            }
            const char *alias = family == "serif" ? "_serif" : family == "sans-serif" ? "_sans" :
                family == "mono" ? "_typewriter" : 0;
            const char *bytes = alias ? alias : family.c_str();
            const size_t length = alias ? std::strlen(alias) : family.size();
            for (size_t i = 0; i < length; ++i)
            {
                fonts.push_back(bytes[i]);
            }
        }
        first = last < count ? last + 1 : last;
    }
    return fvm_native_result(script.context, fvm_value_string_bytes(&text, fonts.begin(), fonts.size()), &text);
}


/* EN: Convert a counted CSS value with the VM's shared numeric parsers.
 * RU: Преобразовать значение CSS заданной длины штатными числовыми анализаторами. */
FVM_Result css_scalar(Script &script, const CssProperty &property, FVM_Value &value)
{
    if (property.kind == CssText)
    {
        return FVM_OK;
    }
    if (property.kind == CssFamily)
    {
        return css_fonts(script, value);
    }
    if (property.kind == CssChoice)
    {
        if (core_name(value, property.on) || core_name(value, property.off))
        {
            const bool enabled = core_name(value, property.on);
            fvm_value_boolean(&value, enabled);
        }
        else
        {
            fvm_value_undefined(&value);
        }
        return FVM_OK;
    }
    if (property.kind == CssDecimal)
    {
        return fvm_parse_decimal_text(script.context, value, &script.work, value);
    }
    if (property.kind == CssColor)
    {
        FVM_Value color = number(0);
        FVM_Result result = FVM_OK;
        const size_t length = fvm_value_string_size(&value);
        if (length > 1 && value.string[0] == '#')
        {
            FVM_Value digits;
            result = fvm_value_string_bytes(&digits, value.string + 1, length - 1);
            if (result == FVM_OK)
            {
                result = fvm_parse_integer_text(digits, FVM_AVM2_CSS_COLOR_BASE, false, &script.work, color);
            }
        }
        if (result == FVM_OK)
        {
            result = coerce(script.context, color, UIntType);
        }
        if (result == FVM_OK)
        {
            value = number(static_cast<unsigned long>(color.number) & FVM_AVM2_CSS_RGB_MASK);
        }
        return result;
    }
    const bool yes = core_name(value, "true");
    const FVM_Result result = fvm_parse_integer_text(value, 0, false, &script.work, value);
    if (result == FVM_OK)
    {
        if (property.kind == CssKerning)
        {
            const double parsed = value.number;
            fvm_value_boolean(&value, yes || (parsed == parsed && parsed != 0));
        }
        else if (property.kind == CssSize && !(value.number > 0))
        {
            fvm_value_undefined(&value);
        }
        else
        {
            return coerce(script.context, value, IntType);
        }
    }
    return result;
}


/* [GC:] EN: Read the public style values with normal AS3 lookup and build a rooted format.
 * RU: Прочитать открытые значения стиля по правилам AS3 и собрать удерживаемый формат. */
FVM_Result transform_style(Activation &frame, Script &script, const FVM_Value &source, FVM_Value &out)
{
    out = object(0);
    if (source.type == FVM_VALUE_NULL || source.type == FVM_VALUE_UNDEFINED)
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope style(script.context, source.type == FVM_VALUE_OBJECT ? source.object : 0);
    TextOperation text(frame);
    FVM_Value format;
    FVM_Result result = text.construct_format(0, 0, format);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script.context, format.object);
    for (size_t i = 0; i < sizeof(CssProperties) / sizeof(*CssProperties); ++i)
    {
        const CssProperty &property = CssProperties[i];
        FVM_Value name, value;
        fvm_value_string(&name, property.input);
        fvm_value_undefined(&value);
        result = frame.access_late(source, name, 0, value);
        if (result != FVM_OK && result != FVM_NOT_FOUND)
        {
            return result;
        }
        if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
        {
            if (property.kind != CssKerning)
            {
                continue;
            }
            fvm_value_boolean(&value, false);
        }
        else
        {
            result = coerce(script.context, value, StringType, true);
            if (result == FVM_OK)
            {
                result = css_scalar(script, property, value);
            }
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if (value.type != FVM_VALUE_UNDEFINED)
        {
            fvm_value_string(&name, property.output);
            result = text.write_format(*format.object, name, value);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    out = format;
    return FVM_OK;
}
