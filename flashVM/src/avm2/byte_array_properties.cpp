/* Copyright (c) 2026 bhgv
 * EN: ByteArray properties with scoped native storage access.
 * RU: Свойства ByteArray с ограниченным областью доступом к нативной памяти.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/numeric_constants.h"
#include "../core/string_internal.hpp"
#include "flashvm/execution.h"
#include <algorithm>

namespace fvm_avm2
{
namespace
{
const char BigEndian[] = "bigEndian";        /* AS3 spelling of big-endian order. */
const char LittleEndian[] = "littleEndian";  /* AS3 spelling of little-endian order. */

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
FVM_Result read_byte_array(const ByteArray &bytes, const FVM_Value &key, FVM_Value &out, FVM_Context *context)
{
    if (core_name(key, "endian"))
    {
        return fvm_value_string(&out, bytes.little ? LittleEndian : BigEndian);
    }
    if (byte_array_shareable_member(key))
    {
        if (!byte_array_shareable_admitted(context))
        {
            return FVM_NOT_FOUND;
        }
        fvm_value_boolean(&out, bytes.shared());
        return FVM_OK;
    }
    size_t number;
    ByteArrayReadAccess access(bytes);
    const Bytes &data = access.data();
    if (core_name(key, "length"))
    {
        number = data.size();
    }
    else if (core_name(key, "position"))
    {
        number = bytes.position;
    }
    else if (core_name(key, "bytesAvailable"))
    {
        number = access.available();
    }
    else if (core_name(key, "objectEncoding"))
    {
        number = bytes.encoding;
    }
    else if (index_key(key, number))
    {
        if (number >= data.size())
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        number = data[number];
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_number(&out, static_cast<double>(number));
    return FVM_OK;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
bool has_byte_array_member(const ByteArray &bytes, const FVM_Value &key, FVM_Context *context)
{
    FVM_Value value;
    return (read_byte_array(bytes, key, value, context) == FVM_OK && value.type != FVM_VALUE_UNDEFINED) ||
        byte_array_arity(key, context) != FVM_AVM2_NO_METHOD;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::write(ByteArray &bytes, const FVM_Value &key, const FVM_Value &value)
{
    Script &script = frame_.script_;
    if (byte_array_shareable_member(key))
    {
        if (!byte_array_shareable_admitted(script.context))
        {
            return raise_error(script.context, NativeReferenceError, "ByteArray.shareable requires FP11.5", FVM_AVM2_SEALED_WRITE_ERROR);
        }
        FVM_Value boolean;
        const FVM_Result status = fvm_exec_to_boolean(script.context, &value, &boolean);
        return status == FVM_OK ? bytes.set_shareable(script, boolean.boolean != 0) : status;
    }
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
        const bool known = has_byte_array_member(bytes, key, script.context);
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
    bytes.domain_subscribed(); // Prune owner-local weak subscriptions before lock.
    {
        ByteArrayWriteAccess access(bytes);
        Bytes &data = access.data();
        if (length || size > data.size())
        {
            status = access.resize(script, size);
            if (status == FVM_OK)
            {
                bytes.position = std::min(bytes.position, size);
            }
        }
        if (status == FVM_OK && !length)
        {
            data[index] = static_cast<unsigned char>(static_cast<unsigned long>(number));
        }
    }
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(script.context, NativeRangeError, "Shared domainMemory cannot shrink below its minimum", FVM_AVM2_BYTES_RANGE_ERROR) : status;
}


}
