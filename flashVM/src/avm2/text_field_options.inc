/* Copyright (c) 2026 bhgv
 * EN: Keep the AS3 text rendering and clipboard preferences on their owning field.
 * RU: Хранить настройки отображения и буфера обмена AS3 в соответствующем поле.
 */

#define FVM_AVM2_TEXT_SHARPNESS_MAX 400.0 /* Symmetric Flash pixel edge sharpness bound. */
#define FVM_AVM2_TEXT_THICKNESS_MAX 200.0 /* Symmetric Flash stroke thickness bound. */


/* EN: Describe a persistent preference, its initial value and accepted range.
 * RU: Описать хранимую настройку, начальное значение и допустимый диапазон. */
struct FieldOption
{
    const char *name; /* Public name, also used for the own field's saved preference. */
    Type type; /* Player 9 assignment conversion. */
    const char *initial; /* Initial enum spelling, or null for a number or Boolean. */
    double limit; /* Inclusive signed bound for a numeric preference. */
};

const FieldOption FieldOptions[] = {
    {"antiAliasType", StringType, "normal", 0}, {"gridFitType", StringType, "pixel", 0},
    {"sharpness", NumberType, 0, FVM_AVM2_TEXT_SHARPNESS_MAX},
    {"thickness", NumberType, 0, FVM_AVM2_TEXT_THICKNESS_MAX},
    {"useRichTextClipboard", BooleanType, 0, 0}
}; /* Defaults are used for old fields and unchanged saved values. */


/* EN: Resolve one supported public preference by its counted name.
 * RU: Найти поддерживаемую настройку по её имени с длиной. */
const FieldOption *field_option(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(FieldOptions) / sizeof(*FieldOptions); ++i)
    {
        if (core_name(name, FieldOptions[i].name))
        {
            return FieldOptions + i;
        }
    }
    return 0;
}


/* EN: Read the committed preference or its Player 9 initial value.
 * RU: Прочитать сохранённую настройку или начальное значение Player 9. */
FVM_Result read_field_option(FVM_Object &field, const FieldOption &option, FVM_Value &out)
{
    const Properties::const_iterator prior = field.properties.find(option.name);
    if (prior != field.properties.end())
    {
        out = prior->second;
    }
    else if (option.initial)
    {
        return fvm_value_string(&out, option.initial);
    }
    else if (option.type == BooleanType)
    {
        fvm_value_boolean(&out, 0);
    }
    else
    {
        fvm_value_number(&out, 0);
    }
    return FVM_OK;
}


/* [GC:] EN: Convert before publishing, using Flash's enum defaults and numeric clamps.
 * RU: Преобразовать значение до публикации по правилам перечислений и границ Flash. */
FVM_Result write_field_option(FVM_Object &field, const FieldOption &option, const FVM_Value &value)
{
    FVM_Value next = value;
    const FVM_Result result = coerce(field.owner, next, option.type);
    if (result != FVM_OK)
    {
        return result;
    }
    if (option.initial)
    {
        if (next.type == FVM_VALUE_NULL)
        {
            return raise_error(field.owner, NativeTypeError, "Missing text preference", NullArgument);
        }
        const bool fit = !std::strcmp(option.name, "gridFitType");
        const char *label = fit ? (core_name(next, "subpixel") ? "subpixel" :
            core_name(next, "pixel") ? "pixel" : "none") : core_name(next, "advanced") ? "advanced" : "normal";
        fvm_value_string(&next, label);
    }
    if (option.limit)
    {
        const double amount = next.number;
        next = number(amount < -option.limit ? -option.limit : amount > option.limit ? option.limit : amount);
    }
    field.properties[option.name] = next;
    return option.type == BooleanType ? FVM_OK : fvm_stage_request_update(field.owner);
}
