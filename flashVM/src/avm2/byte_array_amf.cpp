/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind ByteArray serialization to the AVM2 AMF3 and shared AMF0 codecs.
 * RU: Связать сериализацию ByteArray с AMF3 AVM2 и общим кодеком AMF0.
 */
#include "activation.hpp"
#include "amf3.hpp"
#include "amf_contracts.hpp"
#include "byte_array_ids.h"
#include "byte_array_shared.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "loader.hpp"
#include "../standard/shared/sol.hpp"
#include <algorithm>
#include <cstring>

namespace fvm_avm2
{


/* EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result read_object_encoding_constant(const FVM_Value &key, FVM_Value &out)
{
    if (core_name(key, "AMF0"))
    {
        fvm_value_number(&out, FVM_AMF_ENCODING_0);
        return FVM_OK;
    }
    if (core_name(key, "AMF3") || core_name(key, "DEFAULT"))
    {
        fvm_value_number(&out, FVM_AMF_ENCODING_3);
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See amf3.hpp. / См. amf3.hpp. */
unsigned int byte_array_default_encoding(const FVM_Object &klass)
{
    return klass.resource_result_valid ? static_cast<unsigned int>(klass.resource_result.number) : FVM_AMF_ENCODING_3;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::object_encoding(const FVM_Value &value, unsigned int &encoding)
{
    double number;
    const FVM_Result status = argument_number(value, true, number);
    if (status != FVM_OK)
    {
        return status;
    }
    if (number != FVM_AMF_ENCODING_0 && number != FVM_AMF_ENCODING_3)
    {
        return raise_error(frame_.script_.context, NativeArgumentError, "Invalid AMF objectEncoding", FVM_AVM2_AMF_ENCODING_ERROR);
    }
    encoding = static_cast<unsigned int>(number);
    return FVM_OK;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::write_default_encoding(FVM_Object &klass, const FVM_Value &value)
{
    unsigned int encoding;
    const FVM_Result status = object_encoding(value, encoding);
    if (status == FVM_OK)
    {
        fvm_value_number(&klass.resource_result, encoding);
        klass.resource_result_valid = true;
    }
    return status;
}


/* EN: Translate a codec failure into the corresponding AS3 exception.
 * RU: Преобразовать статус кодека в соответствующее исключение AS3. */
FVM_Result amf_error(FVM_Context *context, FVM_Result status)
{
    if (context->exception_pending)
    {
        return status;
    }
    if (status == FVM_NOT_FOUND)
    {
        return raise_error(context, NativeEOFError, "Incomplete AMF value", FVM_AVM2_BYTES_EOF);
    }
    if (status == FVM_INVALID_ARGUMENT || status == FVM_UNSUPPORTED)
    {
        return raise_error(context, NativeArgumentError, "Invalid or unsupported AMF value", FVM_AVM2_AMF_FORMAT_ERROR);
    }
    return status;
}


namespace
{
/* [GC:] EN: Read from bytes without changing its cursor on invalid input.
 * RU: Прочитать из bytes без изменения курсора при некорректном вводе. */
FVM_Result read_object(Script &script, ByteArray &bytes, FVM_Value &out, size_t limit, unsigned int depth)
{
    const size_t start = bytes.position;
    const bool shared = bytes.shared();
    Bytes snapshot;
    const unsigned char *data = 0;
    size_t available;
    const bool amf0 = bytes.encoding == FVM_AMF_ENCODING_0;
    FVM_Result status = FVM_OK;
    size_t size;
    {
        ByteArrayReadAccess access(bytes);
        available = access.available();
        if (!available)
        {
            return FVM_NOT_FOUND;
        }
        size = amf0 ? std::min(available, std::min(limit, static_cast<size_t>(FVM_SOL_MAX_BYTES))) : available;
        if (!size)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (shared)
        {
            status = snapshot_byte_range(access, script.work, start, size, byte_array_limit(script), snapshot);
            data = snapshot.begin();
        }
        else
        {
            data = access.data().begin() + start;
        }
    }
    if (status != FVM_OK)
    {
        return status;
    }
    size_t used = 0;
    if (amf0)
    {
        status = fvm_sol::read_value(script.context, 0, data, size, &out, &used, &script.work);
        if (status == FVM_NOT_FOUND && size < available)
        {
            status = FVM_OUT_OF_MEMORY;
        }
    }
    else
    {
        FVM_Value klass;
        status = builtin_class(script.movie, NativeByteArray, klass);
        if (status == FVM_OK)
        {
            status = read_amf3(script, data, size, byte_array_default_encoding(*klass.object), limit, depth, out, used);
        }
    }
    if (status == FVM_OK)
    {
        const size_t readable = shared ? size : bytes.available();
        if (bytes.position != start || used > readable)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bytes.position = start + used;
    }
    return status;
}


/* [GC:] EN: Stage an AMF encoding so the input can refer to the destination buffer.
 * RU: Подготовить AMF во временном буфере, чтобы вход мог ссылаться на назначение. */
FVM_Result write_object(Script &script, ByteArray &bytes, const FVM_Value &input, size_t limit, unsigned int depth)
{
    const size_t capacity = byte_array_limit(script);
    const size_t start = bytes.position;
    if (start >= capacity)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t writable = std::min(capacity - start, limit);
    Bytes encoded;
    FVM_Result status = bytes.encoding == FVM_AMF_ENCODING_0 ?
        fvm_sol::write_remoting(script.context, 1, &input,
            std::min(writable, static_cast<size_t>(FVM_SOL_MAX_BYTES)), false, encoded, &script.work) :
        write_amf3(script, input, limit, writable, depth, encoded);
    if (status != FVM_OK)
    {
        return status;
    }
    if (bytes.position != start || encoded.size() > writable)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t end = start + encoded.size();
    {
        ByteArrayWriteAccess access(bytes);
        Bytes &data = access.data();
        if (end > data.size())
        {
            status = access.resize(script, end);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        if (!encoded.empty())
        {
            std::memcpy(data.begin() + start, encoded.begin(), encoded.size());
        }
        bytes.position = end;
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See amf3.hpp. / См. amf3.hpp. */
FVM_Result byte_array_object(Script &script, ByteArray &bytes, const FVM_Value *input, FVM_Value &out, size_t limit, unsigned int depth)
{
    return amf_error(script.context, input ? write_object(script, bytes, *input, limit, depth) : read_object(script, bytes, out, limit, depth));
}
}
