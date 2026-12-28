/* Copyright (c) 2026 bhgv
 * EN: Versioned ByteArray compression dispatch and immutable algorithm selectors.
 * RU: Версионный вызов сжатия ByteArray и неизменяемые константы алгоритмов.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "byte_array.hpp"
#include "byte_array_ids.h"
#include "caller_api_level.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"

namespace fvm_avm2
{


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
bool byte_array_compression_member(const FVM_Value &key)
{
    return core_name(key, "compress") || core_name(key, "uncompress") ||
        core_name(key, "deflate") || core_name(key, "inflate");
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
size_t byte_array_compression_arity(FVM_Context *context, const FVM_Value &key)
{
    if (!context)
    {
        return FVM_AVM2_NO_METHOD;
    }
    const FVM_AVM2ApiProfile level = caller_api_level(context);
    if (core_name(key, "compress") || core_name(key, "uncompress"))
    {
        return level >= FVM_AVM2_API_FP11_4 ? 1U : 0U;
    }
    if (level >= FVM_AVM2_API_FP10_0 && (core_name(key, "deflate") || core_name(key, "inflate")))
    {
        return 0U;
    }
    return FVM_AVM2_NO_METHOD;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result read_compression_constant(const FVM_Value &key, FVM_Value &out, FVM_AVM2ApiProfile level)
{
    if (level < FVM_AVM2_API_FP10_0)
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(key, "ZLIB"))
    {
        return fvm_value_string(&out, "zlib");
    }
    if (core_name(key, "DEFLATE"))
    {
        return fvm_value_string(&out, "deflate");
    }
    if (level >= FVM_AVM2_API_FP11_4 && core_name(key, "LZMA"))
    {
        return fvm_value_string(&out, "lzma");
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result ByteArrayOperation::compression(ByteArray &bytes, const FVM_Value &key,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    Script &script = frame_.script_;
    const size_t maximum = byte_array_compression_arity(script.context, key);
    if (maximum == FVM_AVM2_NO_METHOD)
    {
        return raise_error(script.context, NativeReferenceError, "ByteArray compression member requires FP10",
            FVM_AVM2_SEALED_READ_ERROR);
    }
    if (count > maximum)
    {
        return raise_error(script.context, NativeArgumentError, "Wrong number of ByteArray arguments",
            FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const bool decode = core_name(key, "uncompress") || core_name(key, "inflate");
    const bool raw_member = core_name(key, "inflate") || core_name(key, "deflate");
    fvm_value_undefined(&out);
    if (!count)
    {
        return byte_array_zlib(script, bytes, decode, raw_member);
    }
    FVM_Value algorithm;
    const FVM_Result status = argument_text(args[0], algorithm);
    if (status != FVM_OK)
    {
        return status;
    }
    if (core_name(algorithm, "zlib") || core_name(algorithm, "deflate"))
    {
        return byte_array_zlib(script, bytes, decode, core_name(algorithm, "deflate"));
    }
    if (core_name(algorithm, "lzma"))
    {
        return byte_array_lzma(script, bytes, decode);
    }
    return raise_error(script.context, NativeArgumentError, "Invalid ByteArray compression algorithm",
        FVM_AVM2_BYTES_ALGORITHM_ERROR);
}
}
