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


/* EN: Find the shaped insertion edge for the UTF-8 byte in this line.
 * RU: Найти край вставки после шейпинга для позиции в байтах UTF-8 в этой строке. */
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
    if (fvm_utf8_offset(field->text, field->text_size, (size_t)args[0].number, &current) != FVM_UTF8_OK)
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
    size_t count;
    if (fvm_utf8_validate(field->text, byte, &count) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    index = (long)count;
    return FVM_OK;
}


#include "text_selection_display.inc"


/* EN: Locate the span containing cluster in count ordered UTF-8 ranges.
 * Return count when no range contains that byte.
 * RU: Найти позицию cluster в count упорядоченных диапазонах UTF-8.
 * Вернуть count, если байт не входит ни в один диапазон. */
template <typename Range>
static size_t glyph_range(const Range *ranges, size_t count, size_t cluster)
{
    size_t low = 0;
    size_t high = count;
    while (low < high)
    {
        const size_t middle = low + (high - low) / 2;
        if (ranges[middle].last <= cluster)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    return low < count && ranges[low].first <= cluster ? low : count;
}


/* EN: Record a nonempty row boundary. Allocation failure drops the optional hints.
 * RU: Сохранить границу непустой строки. При нехватке памяти сбросить метки. */
static void text_paint_row_end(fvm_detail::vector<size_t> *&rows, const FVM_Path *path)
{
    if (!rows)
    {
        return;
    }
    const size_t end = fvm_path_count(path);
    if (!end || (!rows->empty() && rows->back() == end))
    {
        return;
    }
    try
    {
        rows->push_back(end);
    }
    catch (const std::bad_alloc &)
    {
        rows->clear();
        rows = 0;
    }
}


/* EN: Export selected or uniform contours from the cached layout of object
 * in c. Validate count byte ranges if selected. An HTML selection may request
 * decorations of the chosen ranges, including an explicit underline.
 * visible restricts paint to the clip. Return a detached path via out, or
 * clear it on failure. Only the owner thread reads the layout.
 * RU: Скопировать выбранные или единообразные контуры раскладки object в c.
 * При selected проверить count байтовых диапазонов. Выделение HTML может
 * запрашивать оформление, включая подчёркивание. visible ограничивает
 * отрисовку рамкой. Передать отдельный
 * контур в out или очистить out при ошибке. Раскладку читает поток владельца. */
static FVM_Result textfield_paths(
    FVM_Context *c, FVM_Object *object, const FVM_TextPathRange *ranges, size_t count, bool selected,
    bool visible, FVM_Path **out, bool html_selection = false,
    FVM_TextRangeUnderline inline_underline = FVM_TEXT_UNDERLINE_INHERIT,
    fvm_detail::vector<size_t> *row_ends = 0)
{
    if (row_ends)
    {
        row_ends->clear();
    }
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;
    if (!c || !object || object->owner != c || object->resource_kind != TEXT_FIELD || !object->resource)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    Field *field = (Field *)object->resource;
    if (selected)
    {
        if (count > FVM_TEXT_PATH_RANGE_LIMIT || (count && !ranges))
        {
            return FVM_INVALID_ARGUMENT;
        }
        for (size_t i = 0; i < count; ++i)
        {
            const FVM_TextPathRange &range = ranges[i];
            if (range.first >= range.last || range.last > field->text_size || (i && range.first < ranges[i - 1].last) ||
                ((unsigned char)field->text[range.first] & FVM_TEXT_RANGE_UTF8_MASK) == FVM_TEXT_RANGE_UTF8_CONTINUATION ||
                (range.last < field->text_size &&
                 ((unsigned char)field->text[range.last] & FVM_TEXT_RANGE_UTF8_MASK) ==
                     FVM_TEXT_RANGE_UTF8_CONTINUATION))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    FVM_Result result = ensure_layout(c, field);
    if (result != FVM_OK)
    {
        return result;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_TextFieldScrollInfo viewport;
    result = scroll_geometry(c, field, viewport);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_PathBounds clip = {viewport.clip_x, viewport.clip_y,
        viewport.clip_x + viewport.clip_width, viewport.clip_y + viewport.clip_height};

    fvm_detail::vector<FVM_TextHTMLRun> markup;
    bool range_underline = false;
    bool range_override = false;
    const bool selected_underline = html_selection && fvm_text_range_underlined(inline_underline, field->current.underline);
    if (!selected)
    {
        try
        {
            result = fvm_text_html_runs(object, field->text_size, markup);
        }
        catch (const std::bad_alloc &)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < markup.size(); ++i)
        {
            range_override = range_override || markup[i].underline != FVM_TEXT_UNDERLINE_INHERIT;
            range_underline = range_underline || fvm_text_range_underlined(markup[i].underline, field->current.underline);
        }
    }
    const bool uniform_underline = !selected && !range_override && field->current.underline;
    if (uniform_underline)
    {
        row_ends = 0; /* Its separate bars are appended after all glyphs. */
    }
    FVM_FontUnderlineMetrics underline = {0, 0};
    if (uniform_underline || selected_underline || range_underline)
    {
        FontOwner font;
        result = open_font(c, field->current, &font.font);
        if (result == FVM_OK)
        {
            result = fvm_font_underline_metrics(font.font, &underline);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Path *path = 0;
    result = fvm_path_create(&path);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_TextLayoutMetrics metrics = {};
    result = fvm_text_layout_metrics(field->layout, &metrics);
    FVM_TextLayoutVisibleRange candidates = {0, metrics.line_count, 0, metrics.glyph_count};
    if (result == FVM_OK && visible)
    {
        const double shift_y = 2 + viewport.offset_y;
        candidates = fvm_text_layout_visible_range(*field->layout, clip.y_min - shift_y, clip.y_max - shift_y,
            underline.center_y - underline.thickness / 2, underline.center_y + underline.thickness / 2);
    }
    size_t row = metrics.line_count;
    FVM_TextLayoutLine line;
    double x = 0;
    for (size_t i = candidates.first_glyph; result == FVM_OK && i < candidates.end_glyph; ++i)
    {
        FVM_TextLayoutGlyph glyph;
        result = fvm_text_layout_glyph(field->layout, i, &glyph);
        if (result == FVM_OK && selected && glyph_range(ranges, count, glyph.shaped.cluster) == count)
        {
            continue;
        }

        if (result == FVM_OK && row != glyph.line)
        {
            text_paint_row_end(row_ends, path);
            row = glyph.line;
            result = fvm_text_layout_line(field->layout, row, &line);
            x = result == FVM_OK ? 2 + field_line_shift(field, line) + viewport.offset_x : 0;
        }
        if (result == FVM_OK)
        {
            result = fvm_text_layout_append_glyph(field->layout, i, x, 2 + viewport.offset_y,
                visible ? &clip : 0, path);
            const size_t span = range_override && range_underline ?
                glyph_range(markup.begin(), markup.size(), glyph.shaped.cluster) :
                markup.size();
            if (result == FVM_OK && (selected_underline || (span < markup.size() &&
                fvm_text_range_underlined(markup[span].underline, field->current.underline))))
            {
                const double y = 2 + line.baseline + viewport.offset_y + underline.center_y - underline.thickness / 2;
                if (!visible || (y + underline.thickness > clip.y_min && y < clip.y_max))
                {
                    result = preview_box(path, x + glyph_left(glyph), y, glyph.shaped.x_advance, underline.thickness);
                }
            }
        }
    }
    text_paint_row_end(row_ends, path);
    if (result == FVM_OK && uniform_underline)
    {
        for (size_t i = candidates.first_line; result == FVM_OK && i < candidates.end_line; ++i)
        {
            FVM_TextLayoutLine line;
            FVM_Path *bar = 0;
            result = fvm_text_layout_line(field->layout, i, &line);
            if (result == FVM_OK)
            {
                const double center = 2 + line.baseline + viewport.offset_y + underline.center_y;
                if (visible && (center + underline.thickness / 2 <= clip.y_min ||
                    center - underline.thickness / 2 >= clip.y_max))
                {
                    continue;
                }
                result = fvm_text_layout_line_underline_path(
                    field->layout, i, underline.center_y, underline.thickness, &bar);
            }
            double shift = result == FVM_OK ? field_line_shift(field, line) : 0;
            FVM_Affine place = {1, 0, 0, 1, 2 + shift + viewport.offset_x, 2 + viewport.offset_y};
            if (result == FVM_OK)
            {
                result = fvm_path_append(path, bar, &place);
            }
            fvm_path_destroy(bar);
        }
    }
    if (result != FVM_OK)
    {
        fvm_path_destroy(path);
        return result;
    }
    field->scroll = viewport.scroll;
    field->hscroll = viewport.hscroll;
    *out = path;
    return FVM_OK;
}


/* EN/RU: See flashvm/standard_text.h. / См. flashvm/standard_text.h. */
extern "C" FVM_Result fvm_textfield_path(FVM_Context *c, FVM_Object *object, FVM_Path **out)
{
    return textfield_paths(c, object, 0, 0, false, false, out);
}


/* EN/RU: See flashvm/standard_text.h. / См. flashvm/standard_text.h. */
extern "C" FVM_Result fvm_textfield_path_ranges(
    FVM_Context *c, FVM_Object *object, const FVM_TextPathRange *ranges, size_t count, FVM_Path **out)
{
    return textfield_paths(c, object, ranges, count, true, false, out);
}


/* EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_visible_path(FVM_Context *c, FVM_Object *object, const FVM_TextPathRange *ranges,
    size_t count, FVM_Path **out, fvm_detail::vector<size_t> *row_ends)
{
    return textfield_paths(c, object, ranges, count, ranges != 0, true, out, false,
        FVM_TEXT_UNDERLINE_INHERIT, row_ends);
}


/* EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_html_visible_path(FVM_Context *c, FVM_Object *object, const FVM_TextPathRange *ranges,
    size_t count, FVM_TextRangeUnderline underline, FVM_Path **out, fvm_detail::vector<size_t> *row_ends)
{
    return textfield_paths(c, object, ranges, count, true, true, out, true, underline, row_ends);
}


/* EN/RU: See text_display.hpp. / См. text_display.hpp. */
bool fvm_textfield_wraps_markup(const FVM_Object &object)
{
    const Field &field = *static_cast<const Field *>(object.resource);
    return field.multiline && field.wrap && !field.password;
}


#include "text_display_images.inc"
