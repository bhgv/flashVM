/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expand String replacement tokens and invoke verified AS3 callbacks.
 * RU: Разворачивать маркеры замены String и вызывать проверенные функции AS3.
 */
#include "activation.hpp"
#include "regexp.hpp"
#include "native_lease_call.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Append a bounded range to result, charging each unit to script.
 * RU: Дописать диапазон в result, учитывая каждую единицу в бюджете script. */
FVM_Result append(Script &script, const Units &text, size_t begin, size_t end, size_t limit, Units &result)
{
    if (end - begin > limit - result.size())
    {
        return FVM_OUT_OF_MEMORY;
    }
    for (size_t i = begin; i < end; ++i)
    {
        const FVM_Result status = script.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        result.push_back(text[i]);
    }
    return FVM_OK;
}


/* EN: Search for a literal needle with the same counted semantics as a String.
 * RU: Искать буквальную подстроку needle по правилам строк с известной длиной. */
FVM_Result find_literal(Script &script, const Units &text, const Units &needle, size_t &begin, bool &found)
{
    found = false;
    if (needle.size() > text.size())
    {
        return FVM_OK;
    }
    for (begin = 0; begin <= text.size() - needle.size(); ++begin)
    {
        size_t i = 0;
        for (; i < needle.size(); ++i)
        {
            const FVM_Result status = script.work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            if (text[begin + i] != needle[i])
            {
                break;
            }
        }
        if (i == needle.size())
        {
            found = true;
            return FVM_OK;
        }
    }
    return FVM_OK;
}


/* EN: Test whether a UTF-16 unit is an ASCII digit.
 * RU: Проверить, является ли единица UTF-16 цифрой ASCII. */
bool digit(unsigned int value)
{
    return value >= '0' && value <= '9';
}


/* EN: Expand replacement tokens against the input and captured ranges.
 * RU: Раскрыть маркеры замены по входной строке и диапазонам захватов. */
FVM_Result expand(Script &script, const Units &text, const Units &replacement, const RegexMatcher *match,
                  size_t begin, size_t end, size_t limit, Units &result)
{
    for (size_t i = 0; i < replacement.size(); ++i)
    {
        const Units *source = &replacement;
        size_t first = i, last = i + 1;
        if (replacement[i] == '$' && i + 1 < replacement.size())
        {
            const unsigned int token = replacement[i + 1];
            if (token == '$')
            {
                ++i;
            }
            else if (token == '&' || token == '`' || token == '\'')
            {
                source = &text;
                first = token == '`' ? 0 : token == '\'' ? end : begin;
                last = token == '`' ? begin : token == '\'' ? text.size() : end;
                ++i;
            }
            else if (match && digit(token))
            {
                size_t capture = token - '0';
                size_t consumed = 1;
                if (i + 2 < replacement.size() && digit(replacement[i + 2]))
                {
                    const size_t two = 10 * capture + replacement[i + 2] - '0';
                    if (two && two < match->count())
                    {
                        capture = two;
                        consumed = 2;
                    }
                }
                if (capture && capture < match->count())
                {
                    source = &text;
                    if (!match->span(capture, first, last))
                    {
                        first = 0;
                        last = 0;
                    }
                    i += consumed;
                }
            }
        }
        const FVM_Result status = append(script, *source, first, last, limit, result);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN: Replace literal or PCRE2 matches through templates or a rooted AS3 callback.
 * RU: Заменить буквальные совпадения или совпадения PCRE2 шаблоном либо функцией AS3. */
FVM_Result RegexOperation::replace(const Units &units, const FVM_Value &input, const Units *literal,
                                    RegexMatcher *match, bool global, const FVM_Value &replacement, FVM_Value &out)
{
    Script &script = frame_.script_;
    const bool callable = replacement.type == FVM_VALUE_OBJECT && replacement.object &&
        replacement.object->owner == script.context &&
        (replacement.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION ||
            fvm_native_lease_function(replacement.object));
    const size_t limit = frame_.available_ / sizeof(unsigned int);
    Units template_units, result;
    fvm_detail::vector<FVM_Value> roots(1);
    FVM_ValueVectorRootScope retained(script.context, roots);
    roots[0] = replacement;
    if (!callable)
    {
        FVM_Result status = frame_.coerce_operand(roots[0], StringType, FVM_AVM2_NO_CLASS, true);
        if (status == FVM_OK)
        {
            status = decode_text(script, roots[0], limit, template_units);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const size_t captures = match ? match->count() : 1;
    fvm_detail::vector<FVM_Value> arguments;
    FVM_ValueVectorRootScope keep_arguments(script.context, arguments);
    if (callable)
    {
        if (captures + 2 > frame_.available_ / sizeof(FVM_Value))
        {
            return FVM_OUT_OF_MEMORY;
        }
        arguments.resize(captures + 2);
        arguments[captures + 1] = input;
    }
    size_t tail = 0;
    for (size_t cursor = 0; cursor <= units.size();)
    {
        size_t begin = 0, end = 0;
        bool found = false;
        FVM_Result status = match ? match->next(cursor, found) : find_literal(script, units, *literal, begin, found);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!found)
        {
            break;
        }
        if (match)
        {
            if (!match->span(0, begin, end))
            {
                return FVM_ERROR;
            }
        }
        else
        {
            end = begin + literal->size();
        }
        status = append(script, units, tail, begin, limit, result);
        if (status != FVM_OK)
        {
            return status;
        }
        if (callable)
        {
            for (size_t i = 0; i < captures; ++i)
            {
                size_t first = begin, last = end;
                fvm_value_undefined(&arguments[i]);
                if (!match || match->span(i, first, last))
                {
                    status = encode_text(script, units, first, last, arguments[i]);
                    if (status != FVM_OK)
                    {
                        return status;
                    }
                }
            }
            fvm_value_number(&arguments[captures], begin);
            FVM_Value receiver;
            fvm_value_undefined(&receiver);
            status = frame_.call_value(replacement, receiver, arguments.size(), arguments.begin(), roots[0]);
            if (status == FVM_OK)
            {
                status = frame_.coerce_operand(roots[0], StringType, FVM_AVM2_NO_CLASS, true);
            }
            if (status == FVM_OK)
            {
                status = decode_text(script, roots[0], limit, result);
            }
        }
        else
        {
            status = expand(script, units, template_units, match, begin, end, limit, result);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        tail = end;
        if (!global)
        {
            break;
        }
        cursor = begin == end ? regexp_advance(units, end) : end;
    }
    const FVM_Result status = append(script, units, tail, units.size(), limit, result);
    return status == FVM_OK ? encode_text(script, result, 0, result.size(), out) : status;
}
}
