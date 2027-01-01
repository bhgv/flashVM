/* Copyright (c) 2026 bhgv
 * EN: Execute AS3 String operations on counted UTF-16 with AVM2 coercion.
 * RU: Выполнять операции String AS3 над UTF-16 с преобразованиями AVM2.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "regexp.hpp"
#include "string_ranges.hpp"
#include "../core/numeric_words.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/string_internal.hpp"
#include "../standard/base_state.hpp"
#include "../standard/string_state.hpp"
#include "../standard/movieclip_state.hpp"
#include "flashvm/standard.h"
#include "flashvm/table.h"
#include <limits>
#include <new>

namespace fvm_avm2
{


/* EN: Decode units within remaining storage and charge the shared execution budget.
 * RU: Декодировать единицы в пределах памяти и учесть их в общем бюджете. */
FVM_Result decode_text(Script &script, const FVM_Value &text, size_t limit, Units &units)
{
    const size_t bytes = fvm_string_size(text);
    if (units.size() > limit || bytes > limit - units.size())
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result status = script.work.step(bytes);
    return status == FVM_OK ? fvm_string_units(text, units) : status;
}

/* EN/RU: See string_ranges.hpp. / См. string_ranges.hpp. */
double ascii_char_code(const char *text, size_t length, double index)
{
    return index >= 0 && index < static_cast<double>(length) ?
        static_cast<unsigned char>(text[static_cast<size_t>(index)]) : std::numeric_limits<double>::quiet_NaN();
}

/* EN: Test whether a complete surrogate pair fits in the requested UTF-16 range.
 * RU: Проверить, помещается ли суррогатная пара в заданный диапазон UTF-16. */
template<class Text>
static bool pair_at(const Text &units, size_t at, size_t end)
{
    return at + 1 < end && units[at] >= FVM_UTF16_HIGH_SURROGATE_BASE &&
        units[at] <= FVM_UTF16_HIGH_SURROGATE_MAX && units[at + 1] >= FVM_UTF16_LOW_SURROGATE_BASE &&
        units[at + 1] <= FVM_UTF16_LOW_SURROGATE_MAX;
}


/* EN: Encode a copied range into context-owned WTF-8, keeping lone surrogates and zero bytes.
 * RU: Записать копию диапазона в WTF-8 контекста с одиночными суррогатами и нулевыми байтами. */
template<class Text>
static FVM_Result encode_units(Script &script, const Text &units, size_t begin, size_t end, FVM_Value &out)
{
    fvm_detail::vector<char> bytes;
    for (size_t i = begin; i < end; ++i)
    {
        FVM_Result status = script.work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        unsigned long code = units[i];
        if (pair_at(units, i, end))
        {
            code = FVM_UTF16_SUPPLEMENTARY_OFFSET +
                ((code - FVM_UTF16_HIGH_SURROGATE_BASE) << FVM_UTF16_PAIR_PAYLOAD_BITS) +
                units[i + 1] - FVM_UTF16_LOW_SURROGATE_BASE;
            ++i;
        }
        status = fvm_string_append(code, bytes);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const size_t size = bytes.size();
    bytes.push_back(0);
    FVM_Value borrowed;
    fvm_value_string_bytes(&borrowed, bytes.begin(), size);
    return fvm_value_to_string(script.context, &borrowed, &out);
}

/* EN/RU: See string_ranges.hpp. / См. string_ranges.hpp. */
FVM_Result encode_text(Script &script, const Units &units, size_t begin, size_t end, FVM_Value &out)
{
    return encode_units(script, units, begin, end, out);
}


namespace
{
enum TextMethod
{
    CharAt, CharCodeAt, Slice, Substring, Substr, IndexOf, LastIndexOf, Split,
    Concat, LowerCase, UpperCase, StringValue, ScalarCount, ScalarOffset,
    Match, Search, Replace, LocaleCompare, UnknownText
};

/* EN: Read a single unit from an already validated non-ASCII span.
 * RU: Прочитать одну единицу из уже проверенного буфера с кодами вне ASCII. */
unsigned int string_code_at(const FVM_Value &text, size_t bytes, size_t index)
{
    size_t at = 0;
    for (size_t unit = 0; at < bytes; ++unit)
    {
        unsigned long code = 0;
        if (fvm_string_read(text.string, bytes, at, code) != FVM_OK)
        {
            break; /* The counted immutable span was validated before the scan. */
        }
        if (code >= FVM_UTF16_SUPPLEMENTARY_OFFSET)
        {
            code -= FVM_UTF16_SUPPLEMENTARY_OFFSET;
            if (index == unit)
            {
                return static_cast<unsigned int>(FVM_UTF16_HIGH_SURROGATE_BASE + (code >> FVM_UTF16_PAIR_PAYLOAD_BITS));
            }
            if (index == ++unit)
            {
                return static_cast<unsigned int>(FVM_UTF16_LOW_SURROGATE_BASE + (code & FVM_UTF16_PAIR_PAYLOAD_MASK));
            }
        }
        else if (index == unit)
        {
            return static_cast<unsigned int>(code);
        }
    }
    return 0;
}

/* [GC:] EN: Read an already numeric index without allocating an owned UTF-16 copy per call.
 * RU: Прочитать по готовому числовому индексу без выделения отдельной копии UTF-16 на вызов. */
FVM_Result numeric_char_code(Script &script, const FVM_Value &text, double index, FVM_Value &out)
{
    const size_t bytes = fvm_string_size(text);
    size_t units = 0;
    FVM_Result status = script.work.step(bytes);
    if (status == FVM_OK)
    {
        status = fvm_context_string_length(script.context, text, bytes, units);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (bytes == units)
    {
        fvm_value_number(&out, ascii_char_code(text.string, bytes, index));
        return FVM_OK;
    }
    if (!(index >= 0 && index < static_cast<double>(units)))
    {
        fvm_value_number(&out, std::numeric_limits<double>::quiet_NaN());
        return FVM_OK;
    }
    const size_t at = static_cast<size_t>(index);
    const Units *view = 0;
    try
    {
        status = fvm_string_read_view(script.context, text, view);
    }
    catch (const std::bad_alloc &)
    {
        status = FVM_NOT_FOUND; /* The decoded cache is optional. */
    }
    if (status == FVM_OK || status == FVM_NOT_FOUND)
    {
        fvm_value_number(&out, status == FVM_OK ? (*view)[at] : string_code_at(text, bytes, at));
        return FVM_OK;
    }
    return status;
}

/* EN: Resolve exact builtin spellings, including FlashVM's Unicode extensions.
 * RU: Распознать точные имена встроенных функций и Unicode-расширений FlashVM. */
TextMethod string_method(const FVM_Value &key)
{
    const char *const names[] = {"charAt", "charCodeAt", "slice", "substring", "substr", "indexOf",
        "lastIndexOf", "split", "concat", "toLowerCase", "toUpperCase", "toString", "scalarCount", "scalarOffset",
        "match", "search", "replace", "localeCompare"};
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        if (core_name(key, names[i]))
        {
            return static_cast<TextMethod>(i);
        }
    }
    if (core_name(key, "toLocaleLowerCase"))
    {
        return LowerCase;
    }
    if (core_name(key, "toLocaleUpperCase"))
    {
        return UpperCase;
    }
    return core_name(key, "valueOf") ? StringValue : UnknownText;
}


#include "string_span.inc"
#include "string_index_operations.inc"
}


/* EN/RU: See core_members.hpp. / См. core_members.hpp. */
size_t string_member_arity(const FVM_Value &key)
{
    const TextMethod method = string_method(key);
    switch (method)
    {
    case UnknownText:
        return FVM_AVM2_NO_METHOD;
    case Concat:
    case LowerCase:
    case UpperCase:
    case StringValue:
        return 0;
    case CharAt:
    case CharCodeAt:
    case ScalarOffset:
    case Match:
    case LocaleCompare:
    case Search:
        return 1;
    default:
        return 2;
    }
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_string(const FVM_Value &receiver, const FVM_Value &key,
                                   size_t count, const FVM_Value *args, FVM_Value &out)
{
    const TextMethod method = string_method(key);
    if (method == UnknownText)
    {
        return FVM_NOT_FOUND;
    }
    const size_t max_arguments = method == Concat ? count : string_member_arity(key);
    if (count > max_arguments || (!count && (method == IndexOf || method == LastIndexOf)))
    {
        return raise_error(script_.context, NativeArgumentError, "Wrong number of String arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (method == StringValue)
    {
        out = receiver;
        return FVM_OK;
    }
    if (method == Match || method == Search || method == Replace ||
        (method == Split && count && regex_pattern(script_.context, args[0])))
    {
        return RegexOperation(*this).string(receiver, key, count, args, out);
    }
    const size_t limit = available_ / sizeof(unsigned int);
    if (method == CharCodeAt && (!count || (args[0].type == FVM_VALUE_NUMBER && !args[0].metatable)))
    {
        return numeric_char_code(script_, receiver, count ? args[0].number : 0, out);
    }
    /* [GC:] EN: Retain the snapshot path for scripted argument coercion.
     * The primitive indexed path borrows immutable bytes, with no allocation
     * proportional to receiver size. Charge the same virtual work as before.
     * RU: Для вызовов скрипта при приведении оставить снимок. При простых
     * аргументах заимствовать байты с прежним учётом работы без полной копии. */
    bool borrow = method == CharAt || method == CharCodeAt || method == Slice || method == Substr ||
        method == Substring || method == IndexOf || method == LastIndexOf ||
        method == ScalarCount || method == ScalarOffset;
    for (size_t i = 0; borrow && i < count; ++i)
    {
        borrow = args[i].type != FVM_VALUE_OBJECT && !args[i].metatable;
    }
    Units text;
    size_t length = 0;
    FVM_Result status;
    if (borrow)
    {
        const size_t bytes = fvm_string_size(receiver);
        status = script_.work.step(bytes);
        if (status == FVM_OK)
        {
            status = fvm_context_string_length(script_.context, receiver, bytes, length);
        }
    }
    else
    {
        status = decode_text(script_, receiver, limit, text);
        length = text.size();
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (method == LowerCase || method == UpperCase)
    {
        return fvm_string_case(script_.context, receiver, &out, method == UpperCase);
    }
    if (method == Concat)
    {
        for (size_t i = 0; i < count; ++i)
        {
            FVM_Value value = args[i];
            status = coerce_operand(value, StringType, FVM_AVM2_NO_CLASS, true);
            if (status == FVM_OK)
            {
                status = decode_text(script_, value, limit, text);
            }
            if (status != FVM_OK)
            {
                return status;
            }
        }
        return encode_text(script_, text, 0, text.size(), out);
    }
    if (method == LocaleCompare)
    {
        FVM_Value value;
        if (count)
        {
            value = args[0];
        }
        else
        {
            fvm_value_undefined(&value);
        }
        unsigned int version = script_.context->swf_info.version;
        if (script_.root)
        {
            unsigned int source_version = 0;
            if (fvm_movieclip_movie_version(script_.context, script_.root, &source_version) == FVM_OK)
            {
                version = source_version;
            }
        }
        const unsigned int string_null_coercion_version = 11; /* Flash Player 10.2. */
        if (version < string_null_coercion_version &&
            (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED))
        {
            fvm_value_number(&out, text.empty() ? 1 : 0);
            return FVM_OK;
        }
        status = coerce_operand(value, StringType, FVM_AVM2_NO_CLASS, true);
        Units other;
        if (status == FVM_OK)
        {
            status = decode_text(script_, value, limit - text.size(), other);
        }
        return status == FVM_OK ? compare_text(script_, text, other, out) : status;
    }
    const bool uses_delimiter = method == IndexOf || method == LastIndexOf || method == Split;
    const bool absent = method == Split && (!count || args[0].type == FVM_VALUE_UNDEFINED);
    double numbers[] = {0, static_cast<double>(length)};
    Units needle;
    if (uses_delimiter && !absent)
    {
        FVM_Value value = args[0];
        status = coerce_operand(value, StringType, FVM_AVM2_NO_CLASS, true);
        if (status == FVM_OK)
        {
            status = decode_text(script_, value, limit - text.size(), needle);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    for (size_t i = uses_delimiter ? 1 : 0; i < count; ++i)
    {
        FVM_Value value = args[i];
        status = coerce_operand(value, NumberType, FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
        numbers[i] = value.number;
    }
    if (method == Split)
    {
        const size_t capacity = text.size() + 1;
        const size_t maximum = count > 1 ? string_position(numbers[1], capacity, false) : capacity;
        return text_split(script_, text, needle, absent, maximum, out);
    }
    if (method == IndexOf || method == LastIndexOf)
    {
        const bool backwards = method == LastIndexOf;
        const double start = count > 1 ? numbers[1] : backwards ? static_cast<double>(length) : 0;
        if (borrow)
        {
            return text_search(script_, StringSpan(receiver, length), needle, start, backwards, out);
        }
        return text_search(script_, text, needle, start, backwards, out);
    }
    if (borrow)
    {
        return text_range(script_, method, StringSpan(receiver, length), numbers[0], numbers[1], out);
    }
    return text_range(script_, method, text, numbers[0], numbers[1], out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::string_from_codes(size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count > available_ / sizeof(unsigned int))
    {
        return FVM_OUT_OF_MEMORY;
    }
    Units units;
    units.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Result status = script_.work.step();
        FVM_Value value = args[i];
        if (status == FVM_OK)
        {
            status = coerce_operand(value, NumberType, FVM_AVM2_NO_CLASS);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        units.push_back(static_cast<unsigned int>(fvm_numeric_word(value.number) & FVM_UTF16_UNIT_MASK));
    }
    return encode_text(script_, units, 0, units.size(), out);
}
}
