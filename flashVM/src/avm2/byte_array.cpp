/* Copyright (c) 2026 bhgv
 * [GC:] EN: Own local AVM2 binary buffers and dispatch their native methods.
 * RU: Владеть локальными буферами AVM2 и вызывать их нативные методы.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "amf3.hpp"
#include "amf_contracts.hpp"
#include "byte_array.hpp"
#include "byte_array_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../core/numeric_constants.h"
#include "../core/object_root_scope.hpp"
#include "../core/string_internal.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/execution.h"
#include <algorithm>
#include <memory>

namespace fvm_avm2
{
namespace
{
const char BigEndian[] = "bigEndian";        /* AS3 spelling of big-endian order. */
const char LittleEndian[] = "littleEndian";  /* AS3 spelling of little-endian order. */

enum Codec { Boolean, Signed, Unsigned, Float, Double, UTF, UTFBytes, MultiByte, Copy, Zlib, Text, AMF };

struct Member
{
    const char *name; /* Exact public method name. */
    Codec codec;      /* Shared reader/writer primitive. */
    unsigned int arity; /* Declared argument count. */
    unsigned int width; /* Fixed-size operand width, or zero. */
    bool input;       /* True for reads, uncompress, and toString. */
};

const Member Methods[] = {
    {"readBoolean", Boolean, 0, 1, true}, {"writeBoolean", Boolean, 1, 1, false},
    {"readByte", Signed, 0, 1, true}, {"readUnsignedByte", Unsigned, 0, 1, true},
    {"writeByte", Signed, 1, 1, false},
    {"readShort", Signed, 0, 2, true}, {"readUnsignedShort", Unsigned, 0, 2, true},
    {"writeShort", Signed, 1, 2, false},
    {"readInt", Signed, 0, 4, true}, {"readUnsignedInt", Unsigned, 0, 4, true},
    {"writeInt", Signed, 1, 4, false}, {"writeUnsignedInt", Unsigned, 1, 4, false},
    {"readFloat", Float, 0, 4, true}, {"writeFloat", Float, 1, 4, false},
    {"readDouble", Double, 0, 8, true}, {"writeDouble", Double, 1, 8, false},
    {"readUTF", UTF, 0, 0, true}, {"readUTFBytes", UTFBytes, 1, 0, true},
    {"writeUTF", UTF, 1, 0, false}, {"writeUTFBytes", UTFBytes, 1, 0, false},
    {"readMultiByte", MultiByte, 2, 0, true}, {"writeMultiByte", MultiByte, 2, 0, false},
    {"readBytes", Copy, 3, 0, true}, {"writeBytes", Copy, 3, 0, false},
    {"compress", Zlib, 0, 0, false}, {"uncompress", Zlib, 0, 0, true},
    {"readObject", AMF, 0, 0, true}, {"writeObject", AMF, 1, 0, false},
    {"toString", Text, 0, 0, true}
}; /* Flash Player 9 binary and UTF operations. */


/* EN: Release the native allocation at object finalization.
 * RU: Освободить нативную память при финализации объекта. */
void release_bytes(void *resource)
{
    delete static_cast<ByteArray *>(resource);
}


/* EN: Recognize a canonical uint key, including the full uint range.
 * RU: Распознать канонический uint-ключ во всём диапазоне. */
bool index_key(const FVM_Value &key, size_t &index)
{
    if (key.type != FVM_VALUE_STRING)
    {
        return false;
    }
    const size_t size = fvm_string_size(key);
    if (!size || size > 10 || (size > 1 && key.string[0] == '0'))
    {
        return false;
    }
    uint64_t number = 0;
    for (size_t i = 0; i < size; ++i)
    {
        const unsigned int digit = static_cast<unsigned char>(key.string[i]) - '0';
        if (digit > 9)
        {
            return false;
        }
        number = number * 10U + digit;
    }
    index = static_cast<size_t>(number);
    return number <= FVM_UINT32_MASK;
}


/* EN: Find the fixed method descriptor for key.
 * RU: Найти описание встроенного метода key. */
const Member *find_method(const FVM_Value &key)
{
    for (size_t i = 0; i < sizeof(Methods) / sizeof(*Methods); ++i)
    {
        if (core_name(key, Methods[i].name))
        {
            return Methods + i;
        }
    }
    return 0;
}


/* EN: Convert bits read from a fixed-width field into an AS3 value.
 * RU: Преобразовать прочитанные биты поля фиксированной длины в значение AS3. */
void decode_number(const Member &member, uint64_t bits, FVM_Value &out)
{
    if (member.codec == Boolean)
    {
        fvm_value_boolean(&out, bits != 0);
        return;
    }
    double number;
    if (member.codec == Float)
    {
        const uint32_t word = static_cast<uint32_t>(bits);
        float value;
        std::memcpy(&value, &word, sizeof(value));
        number = value;
    }
    else if (member.codec == Double)
    {
        std::memcpy(&number, &bits, sizeof(number));
    }
    else
    {
        const uint64_t range = static_cast<uint64_t>(1) << (member.width * FVM_AVM2_BYTE_BITS);
        number = member.codec == Signed && bits >= range / 2 ?
            static_cast<double>(bits) - static_cast<double>(range) : static_cast<double>(bits);
    }
    fvm_value_number(&out, number);
}


/* EN: Encode a coerced number as the bits of a fixed-width field.
 * RU: Закодировать приведённое число битами поля фиксированной длины. */
uint64_t encode_number(Codec codec, double number)
{
    if (codec == Float)
    {
        const float narrowed = static_cast<float>(number);
        uint32_t bits;
        std::memcpy(&bits, &narrowed, sizeof(bits));
        return bits;
    }
    if (codec == Double)
    {
        uint64_t bits;
        std::memcpy(&bits, &number, sizeof(bits));
        return bits;
    }
    return static_cast<unsigned long>(number);
}
}

/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
ByteArray *byte_array(FVM_Context *context, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == context &&
        value.object->resource_kind == FVM_RESOURCE_AVM2_BYTE_ARRAY ?
        static_cast<ByteArray *>(value.object->resource) : 0;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result read_endian(const FVM_Value &key, FVM_Value &out)
{
    if (core_name(key, "BIG_ENDIAN"))
    {
        return fvm_value_string(&out, BigEndian);
    }
    return core_name(key, "LITTLE_ENDIAN") ? fvm_value_string(&out, LittleEndian) : FVM_NOT_FOUND;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result read_byte_array(const ByteArray &bytes, const FVM_Value &key, FVM_Value &out)
{
    if (core_name(key, "endian"))
    {
        return fvm_value_string(&out, bytes.little ? LittleEndian : BigEndian);
    }
    size_t number;
    if (core_name(key, "length"))
    {
        number = bytes.data.size();
    }
    else if (core_name(key, "position"))
    {
        number = bytes.position;
    }
    else if (core_name(key, "bytesAvailable"))
    {
        number = bytes.available();
    }
    else if (core_name(key, "objectEncoding"))
    {
        number = bytes.encoding;
    }
    else if (index_key(key, number))
    {
        if (number >= bytes.data.size())
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        number = bytes.data[number];
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_number(&out, static_cast<double>(number));
    return FVM_OK;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
bool has_byte_array_member(const ByteArray &bytes, const FVM_Value &key)
{
    FVM_Value value;
    return (read_byte_array(bytes, key, value) == FVM_OK && value.type != FVM_VALUE_UNDEFINED) ||
        find_method(key) != 0;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
size_t byte_array_arity(const FVM_Value &key)
{
    const Member *member = find_method(key);
    return member ? member->arity : FVM_AVM2_NO_METHOD;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::argument_number(const FVM_Value &value, bool integer, double &out)
{
    FVM_Value number = value;
    const FVM_Result status = frame_.coerce_operand(number, integer ? UIntType : NumberType, FVM_AVM2_NO_CLASS);
    if (status == FVM_OK)
    {
        out = number.number;
    }
    return status;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::argument_text(const FVM_Value &value, FVM_Value &out)
{
    out = value;
    if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
    {
        return raise_error(frame_.script_.context, NativeTypeError, "ByteArray argument is null", FVM_AVM2_BYTES_NULL_ARGUMENT);
    }
    return frame_.coerce_operand(out, StringType, FVM_AVM2_NO_CLASS);
}


/* [GC:] EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::construct(bool cast, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count != (cast ? 1U : 0U))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of ByteArray arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (cast)
    {
        out = args[0];
        const FVM_Result status = frame_.coerce_operand(out, ByteArrayType, FVM_AVM2_NO_CLASS);
        return status == FVM_ERROR ? raise_error(context, NativeTypeError, "Cannot cast to ByteArray",
            FVM_AVM2_COERCION_ERROR) : status;
    }
    return new_byte_array(frame_.script_, out);
}


/* [GC:] EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result new_byte_array(Script &script, FVM_Value &out)
{
    FVM_Value klass;
    const FVM_Result status = builtin_class(script.movie, NativeByteArray, klass);
    return status == FVM_OK ? new_byte_array(script.context, byte_array_default_encoding(*klass.object), out) : status;
}


/* [GC:] EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result new_byte_array(FVM_Context *context, unsigned int encoding, FVM_Value &out)
{
    std::auto_ptr<ByteArray> bytes(new ByteArray(encoding));
    FVM_Object *object = 0;
    const FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_AVM2_BYTE_ARRAY;
        object->resource = bytes.release();
        object->release_resource = release_bytes;
        out = fvm_movieclip_storage::object(object);
    }
    return status;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::write(ByteArray &bytes, const FVM_Value &key, const FVM_Value &value)
{
    Script &script = frame_.script_;
    if (core_name(key, "endian"))
    {
        FVM_Value text;
        const FVM_Result status = argument_text(value, text);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!core_name(text, BigEndian) && !core_name(text, LittleEndian))
        {
            return raise_error(script.context, NativeArgumentError, "Invalid ByteArray endian", FVM_AVM2_BYTES_ENDIAN_ERROR);
        }
        bytes.little = core_name(text, LittleEndian);
        return FVM_OK;
    }
    if (core_name(key, "objectEncoding"))
    {
        unsigned int encoding;
        const FVM_Result status = object_encoding(value, encoding);
        if (status == FVM_OK)
        {
            bytes.encoding = encoding;
        }
        return status;
    }
    const bool length = core_name(key, "length");
    const bool position = core_name(key, "position");
    size_t index = 0;
    if (!length && !position && !index_key(key, index))
    {
        const bool known = has_byte_array_member(bytes, key);
        return raise_error(script.context, NativeReferenceError, "Cannot assign ByteArray property",
            known ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
    }
    double number;
    FVM_Result status = argument_number(value, true, number);
    if (status != FVM_OK)
    {
        return status;
    }
    if (position)
    {
        bytes.position = static_cast<size_t>(number);
        return FVM_OK;
    }
    if (index >= byte_array_limit(script) && !length)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t size = length ? static_cast<size_t>(number) : index + 1;
    if (length || size > bytes.data.size())
    {
        status = resize_byte_array(script, bytes.data, size);
        if (status != FVM_OK)
        {
            return status;
        }
        bytes.position = std::min(bytes.position, size);
    }
    if (!length)
    {
        bytes.data[index] = static_cast<unsigned char>(static_cast<unsigned long>(number));
    }
    return FVM_OK;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::method(ByteArray &bytes, const FVM_Value &key,
                                     size_t count, const FVM_Value *args, FVM_Value &out)
{
    const Member *member = find_method(key);
    if (!member)
    {
        return FVM_NOT_FOUND;
    }
    Script &script = frame_.script_;
    const size_t minimum = member->codec == Copy ? 1U : member->arity;
    if (count < minimum || count > member->arity)
    {
        return raise_error(script.context, NativeArgumentError, "Wrong number of ByteArray arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_value_undefined(&out);
    switch (member->codec)
    {
    case Copy:
        return copy(bytes, member->input, count, args);
    case Zlib:
        return byte_array_zlib(script, bytes, member->input);
    case AMF:
        return byte_array_object(script, bytes, member->input ? 0 : args, out, frame_.available_, frame_.depth_ + 1);
    case MultiByte:
        return multibyte(bytes, member->input, args, out);
    case Text:
    case UTF:
    case UTFBytes:
        return member->input ? read_text(bytes, member->codec == Text, member->codec == UTF, args, out) :
            write_text(bytes, member->codec == UTF, args[0]);
    default:
        break;
    }
    const size_t width = member->width;
    if (member->input)
    {
        if (width > bytes.available())
        {
            return raise_error(script.context, NativeEOFError, "End of ByteArray", FVM_AVM2_BYTES_EOF);
        }
        decode_number(*member, read_byte_word(bytes.data.begin() + bytes.position, width, bytes.little), out);
        bytes.position += width;
        return FVM_OK;
    }
    uint64_t bits;
    if (member->codec == Boolean)
    {
        FVM_Value value;
        const FVM_Result status = fvm_exec_to_boolean(script.context, args, &value);
        if (status != FVM_OK)
        {
            return status;
        }
        bits = value.boolean ? 1 : 0;
    }
    else
    {
        double number;
        const FVM_Result status = argument_number(args[0], member->codec == Signed || member->codec == Unsigned, number);
        if (status != FVM_OK)
        {
            return status;
        }
        bits = encode_number(member->codec, number);
    }
    const size_t limit = byte_array_limit(script);
    if (width > limit || bytes.position > limit - width)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t end = bytes.position + width;
    if (end > bytes.data.size())
    {
        const FVM_Result status = resize_byte_array(script, bytes.data, end);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    write_byte_word(bytes.data.begin() + bytes.position, width, bytes.little, bits);
    bytes.position = end;
    return FVM_OK;
}
/* EN/RU: See amf_contracts.hpp. / См. amf_contracts.hpp. */
size_t amf_stream_arity(GlobalNative id, const FVM_Value &key)
{
    const Member *member = find_method(key);
    return member && member->input == (id == NativeObjectInput) && member->codec != Zlib &&
        member->codec != Text ? member->arity : FVM_AVM2_NO_METHOD;
}

FVM_Result call_amf_stream(Activation &frame, FVM_Object &view, GlobalNative id, const FVM_Value &key,
                           size_t count, const FVM_Value *args, FVM_Value &out)
{
    const Member *member = find_method(key);
    if (amf_stream_arity(id, key) == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    AmfStream *stream = static_cast<AmfStream *>(view.resource);
    if (!stream)
    {
        return raise_error(view.owner, NativeIllegalOperationError, "External stream is closed", 2015);
    }
    if (member->codec != AMF)
    {
        return ByteArrayOperation(frame).method(stream->bytes, key, count, args, out);
    }
    if (count != member->arity)
    {
        return raise_error(view.owner, NativeArgumentError, "Wrong number of stream arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_value_undefined(&out);
    return amf_error(view.owner, stream->object(*stream, member->input ? 0 : args, out));
}

}
