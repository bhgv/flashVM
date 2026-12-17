/* Copyright (c) 2026 bhgv
 * [GC:] EN: Query the shaped character cells used by AVM2 TextField.
 * RU: Получать ячейки сформированных символов TextField AVM2.
 */

namespace
{


/* EN: Position a visual line's character cells in field-local pixels.
 * RU: Расположить ячейки визуальной строки в локальных пикселях поля. */
FVM_Result character_row(const Field &field, const FVM_TextFieldScrollInfo &view, size_t index,
                         FVM_TextLayoutLine &line, FVM_TextCharacterBox &row)
{
    FVM_TextLayoutLineBox metrics;
    FVM_Result result = fvm_text_layout_line(field.layout, index, &line);
    if (result == FVM_OK)
    {
        result = fvm_text_layout_line_box(field.layout, index, metrics);
    }
    if (result == FVM_OK)
    {
        row.x = view.clip_x + view.offset_x + field_line_shift(&field, line);
        row.y = view.clip_y + view.offset_y + line.baseline - metrics.ascent;
        row.height = metrics.ascent + metrics.descent;
    }
    return result;
}


/* EN: Merge all component advances in the selected shaping cluster.
 * RU: Объединить шаги всех глифов выбранного кластера. */
FVM_Result cluster_bounds(const Field &field, const FVM_TextLayoutLine &line, size_t position,
                          FVM_ExecutionWorkScope &work, FVM_TextCharacterBox &box)
{
    bool found = false;
    size_t nearest = 0;
    double left = 0, right = 0;
    for (size_t i = 0; i < line.glyph_count; ++i)
    {
        FVM_Result result = work.step();
        FVM_TextLayoutGlyph glyph;
        if (result == FVM_OK)
        {
            result = fvm_text_layout_glyph(field.layout, line.glyph_start + i, &glyph);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const size_t cluster = glyph.shaped.cluster;
        if (cluster > position || (found && cluster < nearest))
        {
            continue;
        }
        const double start = glyph_left(glyph);
        const double end = start + glyph.shaped.x_advance;
        const double a = start < end ? start : end;
        const double b = start < end ? end : start;
        if (!found || cluster != nearest)
        {
            found = true;
            nearest = cluster;
            left = a;
            right = b;
        }
        else
        {
            left = a < left ? a : left;
            right = b > right ? b : right;
        }
    }
    box.x += left;
    box.width = right - left;
    return found ? FVM_OK : FVM_NOT_FOUND;
}


/* EN: Convert a layout cluster into the first UTF-16 unit in the original text.
 * RU: Преобразовать кластер раскладки в первую единицу UTF-16 исходного текста. */
FVM_Result character_index(const Field &field, size_t cluster, FVM_ExecutionWorkScope &work, long &index)
{
    size_t end = cluster;
    if (field.password && fvm_utf8_offset(field.text, field.text_size, cluster, &end) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t byte = 0, units = 0;
    const FVM_Result result = text_line_units(field, end, byte, units, work);
    if (result == FVM_OK)
    {
        index = static_cast<long>(units);
    }
    return result;
}
}


/* [GC:] EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_character_bounds(FVM_Object &object, long index, FVM_TextCharacterBox &out)
{
    Field &field = *static_cast<Field *>(object.resource);
    FVM_ExecutionWorkScope work(object.owner);
    size_t position = 0;
    FVM_Result result = index < 0 ? FVM_NOT_FOUND : text_layout_position(field, index, position, work);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_TextFieldScrollInfo view;
    result = scroll_geometry(object.owner, &field, view);
    for (size_t i = 0; result == FVM_OK && i < view.line_count; ++i)
    {
        FVM_TextLayoutLine line;
        result = work.step();
        if (result == FVM_OK)
        {
            result = character_row(field, view, i, line, out);
        }
        if (result == FVM_OK && position >= line.byte_start && position < line.byte_next)
        {
            return position < line.byte_end ? cluster_bounds(field, line, position, work, out) : FVM_NOT_FOUND;
        }
    }
    return result == FVM_OK ? FVM_NOT_FOUND : result;
}


/* [GC:] EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_character_at(FVM_Object &object, double x, double y, long &index)
{
    Field &field = *static_cast<Field *>(object.resource);
    index = -1;
    if (!field.text_size || !(x >= 0 && x < field.width && y >= 0 && y < field.height))
    {
        return FVM_OK;
    }
    FVM_ExecutionWorkScope work(object.owner);
    FVM_TextFieldScrollInfo view;
    FVM_Result result = scroll_geometry(object.owner, &field, view);
    if (result != FVM_OK || !(x >= view.clip_x && x < view.clip_x + view.clip_width &&
        y >= view.clip_y && y < view.clip_y + view.clip_height))
    {
        return result;
    }
    for (size_t i = view.scroll - 1; i < view.line_count; ++i)
    {
        FVM_TextLayoutLine line;
        FVM_TextCharacterBox row;
        result = work.step();
        if (result == FVM_OK)
        {
            result = character_row(field, view, i, line, row);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (y >= row.y && y < row.y + row.height)
        {
            for (size_t g = 0; g < line.glyph_count; ++g)
            {
                result = work.step();
                FVM_TextLayoutGlyph glyph;
                if (result == FVM_OK)
                {
                    result = fvm_text_layout_glyph(field.layout, line.glyph_start + g, &glyph);
                }
                if (result != FVM_OK)
                {
                    return result;
                }
                const double start = row.x + glyph_left(glyph);
                const double end = start + glyph.shaped.x_advance;
                if ((x >= start && x < end) || (x >= end && x < start))
                {
                    return character_index(field, glyph.shaped.cluster, work, index);
                }
            }
        }
    }
    return FVM_OK;
}
