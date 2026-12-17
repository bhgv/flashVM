/* Copyright (c) 2026 bhgv
 * EN: Expose the managed paint spans as fresh, clipped UTF-16 TextRun records.
 * RU: Возвращать управляемые диапазоны оформления в виде новых записей TextRun.
 */
namespace
{


/* EN: Move across a complete UTF-8 segment and count its UTF-16 units.
 * RU: Пройти целый сегмент UTF-8 и посчитать единицы UTF-16. */
FVM_Result run_end(const FVM_Value &text, size_t limit, size_t &byte, size_t &units)
{
    while (byte < limit)
    {
        unsigned long scalar = 0;
        if (fvm_utf8_read(text.string, limit, &byte, &scalar) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        units += scalar > FVM_UTF16_UNIT_MASK ? 2 : 1;
    }
    return FVM_OK;
}


/* [GC:] EN: Read the format for the complete span and publish the requested slice.
 * RU: Прочитать формат всего диапазона и опубликовать запрошенную часть. */
FVM_Result append_text_run(FVM_Object &field, FVM_Object &array, size_t first, size_t last,
    size_t from, size_t to, unsigned long &index)
{
    if (first >= to || last <= from)
    {
        return FVM_OK;
    }
    FVM_Value limits[] = {number(first), number(last)};
    FVM_Value values[] = {number(first < from ? from : first), number(last > to ? to : last), object(0)};
    FVM_Result result = fvm_object_call(field.owner, &field, "getTextFormat", 2, limits, values + 2);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope format(field.owner, values[2].object);
    FVM_Value record;
    result = construct_record(field.owner, NativeTextRun, 3, values, record);
    return result == FVM_OK ? fvm_array_legacy_store_element(field.owner, &array, index++, record) : result;
}


/* [GC:] EN: Take a stable text and paint snapshot, handling default gaps between runs.
 * RU: Получить снимок текста и оформления с учётом промежутков между диапазонами. */
FVM_Result text_runs(FVM_Object &field, size_t count, const FVM_Value *args, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Value text, length;
    FVM_Result result = fvm_object_get(field.owner, &field, "text", &text);
    if (result == FVM_OK)
    {
        result = fvm_object_get(field.owner, &field, "length", &length);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t total = static_cast<size_t>(length.number);
    const size_t from = count && args[0].number > 0 ? static_cast<size_t>(args[0].number) : 0;
    const double requested = count > 1 ? args[1].number : total;
    if (requested < from || from > total)
    {
        return raise_error(field.owner, NativeArgumentError, "Invalid TextField run range", 2005);
    }
    const size_t to = requested > total ? total : static_cast<size_t>(requested);
    FVM_Object *array = 0;
    result = fvm_array_create_like(field.owner, 0, 0, &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(field.owner, array);
    if (from != to)
    {
        const size_t bytes = fvm_value_string_size(&text);
        fvm_detail::vector<FVM_TextHTMLRun> runs;
        result = fvm_text_html_runs(&field, bytes, runs);
        size_t byte = 0, units = 0;
        unsigned long index = 0;
        for (size_t i = 0; result == FVM_OK && units < to && i <= runs.size(); ++i)
        {
            const size_t start = i < runs.size() ? runs[i].first : bytes;
            const size_t stop = i < runs.size() ? runs[i].last : bytes;
            const size_t before = units;
            result = work.step();
            if (result == FVM_OK)
            {
                result = run_end(text, start, byte, units);
            }
            if (result == FVM_OK && before < units)
            {
                result = append_text_run(field, *array, before, units, from, to, index);
            }
            const size_t begin = units;
            if (result == FVM_OK)
            {
                result = run_end(text, stop, byte, units);
            }
            if (result == FVM_OK && begin < units)
            {
                result = append_text_run(field, *array, begin, units, from, to, index);
            }
        }
    }
    if (result == FVM_OK)
    {
        out = object(array);
    }
    return result;
}
}
