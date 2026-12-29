/* Copyright (c) 2026 bhgv
 * [GC:] EN: AIR 51 ByteArray binary text methods using the shared C codec.
 * RU: Текстовые представления ByteArray AIR 51 через общий кодек C.
 */
#include "activation.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "abc_ids.h"
#include "byte_array_ids.h"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "../core/string_internal.hpp"
#include "../swf/air_profile.hpp"
#include "flashvm/binary_text.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Snapshot shared bytes under their guard. Publish a counted VM string
 * after releasing the guard. The encoding always starts at byte zero.
 * RU: Снять снимок общих байтов под защитой. После освобождения создать строку VM.
 * Кодирование всегда начинается с нулевого байта. */
FVM_Result encode(Script &script, ByteArray &bytes, FVM_BinaryTextFormat format, FVM_Value &out)
{
    const size_t limit = byte_array_limit(script);
    Bytes snapshot;
    size_t size = 0;
    FVM_Result status;
    {
        ByteArrayReadAccess access(bytes);
        const Bytes &data = access.data();
        status = fvm_binary_text_encode(format, data.begin(), data.size(), 0, 0, &size);
        if (status != FVM_OK || size > limit)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (bytes.shared() && !data.empty())
        {
            status = snapshot_byte_range(access, script.work, 0, data.size(), limit, snapshot);
        }
    }
    if (status != FVM_OK)
    {
        return status;
    }
    const Bytes &input = bytes.shared() ? snapshot : bytes.data;
    Bytes result;
    status = resize_amf_bytes(script.work, result, size, limit);
    if (status != FVM_OK)
    {
        return status;
    }
    char *text = size ? reinterpret_cast<char *>(result.begin()) : 0;
    status = fvm_binary_text_encode(format, input.begin(), input.size(), text, size, &size);
    if (status != FVM_OK)
    {
        return status;
    }
    return fvm_native_result(script.context, fvm_value_string_bytes(&out, text ? text : "", size), &out);
}


/* [GC:] EN: Validate before allocating or touching the destination. The source
 * is counted, so embedded zeroes cannot terminate validation early.
 * RU: Проверить до выделения и изменения получателя. Встроенный ноль не завершает
 * проверку, поскольку передаётся явная длина строки. */
FVM_Result decode(Script &script, FVM_BinaryTextFormat format, const FVM_Value &text, Bytes &decoded)
{
    const size_t length = fvm_string_size(text);
    FVM_Result status = charge_byte_array(script, length);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t size = 0;
    status = fvm_binary_text_decode(format, text.string, length, 0, 0, &size);
    if (status != FVM_OK)
    {
        return raise_error(script.context, NativeArgumentError, "Invalid binary text", FVM_AVM2_BYTES_RANGE_ERROR);
    }
    status = resize_amf_bytes(script.work, decoded, size, byte_array_limit(script));
    return status == FVM_OK ? fvm_binary_text_decode(format, text.string, length, decoded.begin(), size, &size) : status;
}


/* EN: One checked growth, followed by a non-failing overwrite. Keep any suffix.
 * RU: Одно проверенное расширение, затем запись без отказа. Сохранить хвост. */
FVM_Result store(Script &script, ByteArray &bytes, const Bytes &decoded, FVM_Value &out)
{
    const size_t limit = byte_array_limit(script);
    if (!decoded.empty())
    {
        if (decoded.size() > limit || bytes.position > limit - decoded.size())
        {
            return FVM_OUT_OF_MEMORY;
        }
        const size_t end = bytes.position + decoded.size();
        ByteArrayWriteAccess access(bytes);
        Bytes &data = access.data();
        if (end > data.size())
        {
            const FVM_Result result = access.resize(script, end);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        std::memcpy(data.begin() + bytes.position, decoded.begin(), decoded.size());
        bytes.position = end;
    }
    fvm_value_number(&out, static_cast<double>(decoded.size()));
    return FVM_OK;
}
}


/* EN/RU: See byte_array.hpp / См. byte_array.hpp. */
bool binary_text_member(const FVM_Value &key, bool factory)
{
    return factory ? core_name(key, "createFromBase64") || core_name(key, "createFromHexString") :
        core_name(key, "writeBase64") || core_name(key, "writeHexString") ||
        core_name(key, "toBase64") || core_name(key, "toHexString");
}


/* EN/RU: See byte_array.hpp / См. byte_array.hpp. */
size_t binary_text_arity(FVM_Context *context, const FVM_Value &key, bool factory)
{
    const FVM_AVM2Movie *caller = context ? fvm_avm2_domain_plan(context->avm2_calling_movie) : 0;
    if (!caller || caller->swf_version != fvm_air::Air51Header || !binary_text_member(key, factory))
    {
        return FVM_AVM2_NO_METHOD;
    }
    return core_name(key, "toBase64") || core_name(key, "toHexString") ? 0U : 1U;
}


/* [GC:] EN/RU: See byte_array.hpp / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::binary_text(ByteArray *bytes, const FVM_Value &key, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    const size_t arity = binary_text_arity(script.context, key, !bytes);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return raise_error(script.context, NativeReferenceError, "Binary text requires AIR 51", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (count != arity)
    {
        return raise_error(script.context, NativeArgumentError, "Wrong number of ByteArray arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const FVM_BinaryTextFormat format = core_name(key, "createFromBase64") ||
        core_name(key, "writeBase64") || core_name(key, "toBase64") ? FVM_BINARY_TEXT_BASE64 : FVM_BINARY_TEXT_HEX;
    if (!arity)
    {
        return encode(script, *bytes, format, out);
    }
    FVM_Value text;
    FVM_Result result = argument_text(args[0], text);
    if (result != FVM_OK)
    {
        return result;
    }
    Bytes decoded;
    result = decode(script, format, text, decoded);
    if (result != FVM_OK)
    {
        return result;
    }
    if (bytes)
    {
        return store(script, *bytes, decoded, out);
    }
    result = new_byte_array(script, out);
    if (result == FVM_OK)
    {
        ByteArray *fresh = byte_array(script.context, out);
        fresh->data.swap(decoded);
        fresh->position = fresh->data.size();
    }
    return result;
}
}
