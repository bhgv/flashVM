/* Copyright (c) 2026 bhgv
 * [GC:] EN: Copy byte ranges and convert Flash 9 ByteArray text.
 * RU: Копировать диапазоны и преобразовывать текст ByteArray Flash 9.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_fields.hpp"
#include "byte_array_shared.hpp"
#include "flashvm/acceleration.h"
#include "byte_array_ids.h"
#include "host_bindings.hpp"
#include "../core/numeric_constants.h"
#include "../core/string_internal.hpp"
#include <algorithm>

namespace fvm_avm2
{
namespace
{
const unsigned char UTF8Bom[] = {0xef, 0xbb, 0xbf}; /* Leading UTF-8 byte order mark. */
const unsigned char UTF16BigBom[] = {0xfe, 0xff};   /* Leading big-endian UTF-16 mark. */
const unsigned char UTF16LittleBom[] = {0xff, 0xfe}; /* Leading little-endian UTF-16 mark. */
const unsigned char UTF8Replacement[] = {0xef, 0xbf, 0xbd}; /* Encoded replacement for a lone surrogate. */
const size_t PrefixWidth = FVM_AVM2_UTF_PREFIX_WIDTH; /* Width of the writeUTF length field. */


/* EN: Test whether a counted range starts with the specified byte order mark.
 * RU: Проверить наличие указанной метки порядка байтов в начале диапазона. */
bool starts_with(const char *data, size_t size, const unsigned char *mark, size_t width)
{
    return size >= width && std::memcmp(data, mark, width) == 0;
}


/* [GC:] EN: Decode UTF-16 selected by a mark at the start of toString's input.
 * RU: Декодировать UTF-16, определённый меткой в начале входных данных toString. */
FVM_Result byte_array_utf16(Script &script, const char *data, size_t size, bool little, FVM_Value &out)
{
    const size_t width = sizeof(UTF16BigBom);
    const size_t count = (size - width) / width;
    fvm_detail::vector<unsigned short> units(count);
    const unsigned char *input = reinterpret_cast<const unsigned char *>(data) + width;
    for (size_t i = 0; i < count; ++i)
    {
        units[i] = static_cast<unsigned short>(read_byte_word(input + i * width, width, little));
    }
    return fvm_value_string_utf16(script.context, units.begin(), units.size(), &out);
}


/* [GC:] EN: Decode UTF-8, treating each malformed byte as a single legacy unit.
 * RU: Декодировать UTF-8, сохраняя каждый ошибочный байт как отдельную единицу. */
FVM_Result byte_array_utf8(Script &script, const char *data, size_t size, FVM_Value &out)
{
    size_t start = 0;
    size_t output_size = size;
    const size_t limit = byte_array_limit(script);
    fvm_detail::vector<char> repaired;
    for (size_t at = 0; at < size;)
    {
        unsigned long codepoint;
        const size_t invalid = at;
        if (fvm_utf8_read(data, size, &at, &codepoint) == FVM_UTF8_OK)
        {
            continue;
        }
        if (output_size >= limit)
        {
            return FVM_OUT_OF_MEMORY;
        }
        ++output_size; /* The malformed byte becomes a two-byte Unicode unit. */
        for (size_t i = start; i < invalid; ++i)
        {
            repaired.push_back(data[i]);
        }
        const FVM_Result status = fvm_string_append(static_cast<unsigned char>(data[invalid]), repaired);
        if (status != FVM_OK)
        {
            return status;
        }
        at = start = invalid + 1;
    }
    if (start)
    {
        for (size_t i = start; i < size; ++i)
        {
            repaired.push_back(data[i]);
        }
        data = repaired.begin();
        size = repaired.size();
    }
    return fvm_native_result(script.context, fvm_value_string_bytes(&out, data, size), &out);
}


}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
void store_byte_utf8(unsigned char *output, const char *input, size_t size)
{
    std::memcpy(output, input, size);
    for (size_t at = 0; at < size;)
    {
        const void *lead = std::memchr(input + at, FVM_WTF8_SURROGATE_LEAD, size - at);
        if (!lead)
        {
            break;
        }
        const size_t start = static_cast<const char *>(lead) - input;
        at = start;
        unsigned long codepoint;
        if (fvm_string_read(input, size, at, codepoint) == FVM_OK &&
            codepoint >= FVM_UNICODE_SURROGATE_MIN && codepoint <= FVM_UNICODE_SURROGATE_MAX)
        {
            std::memcpy(output + start, UTF8Replacement, sizeof(UTF8Replacement));
        }
        at = std::max(at, start + 1);
    }
}


/* EN/RU: Contract/Договор — byte_array_fields.hpp. */
void byte_fields::utf8_span(const char *&data, size_t &size)
{
    if (starts_with(data, size, UTF8Bom, sizeof(UTF8Bom)))
    {
        data += sizeof(UTF8Bom);
        size -= sizeof(UTF8Bom);
    }
    const void *nul = std::memchr(data, 0, size);
    if (nul)
    {
        size = static_cast<const char *>(nul) - data;
    }
}


namespace
{


/* [GC:] EN: Consume a text range with Flash 9 BOM and NUL behavior.
 * RU: Прочитать диапазон текста по правилам Flash 9 для BOM и NUL. */
FVM_Result decode_bytes(Script &script, const char *data, size_t size, bool whole, FVM_Value &out)
{
    const FVM_Result status = charge_byte_array(script, size);
    if (status != FVM_OK)
    {
        return status;
    }
    if (!whole)
    {
        byte_fields::utf8_span(data, size);
        return byte_array_utf8(script, data, size, out);
    }
    if (starts_with(data, size, UTF8Bom, sizeof(UTF8Bom)))
    {
        data += sizeof(UTF8Bom);
        size -= sizeof(UTF8Bom);
    }
    else
    {
        const bool little = starts_with(data, size, UTF16LittleBom, sizeof(UTF16LittleBom));
        if (little || starts_with(data, size, UTF16BigBom, sizeof(UTF16BigBom)))
        {
            return byte_array_utf16(script, data, size, little, out);
        }
    }
    return byte_array_utf8(script, data, size, out);
}
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::copy(ByteArray &bytes, bool read, size_t count, const FVM_Value *args)
{
    Script &script = frame_.script_;
    ByteArray *other = byte_array(script.context, args[0]);
    if (!other)
    {
        const bool absent = args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED;
        return raise_error(script.context, NativeTypeError, "Expected ByteArray argument",
            absent ? FVM_AVM2_BYTES_NULL_ARGUMENT : FVM_AVM2_COERCION_ERROR);
    }
    size_t values[2] = {0, 0};
    for (size_t i = 1; i < count; ++i)
    {
        double number;
        const FVM_Result status = argument_number(args[i], true, number);
        if (status != FVM_OK)
        {
            return status;
        }
        values[i - 1] = static_cast<size_t>(number);
    }
    if (bytes.shared() || other->shared())
    {
        return shared_copy(bytes, *other, read, values[0], values[1]);
    }
    ByteArrayBackingScope local_source(bytes);
    ByteArrayBackingScope local_other(*other);
    ByteArray &source = read ? bytes : *other;
    ByteArray &target = read ? *other : bytes;
    const size_t offset = values[0];
    const size_t start = read ? bytes.position : std::min(offset, source.data.size());
    const size_t destination = read ? offset : bytes.position;
    const size_t available = read ? bytes.available() : source.data.size() - start;
    const size_t amount = values[1] ? values[1] : available;
    if (amount > available)
    {
        return read ? raise_error(script.context, NativeEOFError, "End of ByteArray", FVM_AVM2_BYTES_EOF) :
            raise_error(script.context, NativeRangeError, "ByteArray source range is invalid", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    if (!read && !amount)
    {
        return FVM_OK;
    }
    if (amount > FVM_UINT32_MASK - destination)
    {
        return raise_error(script.context, NativeRangeError, "ByteArray destination range is invalid", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    FVM_Result status = charge_byte_array(script, amount);
    const size_t end = destination + amount;
    if (status == FVM_OK && end > target.data.size())
    {
        status = resize_byte_array(script, target.data, end);
        if (status == FVM_OK && read && &source != &target)
        {
            target.position = std::min(target.position, end);
        }
    }
    if (status == FVM_OK)
    {
        if (amount)
        {
            status = fvm_runtime_copy_bytes(script.context->runtime, target.data.begin() + destination,
                source.data.begin() + start, amount);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        bytes.position += amount;
    }
    return status;
}


/* [GC:] EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::read_text(ByteArray &bytes, bool whole, bool prefixed, const FVM_Value *count, FVM_Value &out)
{
    Script &script = frame_.script_;
    size_t amount = 0;
    if (!whole && !prefixed)
    {
        double number;
        const FVM_Result status = argument_number(*count, true, number);
        if (status != FVM_OK)
        {
            return status;
        }
        amount = static_cast<size_t>(number);
    }
    Bytes snapshot;
    bool short_input = false;
    const char *input = "";
    FVM_Result status = FVM_OK;
    {
        ByteArrayReadAccess access(bytes);
        const Bytes &data = access.data();
        if (whole)
        {
            amount = data.size();
        }
        else if (prefixed)
        {
            short_input = access.available() < PrefixWidth;
            if (!short_input)
            {
                amount = static_cast<size_t>(read_byte_word(data.begin() + bytes.position, PrefixWidth, bytes.little));
                bytes.position += PrefixWidth;
            }
        }
        short_input = short_input || (!whole && amount > access.available());
        if (!short_input && amount)
        {
            const size_t start = whole ? 0 : bytes.position;
            if (bytes.shared())
            {
                status = snapshot_byte_range(access, script.work, start, amount, byte_array_limit(script), snapshot);
                if (status == FVM_OK)
                {
                    input = reinterpret_cast<const char *>(snapshot.begin());
                }
            }
            else
            {
                input = reinterpret_cast<const char *>(data.begin() + start);
            }
        }
    }
    if (short_input)
    {
        return raise_error(script.context, NativeEOFError, "End of ByteArray", FVM_AVM2_BYTES_EOF);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    status = decode_bytes(script, input, amount, whole, out);
    if (status == FVM_OK && !whole)
    {
        bytes.position += amount;
    }
    return status;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::write_text(ByteArray &bytes, bool prefixed, const FVM_Value &value)
{
    Script &script = frame_.script_;
    FVM_Value string;
    FVM_Result status = argument_text(value, string);
    if (status != FVM_OK)
    {
        return status;
    }
    const size_t size = fvm_string_size(string);
    if (prefixed && size > FVM_AVM2_UTF_LENGTH_MAX)
    {
        return raise_error(script.context, NativeRangeError, "ByteArray UTF string is too long", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    const size_t prefix = prefixed ? PrefixWidth : 0;
    const size_t limit = byte_array_limit(script);
    if (size > limit || prefix > limit - size || bytes.position > limit - size - prefix)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t end = bytes.position + prefix + size;
    status = charge_byte_array(script, size);
    if (status != FVM_OK)
    {
        return status;
    }
    {
        ByteArrayWriteAccess access(bytes);
        Bytes &data = access.data();
        if (end > data.size())
        {
            status = access.resize(script, end);
        }
        if (status == FVM_OK)
        {
            if (prefixed)
            {
                write_byte_word(data.begin() + bytes.position, prefix, bytes.little, size);
            }
            if (size)
            {
                store_byte_utf8(data.begin() + bytes.position + prefix, string.string, size);
            }
            bytes.position = end;
        }
    }
    return status;
}
}
