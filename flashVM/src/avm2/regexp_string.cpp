/* Copyright (c) 2026 bhgv
 * [GC:] EN: Build AS3 match arrays, capture properties and regex split results.
 * RU: Собирать массивы совпадений, свойства захватов и результаты split в AS3.
 */
#include "activation.hpp"
#include "core_members.hpp"
#include "instance.hpp"
#include "regexp.hpp"
#include "../core/numeric_constants.h"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Append value to a rooted result and maintain its native length.
 * RU: Дописать value в удерживаемый результат и обновить его нативную длину. */
FVM_Result append_value(Script &script, FVM_Object *array, size_t &count, const FVM_Value &value)
{
    FVM_Result status = script.work.step();
    if (status == FVM_OK)
    {
        status = fvm_array_store_own(script.context, array, static_cast<unsigned long>(count), value);
    }
    if (status == FVM_OK)
    {
        ++count;
        fvm_value_number(&array->resource_result, count);
    }
    return status;
}


/* [GC:] EN: Append the indexed capture, keeping a nonparticipating capture undefined.
 * RU: Дописать захват по индексу. Неучаствующий захват записать как undefined. */
FVM_Result append_capture(Script &script, const RegexMatcher &match, const Units &units,
                           FVM_Object *array, size_t index, size_t &count)
{
    size_t begin, end;
    FVM_Value value;
    fvm_value_undefined(&value);
    const FVM_Result status = match.span(index, begin, end) ? encode_text(script, units, begin, end, value) : FVM_OK;
    return status == FVM_OK ? append_value(script, array, count, value) : status;
}


/* [GC:] EN: Add PCRE2 named captures as own public fields of a rooted match result.
 * RU: Добавить именованные захваты PCRE2 в собственные публичные поля удерживаемого результата. */
FVM_Result named_captures(Script &script, const RegexPattern &pattern, const RegexMatcher &match,
                          const Units &units, FVM_Object *array)
{
    uint32_t count = 0, width = 0;
    PCRE2_SPTR table = 0;
    if (pcre2_pattern_info(pattern.code, PCRE2_INFO_NAMECOUNT, &count) != 0 ||
        pcre2_pattern_info(pattern.code, PCRE2_INFO_NAMEENTRYSIZE, &width) != 0 ||
        pcre2_pattern_info(pattern.code, PCRE2_INFO_NAMETABLE, &table) != 0)
    {
        return FVM_ERROR;
    }
    for (uint32_t i = 0; i < count; ++i, table += width)
    {
        Units name;
        for (size_t j = 1; j < width && table[j]; ++j)
        {
            name.push_back(table[j]);
        }
        fvm_detail::vector<FVM_Value> pair(2);
        FVM_ValueVectorRootScope roots(script.context, pair);
        FVM_Result status = encode_text(script, name, 0, name.size(), pair[0]);
        size_t begin, end;
        fvm_value_undefined(&pair[1]);
        if (status == FVM_OK && match.span(table[0], begin, end))
        {
            status = encode_text(script, units, begin, end, pair[1]);
        }
        if (status == FVM_OK)
        {
            status = write_dynamic(script.context, array, pair[0], pair[1]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Collect full global matches from offset zero, advancing over empty ones.
 * RU: Собрать полные совпадения от нуля, продвигаясь после пустых. */
FVM_Result match_global(Script &script, RegexMatcher &match, const Units &units, FVM_Value &out)
{
    FVM_Object *array = 0;
    FVM_Result status = fvm_array_create_like(script.context, 0, 0, &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, array);
    size_t count = 0;
    for (size_t cursor = 0; cursor <= units.size();)
    {
        bool found;
        status = match.next(cursor, found);
        if (status != FVM_OK || !found)
        {
            break;
        }
        size_t begin, end;
        if (!match.span(0, begin, end))
        {
            return FVM_ERROR;
        }
        status = append_capture(script, match, units, array, 0, count);
        if (status != FVM_OK)
        {
            return status;
        }
        cursor = begin == end ? regexp_advance(units, end) : end;
    }
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(array);
    }
    return status;
}


/* [GC:] EN: Split at PCRE2 boundaries, adding captures until limit is reached.
 * RU: Разделить по границам PCRE2 и добавить захваты до достижения limit. */
FVM_Result split_regex(Script &script, RegexMatcher &match, const Units &units, size_t limit, FVM_Value &out)
{
    FVM_Object *array = 0;
    FVM_Result status = fvm_array_create_like(script.context, 0, 0, &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, array);
    size_t part = 0, count = 0;
    bool empty_separator = false;
    for (size_t cursor = 0; count < limit && cursor <= units.size();)
    {
        bool found;
        status = match.next(cursor, found);
        if (status != FVM_OK || !found)
        {
            break;
        }
        size_t begin, end;
        if (!match.span(0, begin, end))
        {
            return FVM_ERROR;
        }
        cursor = begin == end ? regexp_advance(units, end) : end;
        if (begin == end && (begin == part || begin == units.size()))
        {
            empty_separator = units.empty();
            continue;
        }
        FVM_Value value;
        status = encode_text(script, units, part, begin, value);
        if (status == FVM_OK)
        {
            status = append_value(script, array, count, value);
        }
        for (size_t i = 1; status == FVM_OK && count < limit && i < match.count(); ++i)
        {
            status = append_capture(script, match, units, array, i, count);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        part = end;
    }
    if (status == FVM_OK && count < limit && !empty_separator)
    {
        FVM_Value tail;
        status = encode_text(script, units, part, units.size(), tail);
        if (status == FVM_OK)
        {
            status = append_value(script, array, count, tail);
        }
    }
    if (status == FVM_OK)
    {
        out = fvm_movieclip_storage::object(array);
    }
    return status;
}
}


/* [GC:] EN: Return match, captures, named fields and the counted input in a native Array.
 * RU: Вернуть совпадение, захваты, имена и входную строку в нативном Array. */
FVM_Result RegexOperation::exec_result(const RegexMatcher &match, const Units &units, const FVM_Value &input,
                                       const RegexPattern &pattern, FVM_Value &out)
{
    Script &script = frame_.script_;
    FVM_Object *array = 0;
    FVM_Result status = fvm_array_create_like(script.context, 0, 0, &array, true);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(script.context, array);
    size_t count = 0;
    for (size_t i = 0; i < match.count(); ++i)
    {
        status = append_capture(script, match, units, array, i, count);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    status = named_captures(script, pattern, match, units, array);
    size_t begin, end;
    if (status != FVM_OK || !match.span(0, begin, end))
    {
        return status == FVM_OK ? FVM_ERROR : status;
    }
    fvm_value_number(&array->properties["index"], begin);
    array->properties["input"] = input;
    out = fvm_movieclip_storage::object(array);
    return FVM_OK;
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
FVM_Result RegexOperation::string(const FVM_Value &text, const FVM_Value &key,
                                   size_t count, const FVM_Value *args, FVM_Value &out)
{
    const bool replacing = core_name(key, "replace");
    const bool splitting = core_name(key, "split");
    const bool searching = core_name(key, "search");
    if (!count || args[0].type == FVM_VALUE_UNDEFINED)
    {
        if (replacing)
        {
            out = text;
        }
        else if (searching)
        {
            fvm_value_number(&out, -1);
        }
        else
        {
            default_value(ObjectType, out);
        }
        return FVM_OK;
    }
    Script &script = frame_.script_;
    RegexPattern local;
    const RegexPattern *pattern = regex_pattern(script.context, args[0]);
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(script.context, values);
    fvm_value_undefined(&values[1]);
    if (count > 1)
    {
        values[1] = args[1];
    }
    Units units, literal;
    FVM_Result status = decode_text(script, text, frame_.available_ / sizeof(unsigned int), units);
    if (status != FVM_OK)
    {
        return status;
    }
    const size_t available = frame_.available_ - units.size() * sizeof(unsigned int);
    size_t limit = FVM_UINT32_MASK;
    if (splitting && values[1].type != FVM_VALUE_UNDEFINED)
    {
        status = frame_.coerce_operand(values[1], UIntType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        limit = static_cast<size_t>(values[1].number);
    }
    if (!pattern)
    {
        values[0] = args[0];
        status = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
        if (replacing)
        {
            status = decode_text(script, values[0], available / sizeof(unsigned int), literal);
            return status == FVM_OK ? replace(units, text, &literal, 0, false, values[1], out) : status;
        }
        FVM_Value flags;
        fvm_value_string(&flags, "");
        status = compile(local, values[0], flags);
        if (status != FVM_OK)
        {
            return status;
        }
        pattern = &local;
    }
    RegexMatcher match(*pattern, script.work);
    status = match.prepare(units, available);
    if (status != FVM_OK)
    {
        return status;
    }
    if (replacing)
    {
        return replace(units, text, 0, &match, pattern->global, values[1], out);
    }
    if (splitting)
    {
        return split_regex(script, match, units, limit, out);
    }
    if (!searching && pattern->global)
    {
        status = match_global(script, match, units, out);
        if (status == FVM_OK)
        {
            fvm_value_number(&args[0].object->resource_result, 0);
        }
        return status;
    }
    bool found;
    status = match.next(0, found);
    if (status != FVM_OK)
    {
        return status;
    }
    if (searching)
    {
        size_t begin, end;
        fvm_value_number(&out, found && match.span(0, begin, end) ? static_cast<double>(begin) : -1);
        return FVM_OK;
    }
    if (!found)
    {
        default_value(ObjectType, out);
        return FVM_OK;
    }
    return exec_result(match, units, text, *pattern, out);
}
}
