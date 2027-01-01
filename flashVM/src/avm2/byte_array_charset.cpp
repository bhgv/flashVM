/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert counted text for the AVM2 binary stream methods.
 * RU: Преобразовывать строки заданной длины для двоичных потоков AVM2.
 */
#include "activation.hpp"
#include "byte_array.hpp"
#include "byte_array_fields.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "host_bindings.hpp"
#include "../core/string_internal.hpp"
#include "../core/value_vector_root_scope.hpp"
#include <algorithm>

namespace fvm_avm2
{
namespace
{
const unsigned int AsciiLimit = 0x80; /* First byte with a code-page-specific mapping. */
const unsigned int ByteValues = 0x100; /* Count of distinct byte values. */
const unsigned short Unmapped = 0xfffd; /* Replacement character for an unmapped byte. */
const size_t UnitWidth = 2; /* Byte width of one UTF-16 code unit. */
const unsigned short Bom = 0xfeff; /* UTF-16 byte order mark in its declared order. */
const unsigned short ReversedBom = 0xfffe; /* UTF-16 mark in the opposite order. */

enum Codec
{
    Utf8,       /* UTF-8 scalar values. */
    Utf16,      /* UTF-16 with BOM detection and little-endian default. */
    Utf16LE,    /* Explicit little-endian UTF-16. */
    Utf16BE,    /* Explicit big-endian UTF-16. */
    Ascii,      /* US-ASCII. */
    Latin1,     /* ISO-8859-1, including C1 control codes. */
    SingleByte  /* Mapped single-byte character set. */
};

struct Charset
{
    const char *labels;        /* Case-insensitive aliases delimited by '|'. */
    Codec codec;               /* Selected decoder and encoder. */
    const unsigned short *map; /* Unicode value for byte minus first. */
    unsigned int first;        /* Lower bytes are mapped to themselves. */
};

#include "charset_tables.inc"


/* EN: Normalize one byte from a charset label without using the process locale.
 * RU: Нормализовать байт имени кодировки независимо от локали процесса. */
char label_byte(char value)
{
    if (value >= 'A' && value <= 'Z')
    {
        return static_cast<char>(value + ('a' - 'A'));
    }
    return value == '_' ? '-' : value;
}


/* EN: Match an entire counted name to a charset, defaulting to portable UTF-8.
 * RU: Сопоставить всё имя кодировки и по умолчанию выбрать переносимую UTF-8. */
const Charset &find_charset(const FVM_Value &name)
{
    const size_t size = fvm_value_string_size(&name);
    for (size_t i = 0; i < sizeof(Charsets) / sizeof(*Charsets); ++i)
    {
        const char *alias = Charsets[i].labels;
        while (*alias)
        {
            const char *end = std::strchr(alias, '|');
            if (!end)
            {
                end = alias + std::strlen(alias);
            }
            if (static_cast<size_t>(end - alias) == size)
            {
                size_t at = 0;
                while (at < size && label_byte(name.string[at]) == alias[at])
                {
                    ++at;
                }
                if (at == size)
                {
                    return Charsets[i];
                }
            }
            alias = *end ? end + 1 : end;
        }
    }
    return Charsets[0];
}


/* EN: Decode the given byte with the selected single-byte map.
 * RU: Преобразовать байт по выбранной однобайтовой таблице. */
unsigned short byte_unit(const Charset &charset, unsigned int byte)
{
    if (charset.codec == Ascii && byte >= AsciiLimit)
    {
        return Unmapped;
    }
    return charset.map && byte >= charset.first ? charset.map[byte - charset.first] :
        static_cast<unsigned short>(byte);
}


/* [GC:] EN: Decode a borrowed byte span. Return an owned VM string in out on success.
 * RU: Декодировать заимствованные байты и передать строку VM через out при успехе. */
FVM_Result decode_text(FVM_Context *context, const Charset &charset, const unsigned char *data,
                       size_t size, FVM_Value &out)
{
    const size_t limit = byte_array_limit(context);
    if (charset.codec >= Utf16 && charset.codec <= Utf16BE)
    {
        bool little = charset.codec != Utf16BE;
        if (size >= UnitWidth)
        {
            const uint64_t first = read_byte_word(data, UnitWidth, little);
            if (first == Bom || (charset.codec == Utf16 && first == ReversedBom))
            {
                little = first == Bom ? little : !little;
                data += UnitWidth;
                size -= UnitWidth;
            }
        }
        fvm_detail::vector<unsigned short> units;
        for (size_t at = 0; at + UnitWidth <= size; at += UnitWidth)
        {
            units.push_back(static_cast<unsigned short>(read_byte_word(data + at, UnitWidth, little)));
        }
        if (size % UnitWidth)
        {
            units.push_back(Unmapped);
        }
        return fvm_value_string_utf16(context, units.begin(), units.size(), &out);
    }
    fvm_detail::vector<char> decoded;
    size_t at = 0;
    if (charset.codec == Utf8 && size >= 3 && data[0] == 0xef && data[1] == 0xbb && data[2] == 0xbf)
    {
        at = 3; /* Skip a leading UTF-8 BOM, preserving any later U+FEFF. */
    }
    while (at < size)
    {
        unsigned long codepoint;
        if (charset.codec == Utf8)
        {
            const size_t previous = at;
            if (fvm_utf8_read(reinterpret_cast<const char *>(data), size, &at, &codepoint) != FVM_UTF8_OK)
            {
                codepoint = Unmapped;
                at = previous + 1;
            }
        }
        else
        {
            codepoint = byte_unit(charset, data[at++]);
        }
        char encoded[FVM_UTF8_MAX_SEQUENCE_BYTES];
        size_t used = 0;
        if (fvm_utf8_write(codepoint, encoded, sizeof(encoded), &used) != FVM_UTF8_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (used > limit - decoded.size())
        {
            return FVM_OUT_OF_MEMORY;
        }
        for (size_t i = 0; i < used; ++i)
        {
            decoded.push_back(encoded[i]);
        }
    }
    const FVM_Result result = fvm_value_string_bytes(&out, decoded.begin(), decoded.size());
    return fvm_native_result(context, result, &out);
}


/* EN: Store a UTF-16 unit in the native buffer at its last two bytes.
 * RU: Добавить единицу UTF-16 в последние два байта нативного буфера. */
void append_unit(Bytes &encoded, unsigned int unit, bool little)
{
    const size_t offset = encoded.size();
    encoded.resize(offset + UnitWidth);
    write_byte_word(encoded.begin() + offset, UnitWidth, little, unit);
}

struct Mapping
{
    unsigned short unit; /* Unicode key for the reverse lookup. */
    unsigned short byte; /* Final byte if the charset has duplicate keys. */

    /* EN: Sort by Unicode, then by decreasing byte. / RU: Упорядочить по Unicode и убыванию байта. */
    bool operator<(const Mapping &other) const
    {
        return unit < other.unit || (unit == other.unit && byte > other.byte);
    }
};


/* EN: Find a Unicode key in a sorted code page, returning fallback if absent.
 * RU: Найти ключ Unicode в отсортированной таблице либо вернуть подстановку. */
unsigned char mapped_byte(const Mapping *first, const Mapping *last, unsigned long codepoint, unsigned char fallback)
{
    if (codepoint < Unmapped)
    {
        const Mapping key = {static_cast<unsigned short>(codepoint), ByteValues - 1};
        const Mapping *found = std::lower_bound(first, last, key);
        if (found != last && found->unit == key.unit)
        {
            return static_cast<unsigned char>(found->byte);
        }
    }
    return fallback;
}


/* EN: Encode VM text into owned staging bytes without changing the stream.
 * RU: Записать строку VM во временные байты без изменения потока. */
FVM_Result encode_text(const Charset &charset, const FVM_Value &text, size_t limit, Bytes &encoded)
{
    const size_t size = fvm_string_size(text);
    if (charset.codec == Utf8)
    {
        if (size > limit)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (size)
        {
            encoded.resize(size);
            store_byte_utf8(encoded.begin(), text.string, size);
        }
        return FVM_OK;
    }

    Mapping reverse[ByteValues];
    size_t entries = 0;
    unsigned char fallback = '?';
    if (charset.codec == SingleByte)
    {
        for (unsigned int byte = 0; byte < ByteValues; ++byte)
        {
            const unsigned short unit = byte_unit(charset, byte);
            if (unit != Unmapped)
            {
                const Mapping mapping = {unit, static_cast<unsigned short>(byte)};
                reverse[entries++] = mapping;
            }
        }
        std::sort(reverse, reverse + entries);
        fallback = mapped_byte(reverse, reverse + entries, '?', fallback);
    }
    const bool wide = charset.codec >= Utf16 && charset.codec <= Utf16BE;
    for (size_t at = 0; at < size;)
    {
        unsigned long cp = 0;
        const FVM_Result result = fvm_string_read(text.string, size, at, cp);
        if (result != FVM_OK)
        {
            return result;
        }
        const bool pair = cp >= FVM_UTF16_SUPPLEMENTARY_OFFSET;
        const size_t amount = wide ? UnitWidth * (pair ? 2 : 1) : 1;
        if (amount > limit - encoded.size())
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (wide)
        {
            const bool little = charset.codec != Utf16BE;
            if (pair)
            {
                cp -= FVM_UTF16_SUPPLEMENTARY_OFFSET;
                append_unit(encoded, FVM_UTF16_HIGH_SURROGATE_BASE + (cp >> FVM_UTF16_PAIR_PAYLOAD_BITS), little);
                cp = FVM_UTF16_LOW_SURROGATE_BASE + (cp & FVM_UTF16_PAIR_PAYLOAD_MASK);
            }
            append_unit(encoded, static_cast<unsigned int>(cp), little);
        }
        else if (charset.codec == SingleByte)
        {
            encoded.push_back(mapped_byte(reverse, reverse + entries, cp, fallback));
        }
        else
        {
            const unsigned int upper = charset.codec == Ascii ? AsciiLimit : ByteValues;
            encoded.push_back(cp < upper ? static_cast<unsigned char>(cp) : fallback);
        }
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: Contract/Договор — byte_array_fields.hpp. */
FVM_Result byte_fields::decode_multibyte(FVM_Context *context, const FVM_Value &encoding,
    const unsigned char *data, size_t size, FVM_Value &out)
{
    return decode_text(context,find_charset(encoding),data,size,out);
}


/* EN/RU: Contract/Договор — byte_array_fields.hpp. */
FVM_Result byte_fields::encode_multibyte(const FVM_Value &encoding, const FVM_Value &text,
    size_t limit, Bytes &encoded)
{
    return encode_text(find_charset(encoding),text,limit,encoded);
}


/* [GC:] EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::multibyte(ByteArray &bytes, bool read, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(script.context, values);
    double amount = 0;
    FVM_Result result = read ? argument_number(args[0], true, amount) : argument_text(args[0], values[0]);
    if (result == FVM_OK)
    {
        result = argument_text(args[1], values[1]);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (read)
    {
        const size_t size = static_cast<size_t>(amount);
        Bytes snapshot;
        const unsigned char *data = 0;
        bool short_input;
        {
            ByteArrayReadAccess access(bytes);
            short_input = size > access.available();
            if (!short_input && size)
            {
                if (bytes.shared())
                {
                    result = snapshot_byte_range(access, script.work, bytes.position, size,
                        byte_array_limit(script), snapshot);
                    data = snapshot.begin();
                }
                else
                {
                    data = access.data().begin() + bytes.position;
                }
            }
        }
        if (short_input)
        {
            return raise_error(script.context, NativeEOFError, "End of ByteArray", FVM_AVM2_BYTES_EOF);
        }
        if (result == FVM_OK)
        {
            result = charge_byte_array(script, size);
        }
        if (result == FVM_OK)
        {
            result = byte_fields::decode_multibyte(script.context, values[1], data, size, out);
        }
        if (result == FVM_OK)
        {
            bytes.position += size;
        }
        return result;
    }
    const size_t limit = byte_array_limit(script);
    if (bytes.position > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = charge_byte_array(script, fvm_string_size(values[0]));
    Bytes encoded;
    if (result == FVM_OK)
    {
        result = byte_fields::encode_multibyte(values[1], values[0], limit - bytes.position, encoded);
    }
    if (result != FVM_OK || !encoded.size())
    {
        return result;
    }
    const size_t end = bytes.position + encoded.size();
    {
        ByteArrayWriteAccess access(bytes);
        Bytes &data = access.data();
        if (end > data.size())
        {
            result = access.resize(script, end);
        }
        if (result == FVM_OK)
        {
            std::memcpy(data.begin() + bytes.position, encoded.begin(), encoded.size());
            bytes.position = end;
        }
    }
    return result;
}
}
