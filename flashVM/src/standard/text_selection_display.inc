/* Copyright (c) 2026 bhgv
 * EN: Paint owned TextField ranges in the current focus state.
 * RU: Рисовать выделение TextField с учётом текущего фокуса.
 */

namespace
{


/* EN: Read the field policy and ignore the inactive palette while the wrapper has focus.
 * RU: Прочитать политику поля и проверить, находится ли его обёртка вне фокуса. */
static bool inactive_selection(FVM_Context *context, FVM_Object *object)
{
    const fvm_movieclip_storage::Properties::const_iterator policy =
        object->properties.find(FVM_TEXT_KEEP_SELECTION);
    return policy != object->properties.end() && policy->second.type == FVM_VALUE_BOOLEAN &&
        policy->second.boolean && fvm_movieclip_text_field(context->keyboard_focus) != object;
}


/* EN: Convert the clamped logical UTF-16 range into byte offsets for the current layout.
 * RU: Перевести допустимые границы UTF-16 в байтовые смещения текущей раскладки. */
static FVM_Result inactive_boundaries(FVM_Context *context, FVM_Object *object, const Field &field,
    size_t &anchor, size_t &current)
{
    size_t a = 0, b = 0, length = 0;
    FVM_Result result = fvm_textfield_selection(context, object, a, b);
    if (result == FVM_OK && a != b)
    {
        result = text_boundary(field.text, field.text_size, a, anchor, length);
        if (result == FVM_OK)
        {
            result = text_boundary(field.text, field.text_size, b, current, length);
        }
    }
    return result;
}
}


/* EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_preview_paths(FVM_Context *c, FVM_Object *object, FVM_Path **selection,
    FVM_Path **caret, double &selection_rgb, double &caret_rgb)
{
    Field *field = (Field *)object->resource;
    *selection = *caret = 0;
    const bool inactive = inactive_selection(c, object);
    if (!field->preview && !inactive)
    {
        return FVM_OK;
    }
    size_t anchor = 0, current = 0;
    if (inactive)
    {
        FVM_Result result = inactive_boundaries(c, object, *field, anchor, current);
        if (result != FVM_OK || anchor == current)
        {
            return result;
        }
    }
    else if (fvm_utf8_offset(field->text, field->text_size, field->preview_anchor, &anchor) != FVM_UTF8_OK ||
        fvm_utf8_offset(field->text, field->text_size, field->preview_caret, &current) != FVM_UTF8_OK)
    {
        return FVM_OK; /* The application replaced the text since publishing the preview. */
    }
    FVM_Result result = display_byte(*field, anchor);
    if (result == FVM_OK)
    {
        result = display_byte(*field, current);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_TextFieldScrollInfo view;
    result = scroll_geometry(c, field, view);
    if (result == FVM_OK)
    {
        result = fvm_path_create(selection);
    }
    if (result == FVM_OK && !inactive)
    {
        result = fvm_path_create(caret);
    }
    const size_t first = anchor < current ? anchor : current;
    const size_t last = anchor < current ? current : anchor;
    if (result == FVM_OK)
    {
        const double visible_rows = std::ceil(view.clip_height / view.line_height);
        const size_t start = view.scroll - 1;
        const size_t end = visible_rows < view.line_count - start ? start + (size_t)visible_rows : view.line_count;
        for (size_t i = start; i < end && result == FVM_OK; ++i)
        {
            result = preview_line(field, view, i, first, last, current, *selection, *caret);
        }
    }
    selection_rgb = inactive ? FVM_TEXT_INACTIVE_SELECTION_RGB : field->preview_fill;
    caret_rgb = field->preview_ink;
    return result;
}
