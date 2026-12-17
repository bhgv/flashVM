/* Copyright (c) 2026 bhgv
 * [GC:] EN: Implement Player 9 URI, escape and XML name operations on counted strings.
 * RU: Реализовать URI, экранирование и проверку имён XML Player 9 над строками с длиной.
 */
#include "uri_utilities.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "builtin_names.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "xml_names.hpp"
#include "../core/string_internal.hpp"
#include "../standard/url_constants.h"
#include "../core/value_vector_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
const char *const UriNames[] = {
    "decodeURI", "decodeURIComponent", "encodeURI", "encodeURIComponent", "escape",
    "unescape", "escapeMultiByte", "unescapeMultiByte", "isXMLName"
}; /* GlobalNative order starting at NativeDecodeURI. */
const char Hex[] = "0123456789ABCDEF"; /* Uppercase encoding alphabet. */
const char Reserved[] = ";/?:@&=+$,#"; /* Reserved URI punctuation including the fragment separator. */
const char UriSafe[] = "-_.!~*'()";    /* Additional literal URI component characters. */
const char EscapeSafe[] = "@-_.*+/";   /* Additional literal legacy escape characters. */
const int InvalidURI = 1052;          /* URIError for malformed scalar and percent sequences. */


/* EN: Classify a literal ASCII character without locale dependence.
 * RU: Распознать ASCII-символ без зависимости от локали. */
bool ascii_word(unsigned int c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}


/* EN: Membership in a terminated set of nonzero ASCII characters.
 * RU: Проверить принадлежность набору ненулевых символов ASCII. */
bool has(const char *set, unsigned int c)
{
    return c && c < 128 && std::strchr(set, static_cast<int>(c)) != 0;
}


/* EN: Return one hexadecimal digit or a failure sentinel.
 * RU: Вернуть значение шестнадцатеричной цифры либо признак ошибки. */
int hex(unsigned int c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + FVM_URL_HEX_ALPHA_FIRST;
    }
    return c >= 'A' && c <= 'F' ? c - 'A' + FVM_URL_HEX_ALPHA_FIRST : -1;
}


/* EN: Append one escaped byte with uppercase hexadecimal digits.
 * RU: Дописать экранированный байт с шестнадцатеричными цифрами в верхнем регистре. */
void percent(fvm_detail::vector<char> &bytes, unsigned int unit)
{
    bytes.push_back('%');
    if (unit > 0xff)
    {
        bytes.push_back('u');
        bytes.push_back(Hex[(unit >> 12) & 15]);
        bytes.push_back(Hex[(unit >> 8) & 15]);
    }
    bytes.push_back(Hex[(unit >> 4) & 15]);
    bytes.push_back(Hex[unit & 15]);
}


/* EN: Read two hex digits after a percent at offset. Leave offset on failure.
 * RU: Прочитать две цифры после процента по offset. Не менять offset при ошибке. */
bool percent_byte(const char *text, size_t size, size_t &offset, char &out)
{
    if (size - offset < 3 || text[offset] != '%')
    {
        return false;
    }
    const int high = hex(static_cast<unsigned char>(text[offset + 1]));
    const int low = hex(static_cast<unsigned char>(text[offset + 2]));
    if (high < 0 || low < 0)
    {
        return false;
    }
    out = static_cast<char>(high * 16 + low);
    offset += 3;
    return true;
}


/* EN: Append a counted byte span to a private conversion buffer.
 * RU: Дописать заданное число байтов в частный буфер преобразования. */
void append(fvm_detail::vector<char> &out, const char *begin, size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        out.push_back(begin[i]);
    }
}


/* EN: Decode one URI scalar, preserving the original escape of reserved characters.
 * RU: Декодировать символ URI, сохранив исходное экранирование зарезервированных символов. */
bool decode_scalar(const char *text, size_t size, size_t &at, bool preserve, fvm_detail::vector<char> &out)
{
    const size_t start = at;
    char chars[4];
    if (!percent_byte(text, size, at, chars[0]))
    {
        return false;
    }
    const unsigned char lead = static_cast<unsigned char>(chars[0]);
    if (lead < 128)
    {
        if (preserve && has(Reserved, lead))
        {
            append(out, text + start, at - start);
        }
        else
        {
            out.push_back(chars[0]);
        }
        return true;
    }
    const size_t length = lead < 0xe0 ? 2 : lead < 0xf0 ? 3 : 4;
    for (size_t i = 1; i < length; ++i)
    {
        if (!percent_byte(text, size, at, chars[i]))
        {
            return false;
        }
    }
    if (fvm_utf8_validate(chars, length, 0) != FVM_UTF8_OK)
    {
        return false;
    }
    append(out, chars, length);
    return true;
}


/* EN: Process URI text with a decoded UTF-8 scalar per work step.
 * RU: Обработать текст URI по одному символу UTF-8 за шаг бюджета. */
FVM_Result uri_bytes(const FVM_Value &value, GlobalNative id, FVM_ExecutionWorkScope &work, fvm_detail::vector<char> &out)
{
    const bool decode = id == NativeDecodeURI || id == NativeDecodeURIComponent;
    const bool whole = id == NativeDecodeURI || id == NativeEncodeURI;
    const size_t size = fvm_string_size(value);
    size_t at = 0;
    while (at < size)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        if (decode && value.string[at] == '%')
        {
            if (!decode_scalar(value.string, size, at, whole, out))
            {
                return FVM_INVALID_ARGUMENT;
            }
            continue;
        }
        const size_t start = at;
        unsigned long scalar = 0;
        if (fvm_utf8_read(value.string, size, &at, &scalar) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (decode || ascii_word(scalar) || has(UriSafe, scalar) || (whole && has(Reserved, scalar)))
        {
            append(out, value.string + start, at - start);
            continue;
        }
        for (size_t i = start; i < at; ++i)
        {
            percent(out, static_cast<unsigned char>(value.string[i]));
        }
    }
    return FVM_OK;
}


/* EN: Interpret one legacy escape, keeping malformed sequences literal.
 * RU: Раскодировать одну старую escape-последовательность. Ошибочные оставить буквальными. */
unsigned int unescape_unit(const fvm_detail::vector<unsigned int> &input, size_t &at)
{
    if (input[at] != '%')
    {
        return input[at++];
    }
    ++at;
    const bool wide = at < input.size() && input[at] == 'u';
    const size_t start = at + (wide ? 1 : 0);
    const size_t digits = wide ? 4 : 2;
    if (input.size() - start < digits)
    {
        return '%';
    }
    unsigned int value = 0;
    for (size_t i = 0; i < digits; ++i)
    {
        const int digit = hex(input[start + i]);
        if (digit < 0)
        {
            return '%';
        }
        value = value * 16 + digit;
    }
    at = start + digits;
    return value;
}


/* EN: Convert legacy escape text in UTF-16 units, including lone surrogates.
 * RU: Преобразовать старые escape-последовательности в единицах UTF-16, включая одиночные суррогаты. */
FVM_Result legacy_bytes(const FVM_Value &value, bool decode, FVM_ExecutionWorkScope &work, fvm_detail::vector<char> &out)
{
    fvm_detail::vector<unsigned int> input, decoded;
    FVM_Result result = fvm_string_units(value, input);
    for (size_t i = 0; result == FVM_OK && i < input.size();)
    {
        result = work.step();
        if (result != FVM_OK)
        {
            break;
        }
        if (decode)
        {
            decoded.push_back(unescape_unit(input, i));
        }
        else
        {
            const unsigned int c = input[i++];
            if (ascii_word(c) || has(EscapeSafe, c))
            {
                out.push_back(static_cast<char>(c));
            }
            else
            {
                percent(out, c);
            }
        }
    }
    for (size_t i = 0; result == FVM_OK && i < decoded.size(); ++i)
    {
        unsigned long c = decoded[i];
        if (c >= FVM_UTF16_HIGH_SURROGATE_BASE && c <= FVM_UTF16_HIGH_SURROGATE_MAX && i + 1 < decoded.size() &&
            decoded[i + 1] >= FVM_UTF16_LOW_SURROGATE_BASE && decoded[i + 1] <= FVM_UTF16_LOW_SURROGATE_MAX)
        {
            c = FVM_UTF16_SUPPLEMENTARY_OFFSET + ((c - FVM_UTF16_HIGH_SURROGATE_BASE) << FVM_UTF16_PAIR_PAYLOAD_BITS) +
                decoded[++i] - FVM_UTF16_LOW_SURROGATE_BASE;
        }
        result = fvm_string_append(c, out);
    }
    return result;
}


/* EN: Read escaped UTF-8, producing a replacement scalar for malformed bytes.
 * RU: Прочитать экранированный UTF-8, заменив ошибочные байты символом замены. */
void append_lossy(const char *text, size_t size, fvm_detail::vector<char> &out)
{
    for (size_t at = 0; at < size;)
    {
        const size_t start = at;
        unsigned long scalar = 0;
        if (fvm_utf8_read(text, size, &at, &scalar) == FVM_UTF8_OK)
        {
            append(out, text + start, at - start);
        }
        else
        {
            append(out, "\xef\xbf\xbd", 3);
            at = start + 1;
        }
    }
}


/* EN: Decode runs of escaped bytes, or escape UTF-8 until a literal NUL.
 * RU: Декодировать серии экранированных байтов либо экранировать UTF-8 до буквального NUL. */
FVM_Result multibyte(const FVM_Value &value, bool decode, FVM_ExecutionWorkScope &work, fvm_detail::vector<char> &out)
{
    const size_t size = fvm_string_size(value);
    size_t at = 0;
    while (at < size && value.string[at])
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        if (decode && value.string[at] == '%')
        {
            fvm_detail::vector<char> run;
            char byte = 0;
            while (at < size && percent_byte(value.string, size, at, byte))
            {
                const FVM_Result progress = work.step();
                if (progress != FVM_OK)
                {
                    return progress;
                }
                run.push_back(byte);
            }
            append_lossy(run.begin(), run.size(), out);
            if (at < size && value.string[at] == '%')
            {
                ++at;
                for (unsigned int i = 0; i < 2 && at < size && value.string[at]; ++i)
                {
                    if (hex(static_cast<unsigned char>(value.string[at++])) < 0)
                    {
                        break;
                    }
                }
            }
        }
        else
        {
            const size_t start = at;
            unsigned long scalar = 0;
            if (fvm_string_read(value.string, size, at, scalar) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (scalar >= FVM_UTF16_HIGH_SURROGATE_BASE && scalar <= FVM_UTF16_LOW_SURROGATE_MAX)
            {
                if (decode)
                {
                    append(out, "\xef\xbf\xbd", 3);
                }
                else
                {
                    percent(out, 0xef);
                    percent(out, 0xbf);
                    percent(out, 0xbd);
                }
            }
            else if (decode || ascii_word(scalar))
            {
                append(out, value.string + start, at - start);
            }
            else
            {
                for (size_t i = start; i < at; ++i)
                {
                    percent(out, static_cast<unsigned char>(value.string[i]));
                }
            }
        }
    }
    return FVM_OK;
}


/* EN: Test an XML 1.0 NCName start character.
 * RU: Проверить начальный символ NCName по XML 1.0. */
bool xml_start(unsigned long c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' ||
        (c >= 0xc0 && c <= 0xd6) || (c >= 0xd8 && c <= 0xf6) || (c >= 0xf8 && c <= 0x2ff) ||
        (c >= 0x370 && c <= 0x37d) || (c >= 0x37f && c <= 0x1fff) || (c >= 0x200c && c <= 0x200d) ||
        (c >= 0x2070 && c <= 0x218f) || (c >= 0x2c00 && c <= 0x2fef) || (c >= 0x3001 && c <= 0xd7ff) ||
        (c >= 0xf900 && c <= 0xfdcf) || (c >= 0xfdf0 && c <= 0xfffd) || (c >= 0x10000 && c <= 0xeffff);
}


/* EN: Check a counted NCName with the current script budget.
 * RU: Проверить NCName с длиной в рамках бюджета текущего скрипта. */
FVM_Result check_xml_name(const FVM_Value &value, FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    const size_t size = fvm_string_size(value);
    size_t at = 0;
    unsigned long c = 0;
    bool valid = size && fvm_utf8_read(value.string, size, &at, &c) == FVM_UTF8_OK && xml_start(c);
    while (valid && at < size)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
        valid = fvm_utf8_read(value.string, size, &at, &c) == FVM_UTF8_OK &&
            (xml_start(c) || c == '.' || c == '-' || (c >= '0' && c <= '9') || c == 0xb7 ||
             (c >= 0x300 && c <= 0x36f) || (c >= 0x203f && c <= 0x2040));
    }
    fvm_value_boolean(&out, valid);
    return FVM_OK;
}
}


/* EN/RU: See uri_utilities.hpp. / См. uri_utilities.hpp. */
bool is_uri_utility(GlobalNative id)
{
    return id >= NativeDecodeURI && id <= NativeIsXMLName;
}


/* EN/RU: See uri_utilities.hpp. / См. uri_utilities.hpp. */
const char *uri_utility_name(GlobalNative id)
{
    return UriNames[id - NativeDecodeURI];
}


/* EN/RU: See uri_utilities.hpp. / См. uri_utilities.hpp. */
GlobalNative uri_utility(const FVM_Value &name, unsigned int packages)
{
    for (size_t i = 0; i < sizeof(UriNames) / sizeof(*UriNames); ++i)
    {
        const GlobalNative id = static_cast<GlobalNative>(NativeDecodeURI + i);
        const unsigned int package = id == NativeEscapeMultiByte || id == NativeUnescapeMultiByte ?
            UtilsPackage : PublicPackage;
        if ((packages & package) && core_name(name, UriNames[i]))
        {
            return id;
        }
    }
    return NoNative;
}


/* [GC:] EN/RU: See uri_utilities.hpp. / См. uri_utilities.hpp. */
FVM_Result unescape_multibyte(FVM_Context *context, FVM_ExecutionWorkScope &work,
                             const FVM_Value &text, FVM_Value &out)
{
    fvm_detail::vector<char> bytes;
    FVM_Result result = multibyte(text, true, work, bytes);
    if (result == FVM_OK)
    {
        result = fvm_value_string_bytes(&out, bytes.empty() ? "" : bytes.begin(), bytes.size());
    }
    return fvm_native_result(context, result, &out);
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::call_uri_utility(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    if (count != 1)
    {
        return raise_error(script_.context, NativeArgumentError, "String utility expects one argument", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativeIsXMLName && (args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED))
    {
        fvm_value_boolean(&out, 0);
        return FVM_OK;
    }
    XmlName qname;
    if (id == NativeIsXMLName && xml_qname(script_.context, args[0], qname))
    {
        return check_xml_name(qname.local, script_.work, out);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(script_.context, values);
    values[0] = args[0];
    FVM_Result result = coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
    if (result != FVM_OK)
    {
        return result;
    }
    if (id == NativeIsXMLName)
    {
        return check_xml_name(values[0], script_.work, out);
    }
    if (id == NativeUnescapeMultiByte)
    {
        return unescape_multibyte(script_.context, script_.work, values[0], out);
    }
    fvm_detail::vector<char> bytes;
    if (id <= NativeEncodeURIComponent)
    {
        result = uri_bytes(values[0], id, script_.work, bytes);
        if (result == FVM_INVALID_ARGUMENT)
        {
            return raise_error(script_.context, NativeURIError, "Malformed URI", InvalidURI);
        }
    }
    else if (id <= NativeUnescape)
    {
        result = legacy_bytes(values[0], id == NativeUnescape, script_.work, bytes);
    }
    else
    {
        result = multibyte(values[0], false, script_.work, bytes);
    }
    if (result == FVM_OK)
    {
        result = fvm_value_string_bytes(&out, bytes.empty() ? "" : bytes.begin(), bytes.size());
    }
    return fvm_native_result(script_.context, result, &out);
}
}
