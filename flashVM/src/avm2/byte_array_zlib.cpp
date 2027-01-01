/* Copyright (c) 2026 bhgv
 * EN: Run Flash Player 9 ByteArray zlib operations with bounded input and output.
 * RU: Выполнять операции zlib для ByteArray Flash Player 9 с ограничением входа и выхода.
 */
#include "activation.hpp"
#include "byte_array_codec.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "domain_memory.hpp"
#include "host_bindings.hpp"
#include "zlib.h"
#include <algorithm>
#include <cstring>

namespace fvm_avm2
{
namespace
{
class ZlibStream
{
  public:
    z_stream stream; /* Encoder or decoder state. */
    const bool raw; /* Raw RFC 1951 instead of RFC 1950. */
    const bool decompress; /* Select inflate or deflate. */
    const int initialized; /* zlib initialization result. */

    /* EN: Initialize for a single zlib stream. / RU: Инициализировать один поток zlib. */
    explicit ZlibStream(bool decode, bool raw_stream) : stream(), raw(raw_stream), decompress(decode),
        initialized(decode ? inflateInit2(&stream, raw ? -MAX_WBITS : MAX_WBITS) :
            deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED,
                raw ? -MAX_WBITS : MAX_WBITS, 8, Z_DEFAULT_STRATEGY)) {}

    /* EN: Release zlib allocations even on work or allocation failure.
     * RU: Освободить память zlib в том числе при превышении бюджета и сбое выделения. */
    ~ZlibStream()
    {
        if (initialized == Z_OK)
        {
            if (decompress)
            {
                inflateEnd(&stream);
            }
            else
            {
                deflateEnd(&stream);
            }
        }
    }

  private:
    ZlibStream(const ZlibStream &); /* One owner for zlib state. */
    ZlibStream &operator=(const ZlibStream &); /* One owner for zlib state. */
};


}


/* EN/RU: Contract/Договор — byte_array_codec.hpp. */
FVM_Result transform_zlib(FVM_ExecutionWorkScope &budget, Bytes &input, Bytes &output,
    size_t limit, bool decompress, bool raw)
{
    ZlibStream codec(decompress, raw);
    z_stream &stream = codec.stream;
    size_t next = 0;
    int result = codec.initialized;
    while (result == Z_OK)
    {
        const FVM_Result work = budget.step();
        if (work != FVM_OK)
        {
            return work;
        }
        if (!stream.avail_in && next < input.size())
        {
            const size_t amount = std::min(input.size() - next, static_cast<size_t>(FVM_AVM2_BYTE_WORK_CHUNK));
            stream.next_in = input.begin() + next;
            stream.avail_in = static_cast<uInt>(amount);
            next += amount;
        }
        unsigned char block[FVM_AVM2_BYTE_WORK_CHUNK];
        stream.next_out = block;
        stream.avail_out = sizeof(block);
        result = codec.decompress ? inflate(&stream, Z_NO_FLUSH) :
            deflate(&stream, next == input.size() ? Z_FINISH : Z_NO_FLUSH);
        const size_t size = sizeof(block) - stream.avail_out;
        if (size)
        {
            const size_t prior = output.size();
            if (size > limit - prior)
            {
                return FVM_OUT_OF_MEMORY;
            }
            const FVM_Result resized = resize_amf_bytes(budget, output, prior + size, limit);
            if (resized != FVM_OK)
            {
                return resized;
            }
            std::memcpy(output.begin() + prior, block, size);
        }
    }
    if (result == Z_STREAM_END && (!codec.raw || !codec.decompress ||
        (!stream.avail_in && next == input.size())))
    {
        return FVM_OK;
    }
    return result == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result byte_array_zlib(Script &script, ByteArray &bytes, bool decompress, bool raw)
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
    Bytes &input = shared ? snapshot : bytes.data;
    if (input.empty())
    {
        return FVM_OK;
    }
    if (shared && input.capacity() >= limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Bytes output;
    FVM_Result status = transform_zlib(script.work,input,output,
        shared ? limit - input.capacity() : limit,decompress,raw);
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(script.context, NativeIOError, "Invalid ByteArray compressed stream", FVM_AVM2_BYTES_ZLIB_ERROR);
    }
    if (status == FVM_OK && shared)
    {
        return publish_byte_transform(script, bytes, snapshot, output, decompress);
    }
    if (status == FVM_OK)
    {
        status = check_domain_memory_length(script.context, bytes, output.size());
    }
    if (status == FVM_OK)
    {
        bytes.data.swap(output);
        bytes.position = decompress ? 0 : bytes.data.size();
    }
    return status;
}
}
