/* Copyright (c) 2026 bhgv
 * EN: Handle LZMA-alone ByteArray framing with bounded allocation and atomic publication.
 * RU: Обрабатывать формат LZMA-alone для ByteArray с лимитами и атомарной заменой.
 */
#include "activation.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "domain_memory.hpp"
#include "host_bindings.hpp"
#include "../../external/lzma/decode.h"
#include "../../external/lzma/encode.h"
#include <algorithm>

namespace fvm_avm2
{
namespace
{
const size_t PropertySize = 5; /* LZMA lc/lp/pb and dictionary / Свойства и словарь. */
const size_t HeaderSize = 13; /* Properties and 64-bit output size / Свойства и размер. */


/* EN: Report a native work unit; owner-thread only.
 * RU: Учесть единицу нативной работы; только в потоке владельца. */
FVM_Result progress(void *user)
{
    return static_cast<Script *>(user)->work.step();
}


/* EN: Parse a complete known-length stream into detached output, or leave bytes alone.
 * RU: Декодировать полный поток известной длины в отдельный буфер, не меняя bytes. */
FVM_Result decode_bytes(Script &script, const Bytes &input, Bytes &output, size_t limit)
{
    if (input.size() < HeaderSize + 5)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const uint64_t size = read_byte_word(input.begin() + PropertySize, 8, true);
    if (!size || size == static_cast<uint64_t>(-1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (size > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = resize_amf_bytes(script.work, output, static_cast<size_t>(size), limit);
    if (result == FVM_OK)
    {
        result = fvm_lzma_decode(input.begin(), input.begin() + HeaderSize,
            input.size() - HeaderSize, output.begin(), output.size(), limit - output.capacity());
    }
    return result;
}


/* EN: Encode with an end marker and little-endian known size independent of ByteArray.endian.
 * RU: Кодировать с маркером конца и известным размером little-endian независимо от ByteArray.endian. */
FVM_Result encode_bytes(Script &script, const Bytes &input, Bytes &output, size_t limit)
{
    if (limit <= HeaderSize)
    {
        return FVM_OUT_OF_MEMORY;
    }
    /* EN: Bound output headroom without overflowing size_t.
     * RU: Ограничить запас выходного буфера без переполнения size_t. */
    size_t capacity = std::min(input.size(), limit);
    capacity += std::min(limit - capacity, input.size() / 8U);
    capacity += std::min(limit - capacity, static_cast<size_t>(1024U + HeaderSize));
    FVM_Result result = resize_amf_bytes(script.work, output, capacity, limit);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t produced = capacity - HeaderSize;
    result = fvm_lzma_encode(output.begin(), input.begin(), input.size(),
        output.begin() + HeaderSize, &produced, limit - output.capacity(), progress, &script);
    if (result == FVM_OK)
    {
        write_byte_word(output.begin() + PropertySize, 8, true, input.size());
        output.resize(HeaderSize + produced);
    }
    return result;
}
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result byte_array_lzma(Script &script, ByteArray &bytes, bool decompress)
{
    Bytes snapshot;
    const bool shared = bytes.shared();
    const size_t limit = byte_array_limit(script);
    if (shared)
    {
        const FVM_Result status = snapshot_byte_array(bytes, script.work, limit, snapshot);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const Bytes &input = shared ? snapshot : bytes.data;
    if (input.empty())
    {
        return FVM_OK;
    }
    if (input.capacity() >= limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = charge_byte_array(script, input.size());
    Bytes output;
    if (result == FVM_OK)
    {
        const size_t remaining = limit - input.capacity();
        result = decompress ? decode_bytes(script, input, output, remaining) :
            encode_bytes(script, input, output, remaining);
    }
    if (result == FVM_INVALID_ARGUMENT)
    {
        return raise_error(script.context, NativeIOError, "Invalid ByteArray LZMA stream", FVM_AVM2_BYTES_ZLIB_ERROR);
    }
    if (result == FVM_OK && shared)
    {
        return publish_byte_transform(script, bytes, snapshot, output, decompress);
    }
    if (result == FVM_OK)
    {
        result = check_domain_memory_length(script.context, bytes, output.size());
    }
    if (result == FVM_OK)
    {
        bytes.data.swap(output);
        bytes.position = decompress ? 0 : bytes.data.size();
    }
    return result;
}
}
