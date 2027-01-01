/* Copyright (c) 2027 bhgv
 * EN: AS3 character, slice and search semantics shared by snapshots and encoded spans.
 * RU: Общие правила символов, срезов и поиска AS3 для снимков и кодированных данных.
 */


/* EN: Convert a numeric bound to a clamped position, with optional negative offsets.
 * RU: Ограничить числовую позицию размером строки с возможными отрицательными смещениями. */
size_t string_position(double value, size_t size, bool relative)
{
    if (relative && value < 0)
    {
        value = std::ceil(value) + static_cast<double>(size);
    }
    if (!(value > 0))
    {
        return 0;
    }
    return value >= static_cast<double>(size) ? size : static_cast<size_t>(value);
}


/* EN: Compare units at a bounded candidate position, charging every comparison.
 * RU: Сравнить единицы с заданной позиции, учитывая каждое сравнение. */
template<class Text>
FVM_Result text_match(Script &script, const Text &text, const Units &needle, size_t at, bool &equal)
{
    equal = false;
    for (size_t i = 0; i < needle.size(); ++i)
    {
        const FVM_Result status = script.work.step();
        if (status != FVM_OK || text[at + i] != needle[i])
        {
            return status;
        }
    }
    equal = true;
    return FVM_OK;
}


/* EN: Find a UTF-16 substring from the provided bound and direction.
 * RU: Найти подстроку UTF-16 от заданной границы в указанном направлении. */
template<class Text>
FVM_Result text_search(Script &script, const Text &text, const Units &needle, double start,
                      bool backwards, FVM_Value &out)
{
    const size_t first = string_position(start, text.size(), false);
    if (needle.empty())
    {
        fvm_value_number(&out, static_cast<double>(first));
        return FVM_OK;
    }
    if (needle.size() <= text.size())
    {
        const size_t last = text.size() - needle.size();
        size_t at = backwards && first > last ? last : first;
        while (at <= last)
        {
            bool equal;
            const FVM_Result status = text_match(script, text, needle, at, equal);
            if (status != FVM_OK)
            {
                return status;
            }
            if (equal)
            {
                fvm_value_number(&out, static_cast<double>(at));
                return FVM_OK;
            }
            if (backwards && !at)
            {
                break;
            }
            at = backwards ? at - 1 : at + 1;
        }
    }
    fvm_value_number(&out, -1);
    return FVM_OK;
}


/* EN: Compare the first unequal UTF-16 units or the lengths of equal prefixes.
 * RU: Сравнить первые несовпавшие единицы UTF-16 либо длины одинаковых префиксов. */
FVM_Result compare_text(Script &script, const Units &text, const Units &other, FVM_Value &out)
{
    const size_t common = text.size() < other.size() ? text.size() : other.size();
    for (size_t i = 0; i < common; ++i)
    {
        const FVM_Result status = script.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        if (text[i] != other[i])
        {
            fvm_value_number(&out, static_cast<long>(text[i]) - static_cast<long>(other[i]));
            return FVM_OK;
        }
    }
    fvm_value_number(&out, text.size() < other.size() ? -1 : text.size() > other.size() ? 1 : 0);
    return FVM_OK;
}


/* [GC:] EN: Split a copied string into a rooted native Array with a bounded element limit.
 * RU: Разделить копию строки в удерживаемый Array с заданным пределом элементов. */
FVM_Result text_split(Script &script, const Units &text, const Units &separator, bool absent, size_t limit, FVM_Value &out)
{
    FVM_Object *array = 0;
    FVM_Result status = fvm_array_create_like(script.context, 0, 0, &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, array);
    size_t start = 0;
    for (size_t i = 0; i < limit; ++i)
    {
        size_t end = text.size();
        if (!absent && separator.empty())
        {
            if (start == text.size())
            {
                break;
            }
            end = start + 1;
        }
        else if (!absent && separator.size() <= text.size())
        {
            for (size_t at = start; at <= text.size() - separator.size(); ++at)
            {
                bool equal;
                status = text_match(script, text, separator, at, equal);
                if (status != FVM_OK)
                {
                    return status;
                }
                if (equal)
                {
                    end = at;
                    break;
                }
            }
        }
        FVM_Value field;
        status = encode_text(script, text, start, end, field);
        if (status == FVM_OK)
        {
            status = fvm_table_set_index(script.context, array, static_cast<unsigned long>(i), &field);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        if (end == text.size())
        {
            break;
        }
        start = end + separator.size();
    }
    fvm_value_undefined(&out);
    out.type = FVM_VALUE_OBJECT;
    out.object = array;
    return FVM_OK;
}


/* EN: Run a character, range or scalar-offset operation with converted bounds.
 * RU: Выполнить операцию над символом, диапазоном или смещением с готовыми границами. */
template<class Text>
FVM_Result text_range(Script &script, TextMethod method, const Text &text, double first, double second, FVM_Value &out)
{
    const size_t size = text.size();
    if (method == CharAt || method == CharCodeAt)
    {
        const size_t at = first >= 0 ? string_position(first, size, false) : size;
        if (method == CharCodeAt)
        {
            fvm_value_number(&out, at < size ? static_cast<double>(text[at]) : std::numeric_limits<double>::quiet_NaN());
            return FVM_OK;
        }
        return at < size ? encode_text(script, text, at, at + 1, out) : fvm_value_string(&out, "");
    }
    size_t start = string_position(first, size, method == Slice || method == Substr);
    size_t end = method == Substr ? start + string_position(second, size - start, false) :
        string_position(second, size, method == Slice);
    if (method == ScalarCount || method == ScalarOffset)
    {
        const size_t limit = method == ScalarOffset ? start : size;
        size_t at = method == ScalarOffset ? 0 : start;
        size_t count = 0;
        while (at < end && count < limit)
        {
            const FVM_Result status = script.work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            at += pair_at(text, at, end) ? 2 : 1;
            ++count;
        }
        fvm_value_number(&out, static_cast<double>(method == ScalarCount ? count : at));
        return FVM_OK;
    }
    if (start > end)
    {
        if (method == Substring)
        {
            const size_t old = start;
            start = end;
            end = old;
        }
        else
        {
            end = start;
        }
    }
    return encode_text(script, text, start, end, out);
}
