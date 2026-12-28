/* Copyright (c) 2026 bhgv
 * [GC:] EN: Preserve binary bytes and cursor settings without sharing the buffer.
 * RU: Сохранять двоичные байты и настройки курсора без общего буфера.
 */
#include "byte_array_snapshot.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "amf3_ids.h"
#include "../core/numeric_constants.h"
#include "../core/runtime.hpp"
#include "flashvm/swf.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
const size_t CursorBytes = 4U;        /* Big-endian unsigned position. */
const size_t EndianOffset = 4U;       /* Offset of the little-endian flag. */
const size_t EncodingOffset = 5U;     /* Offset of the object encoding byte. */
const size_t SnapshotHeader = 6U;     /* First byte of the actual buffer. */


/* EN: Validate an object encoding value used by the ByteArray runtime.
 * RU: Проверить кодировку объектов, используемую ByteArray. */
bool valid_encoding(unsigned int encoding)
{
    return encoding == FVM_AMF_ENCODING_0 || encoding == FVM_AMF_ENCODING_3;
}
}


/* EN/RU: See byte_array_snapshot.hpp. / См. byte_array_snapshot.hpp. */
size_t byte_array_snapshot_size(const FVM_Object &object)
{
    const ByteArray *bytes = static_cast<const ByteArray *>(object.resource);
    if (!bytes)
    {
        return 0;
    }
    ByteArrayReadAccess access(*bytes);
    return SnapshotHeader + access.data().size();
}


/* EN/RU: See byte_array_snapshot.hpp. / См. byte_array_snapshot.hpp. */
FVM_Result byte_array_snapshot(const FVM_Object &object, size_t limit, fvm_detail::string &output)
{
    const ByteArray *bytes = static_cast<const ByteArray *>(object.resource);
    if (!bytes || bytes->position > FVM_UINT32_MASK || !valid_encoding(bytes->encoding))
    {
        return FVM_INVALID_ARGUMENT;
    }
    ByteArrayReadAccess access(*bytes);
    const Bytes &source = access.data();
    if (limit < SnapshotHeader || source.size() > limit - SnapshotHeader)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Bytes data(SnapshotHeader + source.size());
    write_byte_word(data.begin(), CursorBytes, false, bytes->position);
    data[EndianOffset] = bytes->little ? 1U : 0U;
    data[EncodingOffset] = static_cast<unsigned char>(bytes->encoding);
    if (!source.empty())
    {
        std::memcpy(data.begin() + SnapshotHeader, source.begin(), source.size());
    }
    fvm_detail::string copy(reinterpret_cast<const char *>(data.begin()), data.size());
    output.swap(copy);
    return FVM_OK;
}


/* EN/RU: See byte_array_snapshot.hpp. / См. byte_array_snapshot.hpp. */
bool byte_array_snapshot_valid(const fvm_detail::string &input)
{
    return input.size() >= SnapshotHeader && input.size() - SnapshotHeader <= FVM_UINT32_MASK &&
        (input[EndianOffset] == 0 || input[EndianOffset] == 1) &&
        valid_encoding(static_cast<unsigned char>(input[EncodingOffset]));
}


/* [GC:] EN/RU: See byte_array_snapshot.hpp. / См. byte_array_snapshot.hpp. */
FVM_Result restore_byte_array(FVM_Context *context, const fvm_detail::string &input, FVM_Object *&object)
{
    const size_t limit = context->runtime->config.memory_limit_bytes ?
        context->runtime->config.memory_limit_bytes : FVM_SWF_DEFAULT_LIMIT;
    if (!byte_array_snapshot_valid(input))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (input.size() - SnapshotHeader > limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const unsigned char *data = reinterpret_cast<const unsigned char *>(input.data());
    FVM_Value value;
    const FVM_Result result = new_byte_array(context, data[EncodingOffset], value);
    if (result == FVM_OK)
    {
        ByteArray *bytes = byte_array(context, value);
        bytes->position = static_cast<size_t>(read_byte_word(data, CursorBytes, false));
        bytes->little = data[EndianOffset] != 0;
        bytes->data.assign(data + SnapshotHeader, data + input.size());
        object = value.object;
    }
    return result;
}
}
