/* Copyright (c) 2026 bhgv
 * [GC:] EN: Translate visual line spans to the original counted TextField string.
 * RU: Сопоставлять визуальные строки с исходным текстом TextField известной длины.
 */


/* EN: Advance an original byte offset to one end of a line, counting UTF-16 units.
 * RU: Продвинуть байтовое смещение до края строки, считая единицы UTF-16. */
static FVM_Result text_line_units(const Field &field, size_t end, size_t &byte, size_t &units,
                                 FVM_ExecutionWorkScope &work)
{
    while (byte < end)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        unsigned long scalar = 0;
        if (fvm_utf8_read(field.text, end, &byte, &scalar) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        units += scalar > 0xffffUL ? 2 : 1;
    }
    return FVM_OK;
}


/* EN: Locate a UTF-16 code unit in the layout, using scalar positions in masked text.
 * RU: Найти единицу UTF-16 в раскладке. Для скрытого текста использовать позиции скаляров. */
static FVM_Result text_layout_position(const Field &field, size_t index, size_t &position,
                                       FVM_ExecutionWorkScope &work)
{
    size_t units = 0;
    size_t scalar_index = 0;
    for (size_t byte = 0; byte < field.text_size; ++scalar_index)
    {
        const size_t start = byte;
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        unsigned long scalar = 0;
        if (fvm_utf8_read(field.text, field.text_size, &byte, &scalar) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        units += scalar > 0xffffUL ? 2 : 1;
        if (units > index)
        {
            position = field.password ? scalar_index : start;
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Read the line number containing the code unit, including its delimiter.
 * RU: Получить номер строки по единице UTF-16, включая разделитель. */
static FVM_Result text_line_index(const Field &field, long index, size_t count, FVM_Value &out,
                                  FVM_ExecutionWorkScope &work)
{
    fvm_value_number(&out, -1);
    size_t position = 0;
    const FVM_Result found = index < 0 ? FVM_NOT_FOUND : text_layout_position(field, index, position, work);
    if (found != FVM_OK)
    {
        return found == FVM_NOT_FOUND ? FVM_OK : found;
    }
    size_t first = 0;
    while (first < count)
    {
        const size_t mid = first + (count - first) / 2;
        FVM_TextLayoutLine line;
        const FVM_Result result = fvm_text_layout_line(field.layout, mid, &line);
        if (result != FVM_OK)
        {
            return result;
        }
        if (position < line.byte_start)
        {
            count = mid;
        }
        else if (position >= line.byte_next)
        {
            first = mid + 1;
        }
        else
        {
            fvm_value_number(&out, static_cast<double>(mid));
            break;
        }
    }
    return FVM_OK;
}


/* EN: Read raw paragraph boundaries using the borrowed UTF-16 index and work budget.
 * RU: Прочитать исходные границы абзаца по индексу UTF-16 и бюджету работы. */
static FVM_Result text_paragraph_query(const Field &field, FVM_TextLineQuery query, long index,
                                      FVM_Value &out, FVM_ExecutionWorkScope &work)
{
    fvm_value_number(&out, -1);
    if (index < 0)
    {
        return FVM_OK;
    }
    const size_t requested = static_cast<size_t>(index);
    size_t units = 0;
    size_t start = 0;
    for (size_t byte = 0; byte < field.text_size;)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        unsigned long scalar = 0;
        if (fvm_utf8_read(field.text, field.text_size, &byte, &scalar) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        units += scalar > 0xffffUL ? 2 : 1;
        if (scalar == '\r' && byte < field.text_size && field.text[byte] == '\n')
        {
            const FVM_Result next = work.step();
            if (next != FVM_OK)
            {
                return next;
            }
            ++byte;
            ++units;
        }
        const bool delimiter = scalar == '\r' || scalar == '\n';
        if (requested < units)
        {
            if (query == FVM_TEXT_PARAGRAPH_START || delimiter)
            {
                const size_t result = query == FVM_TEXT_PARAGRAPH_START ? start : units - start;
                fvm_value_number(&out, static_cast<double>(result));
                return FVM_OK;
            }
        }
        else if (delimiter)
        {
            start = units;
        }
    }
    if (requested <= units)
    {
        const size_t result = query == FVM_TEXT_PARAGRAPH_START ? start : units - start + (requested == units);
        fvm_value_number(&out, static_cast<double>(result));
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_line_query(FVM_Object &object, FVM_TextLineQuery query, long index, FVM_Value &out)
{
    if (object.resource_kind != TEXT_FIELD || !object.resource)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        Field &field = *static_cast<Field *>(object.resource);
        FVM_ExecutionWorkScope work(object.owner);
        if (query == FVM_TEXT_PARAGRAPH_START || query == FVM_TEXT_PARAGRAPH_SIZE)
        {
            return text_paragraph_query(field, query, index, out, work);
        }
        FVM_Result result = ensure_layout(object.owner, &field);
        FVM_TextLayoutMetrics metrics;
        if (result == FVM_OK)
        {
            result = fvm_text_layout_metrics(field.layout, &metrics);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (query == FVM_TEXT_LINE_COUNT)
        {
            fvm_value_number(&out, static_cast<double>(metrics.line_count));
            return FVM_OK;
        }
        if (query == FVM_TEXT_LINE_INDEX)
        {
            return text_line_index(field, index, metrics.line_count, out, work);
        }
        if (index < 0 || static_cast<size_t>(index) >= metrics.line_count)
        {
            return FVM_NOT_FOUND;
        }
        FVM_TextLayoutLine line;
        result = fvm_text_layout_line(field.layout, static_cast<size_t>(index), &line);
        if (result != FVM_OK)
        {
            return result;
        }
        size_t first = line.byte_start;
        size_t end = line.byte_next;
        if (field.password && (fvm_utf8_offset(field.text, field.text_size, first, &first) != FVM_UTF8_OK ||
            fvm_utf8_offset(field.text, field.text_size, end, &end) != FVM_UTF8_OK))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (first > end || end > field.text_size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (query == FVM_TEXT_LINE_TEXT)
        {
            return fvm_value_string_bytes(&out, field.text + first, end - first);
        }
        size_t units = 0;
        size_t byte = query == FVM_TEXT_LINE_OFFSET ? 0 : first;
        result = text_line_units(field, query == FVM_TEXT_LINE_OFFSET ? first : end, byte, units, work);
        if (result == FVM_OK)
        {
            fvm_value_number(&out, static_cast<double>(units));
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_line_metrics(FVM_Object &object, long index, double (&out)[6])
{
    Field &field = *static_cast<Field *>(object.resource);
    FVM_TextFieldScrollInfo view;
    FVM_Result result = scroll_geometry(object.owner, &field, view);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_TextLayoutLine line;
    FVM_TextLayoutLineBox box;
    if (index < 0 || fvm_text_layout_line(field.layout, index, &line) != FVM_OK)
    {
        return FVM_NOT_FOUND;
    }
    result = fvm_text_layout_line_box(field.layout, index, box);
    if (result == FVM_OK)
    {
        out[0] = view.clip_x + view.offset_x + field_line_shift(&field, line) + line.x;
        out[1] = line.advance;
        out[2] = box.ascent + box.descent + box.leading;
        out[3] = box.ascent;
        out[4] = box.descent;
        out[5] = box.leading;
    }
    return result;
}


/* [GC:] EN/RU: See text_display.hpp. / См. text_display.hpp. */
FVM_Result fvm_textfield_line_at(FVM_Object &object, double x, double y, FVM_Value &out)
{
    Field &field = *static_cast<Field *>(object.resource);
    FVM_TextFieldScrollInfo view;
    FVM_Result result = scroll_geometry(object.owner, &field, view);
    fvm_value_number(&out, -1);
    /* EN: Flash offsets the horizontal bounds check by one pixel.
     * RU: Flash сдвигает проверку горизонтальных границ на один пиксель. */
    x += 1;
    if (result != FVM_OK || !(x >= view.clip_x && x < view.clip_x + view.clip_width &&
        y >= view.clip_y && y < view.clip_y + view.clip_height))
    {
        return result;
    }
    y -= view.clip_y + view.offset_y;
    size_t first = 0;
    size_t last = view.line_count - 1;
    while (first < last)
    {
        const size_t i = first + (last - first) / 2;
        FVM_TextLayoutLine line;
        FVM_TextLayoutLineBox box;
        if (fvm_text_layout_line(field.layout, i, &line) != FVM_OK ||
            fvm_text_layout_line_box(field.layout, i, box) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (y < line.baseline + box.descent + box.leading)
        {
            last = i;
        }
        else
        {
            first = i + 1;
        }
    }
    fvm_value_number(&out, static_cast<double>(first));
    return FVM_OK;
}
