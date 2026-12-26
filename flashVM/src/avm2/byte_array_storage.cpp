/* Copyright (c) 2026 bhgv
 * EN: Provide bounded storage and byte-order primitives for AVM2 binary codecs.
 * RU: Предоставить ограниченное хранилище и операции с порядком байтов для кодеков AVM2.
 */
#include "activation.hpp"
#include "byte_array.hpp"
#include "byte_array_ids.h"
#include "domain_memory.hpp"
#include "../core/numeric_constants.h"
#include "flashvm/swf.h"
#include <algorithm>

namespace fvm_avm2
{


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
uint64_t read_byte_word(const unsigned char *data, size_t width, bool little)
{
    uint64_t bits = 0;
    for (size_t i = 0; i < width; ++i)
    {
        bits = (bits << FVM_AVM2_BYTE_BITS) | data[little ? width - 1 - i : i];
    }
    return bits;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
void write_byte_word(unsigned char *data, size_t width, bool little, uint64_t bits)
{
    for (size_t i = 0; i < width; ++i)
    {
        data[little ? i : width - 1 - i] = static_cast<unsigned char>(bits);
        bits >>= FVM_AVM2_BYTE_BITS;
    }
}

/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
size_t byte_array_limit(FVM_Context *context)
{
    const unsigned long configured = context->runtime->config.memory_limit_bytes;
    return std::min(configured ? configured : static_cast<unsigned long>(FVM_SWF_DEFAULT_LIMIT), FVM_UINT32_MASK);
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
size_t byte_array_limit(Script &script)
{
    return byte_array_limit(script.context);
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result charge_byte_array(FVM_ExecutionWorkScope &work, size_t size)
{
    while (size)
    {
        const FVM_Result status = work.step();
        if (status != FVM_OK)
        {
            return status;
        }
        size -= std::min(size, static_cast<size_t>(FVM_AVM2_BYTE_WORK_CHUNK));
    }
    return FVM_OK;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result charge_byte_array(Script &script, size_t size)
{
    return charge_byte_array(script.work, size);
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result resize_byte_array(Script &script, Bytes &data, size_t size)
{
    return resize_amf_bytes(script.work, data, size, byte_array_limit(script));
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result resize_byte_array(Script &script, ByteArray &bytes, size_t size)
{
    const FVM_Result status = check_domain_memory_length(script.context, bytes, size);
    return status == FVM_OK ? resize_byte_array(script, bytes.data, size) : status;
}


/* EN/RU: See byte_array.hpp. / См. byte_array.hpp. */
FVM_Result resize_amf_bytes(FVM_ExecutionWorkScope &work, Bytes &data, size_t size, size_t limit)
{
    if (size > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t prior = data.size();
    const FVM_Result status = charge_byte_array(work, size > data.capacity() ? size :
        (size > prior ? size - prior : prior - size));
    if (status == FVM_OK)
    {
        if (size > data.capacity())
        {
            const size_t capacity = data.capacity();
            const size_t growth = std::min(limit - capacity, std::max(capacity / 2, static_cast<size_t>(32)));
            data.reserve(std::max(size, capacity + growth));
        }
        data.resize(size);
    }
    return status;
}
}
