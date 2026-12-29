/* Copyright (c) 2026 bhgv
 * EN: Share the field's shaped layout between scalar hits, caret and selection preview.
 * RU: Общая раскладка поля для попаданий указателя, каретки и подсветки выделения.
 */

namespace
{
/* EN: Return the left edge of a laid-out advance, including the line's shaping and alignment.
 * RU: Вернуть левую границу шага глифа с учётом раскладки и выравнивания строки. */
static double glyph_left(const FVM_TextLayoutGlyph &glyph)
{
    return glyph.x - glyph.shaped.x_offset;
}


/* EN: Locate the visual leading edge of a glyph within its bidirectional run.
 * RU: Найти начальную визуальную границу глифа с учётом направления текста. */
static double glyph_start(const FVM_TextLayoutGlyph &glyph)
{
    return glyph_left(glyph) + ((glyph.bidi_level & 1) ? glyph.shaped.x_advance : 0);
}


/* EN: Append a plain selection rectangle to a detached path.
 * RU: Добавить прямоугольник выделения к отдельному контуру. */
static FVM_Result preview_box(FVM_Path *path, double x, double y, double width, double height)
{
    if (width <= 0 || height <= 0)
    {
        return FVM_OK;
    }
    const double points[][2] = {{x, y}, {x + width, y}, {x + width, y + height}, {x, y + height}};
    FVM_Result result = FVM_OK;
    for (size_t i = 0; i <= 4 && result == FVM_OK; ++i)
    {
        FVM_PathCommand command = {FVM_PATH_CLOSE, {0, 0, 0}, {0, 0, 0}};
        if (i < 4)
        {
            command.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
            command.x[0] = points[i][0];
            command.y[0] = points[i][1];
        }
        result = fvm_path_add(path, &command);
    }
    return result;
}


/* EN: Map a verified text byte boundary to the displayed byte position in field.
 * Password glyphs occupy one ASCII byte per original Unicode scalar.
 * RU: Перевести границу исходного текста в байтовую позицию раскладки field.
 * В режиме пароля каждый исходный скаляр занимает один байт ASCII. */
static FVM_Result display_byte(const Field &field, size_t &byte)
{
    if (byte > field.text_size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return !field.password || fvm_utf8_validate(field.text, byte, &byte) == FVM_UTF8_OK ?
        FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Find the shaped insertion edge for a byte position in the display layout.
 * RU: Найти край вставки по байтовой позиции в отображаемой раскладке. */
static FVM_Result caret_advance(const Field *field, const FVM_TextLayoutLine &line, size_t current, double &cursor)
{
    cursor = line.x + (line.direction == FVM_TEXT_RTL ? 0 : line.advance);
    size_t cursor_byte = line.byte_end;
    for (size_t g = 0; g < line.glyph_count && cursor_byte != current; ++g)
    {
        FVM_TextLayoutGlyph glyph;
        const FVM_Result result = fvm_text_layout_glyph(field->layout, line.glyph_start + g, &glyph);
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t cluster = glyph.shaped.cluster;
        if (cluster >= current && cluster < cursor_byte)
        {
            cursor = glyph_start(glyph);
            cursor_byte = cluster;
        }
    }
    return FVM_OK;
}


/* EN: Add selected glyph advances and the current insertion box for the visible line.
 * RU: Добавить шаги выделенных глифов и прямоугольник каретки на видимой строке. */
static FVM_Result preview_line(const Field *field, const FVM_TextFieldScrollInfo &view, size_t i, size_t first,
    size_t last, size_t current, FVM_Path *selection, FVM_Path *caret)
{
    FVM_TextLayoutLine line;
    FVM_Result result = fvm_text_layout_line(field->layout, i, &line);
    if (result != FVM_OK)
    {
        return result;
    }
    const double x = view.clip_x + view.offset_x + field_line_shift(field, line);
    const double y = view.clip_y + view.offset_y + i * view.line_height;
    for (size_t g = 0; first != last && result == FVM_OK && g < line.glyph_count; ++g)
    {
        FVM_TextLayoutGlyph glyph;
        result = fvm_text_layout_glyph(field->layout, line.glyph_start + g, &glyph);
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t cluster = glyph.shaped.cluster;
        if (first <= cluster && cluster < last)
        {
            result = preview_box(selection, x + glyph_left(glyph), y, glyph.shaped.x_advance, view.line_height);
        }
    }
    if (result == FVM_OK && caret && current >= line.byte_start &&
        (current < line.byte_next || i + 1 == view.line_count))
    {
        double cursor = 0;
        result = caret_advance(field, line, current, cursor);
        if (result == FVM_OK)
        {
            result = preview_box(caret, x + cursor, y, 1, view.line_height);
        }
    }
    return result;
}
} // namespace


/* [GC:] EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_set_avm2_markup(FVM_Object &object, const FVM_Value &value)
{
    if (object.resource_kind != TEXT_FIELD || !object.resource)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope retained(object.owner, &object);
    Field &field = *static_cast<Field *>(object.resource);
    const bool saved = field.avm2_markup;
    field.avm2_markup = true;
    const FVM_Result result = fvm_object_set(object.owner, &object, "htmlText", &value);
    field.avm2_markup = saved;
    return result;
}


namespace
{


/* EN/RU: See text_preview_methods.inc. / См. text_preview_methods.inc. */
static FVM_Result field_caret_x(FVM_Context *c, FVM_Object *self, unsigned count,
    const FVM_Value *args, FVM_Value *out, void *)
{
    Field *field = (Field *)self->resource;
    if (count != 1 || self->resource_kind != TEXT_FIELD || !field || args[0].type != FVM_VALUE_NUMBER ||
        !finite_range(args[0].number, 0, FVM_TEXT_FIELD_MAX_SCALARS) ||
        args[0].number != std::floor(args[0].number))
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t current = 0;
    if (fvm_utf8_offset(field->text, field->text_size, (size_t)args[0].number, &current) != FVM_UTF8_OK ||
        display_byte(*field, current) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_TextFieldScrollInfo view;
    FVM_Result result = scroll_geometry(c, field, view);
    for (size_t i = 0; result == FVM_OK && i < view.line_count; ++i)
    {
        FVM_TextLayoutLine line;
        result = fvm_text_layout_line(field->layout, i, &line);
        if (result == FVM_OK && (current < line.byte_next || i + 1 == view.line_count))
        {
            double cursor = 0;
            result = caret_advance(field, line, current, cursor);
            if (result == FVM_OK)
            {
                fvm_value_number(out, field_line_shift(field, line) + cursor);
            }
            return result;
        }
    }
    return result;
}
} // namespace


/* EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_scalar_at(FVM_Context *c, FVM_Object *object, double x, double y, long &index)
{
    Field *field = (Field *)object->resource;
    index = -1;
    if (!(x >= 0 && x < field->width && y >= 0 && y < field->height))
    {
        return FVM_OK;
    }
    FVM_TextFieldScrollInfo view;
    FVM_Result result = scroll_geometry(c, field, view);
    if (result != FVM_OK)
    {
        return result;
    }
    const double row = (y - view.clip_y - view.offset_y) / view.line_height;
    const size_t i = row <= 0 ? 0 : row >= view.line_count ? view.line_count - 1 : (size_t)row;
    FVM_TextLayoutLine line;
    result = fvm_text_layout_line(field->layout, i, &line);
    if (result != FVM_OK)
    {
        return result;
    }
    x -= view.clip_x + view.offset_x + field_line_shift(field, line);
    size_t byte = line.byte_end;
    double distance = std::fabs(x - line.x - (line.direction == FVM_TEXT_RTL ? 0 : line.advance));
    for (size_t g = 0; g < line.glyph_count; ++g)
    {
        FVM_TextLayoutGlyph glyph;
        result = fvm_text_layout_glyph(field->layout, line.glyph_start + g, &glyph);
        if (result != FVM_OK)
        {
            return result;
        }
        const double candidate = std::fabs(x - glyph_start(glyph));
        if (candidate < distance)
        {
            distance = candidate;
            byte = glyph.shaped.cluster;
        }
    }
    size_t count = byte;
    if (!field->password && fvm_utf8_validate(field->text, byte, &count) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    index = (long)count;
    return FVM_OK;
}


#include "text_selection_display.inc"
