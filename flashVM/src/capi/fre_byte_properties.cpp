/* Copyright (c) 2026 bhgv
 * EN: Read and resize complete, local ByteArray storage through trusted
 * native operations. Never execute guest getters, setters or conversions.
 * RU: Читать и менять размер полного локального ByteArray встроенными
 * операциями. Не выполнять геттеры, сеттеры или преобразования гостя.
 */
#include "fre_byte_properties.hpp"
#include "fre_collections.hpp"
#include "../avm2/amf3_ids.h"
#include "../avm2/byte_array_shared.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/numeric_constants.h"
#include <algorithm>
#include <cmath>

namespace
{
/* EN: Require an exact uint Number; do not coerce other FRE handles.
 * RU: Требовать точное Number uint без преобразования других токенов. */
bool uint_number(const FVM_Value &value)
{
    return value.type == FVM_VALUE_NUMBER && value.number >= 0 &&
        value.number <= FVM_UINT32_MAX_NUMBER && std::floor(value.number) == value.number;
}


/* EN: Compare counted strings, including possible embedded NUL.
 * RU: Сравнить строки с длиной, включая возможный встроенный NUL. */
bool text(const FVM_Value &value, const char *expected)
{
    return value.type == FVM_VALUE_STRING && value.string_size == std::strlen(expected) &&
        !std::memcmp(value.string, expected, value.string_size);
}
}

namespace fvm_fre
{
/* EN/RU: Contract/Договор — fre_byte_properties.hpp. */
FREResult byte_property(const fvm_avm2::ByteArray &bytes, const char *name, bool write)
{
    if (bytes.shared() || bytes.read_end != static_cast<size_t>(-1))
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!std::strcmp(name, "bytesAvailable"))
    {
        return write ? FRE_READ_ONLY : FRE_OK;
    }
    return !std::strcmp(name, "length") || !std::strcmp(name, "position") ||
        !std::strcmp(name, "objectEncoding") || !std::strcmp(name, "endian") ? FRE_OK : FRE_NO_SUCH_NAME;
}


/* [GC:] EN/RU: Contract/Договор — fre_byte_properties.hpp. */
FREResult read_byte_property(Frame &frame, fvm_avm2::ByteArray &bytes, const char *name, FREObject *out)
{
    FVM_Value key, result;
    FVM_Result status = fvm_value_string(&key, name);
    if (status == FVM_OK)
    {
        status = fvm_avm2::read_byte_array(bytes, key, result, frame.owner);
    }
    return status == FVM_OK ? frame.store(result, out) : fvm_fre_collections::result(status);
}


/* EN/RU: Contract/Договор — fre_byte_properties.hpp. */
FREResult write_byte_property(Frame &frame, fvm_avm2::ByteArray &bytes, const char *name, const FVM_Value &value)
{
    const bool endian = !std::strcmp(name, "endian");
    if (endian ? (!text(value, "bigEndian") && !text(value, "littleEndian")) : !uint_number(value))
    {
        return FRE_TYPE_MISMATCH;
    }
    if (!std::strcmp(name, "objectEncoding") && value.number != FVM_AMF_ENCODING_0 &&
        value.number != FVM_AMF_ENCODING_3)
    {
        return FRE_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (endian)
    {
        bytes.little = text(value, "littleEndian");
    }
    else if (!std::strcmp(name, "objectEncoding"))
    {
        bytes.encoding = static_cast<unsigned int>(value.number);
    }
    else if (!std::strcmp(name, "position"))
    {
        bytes.position = static_cast<size_t>(value.number);
    }
    else
    {
        const size_t size = static_cast<size_t>(value.number);
        const size_t prior = bytes.data.size();
        const size_t growth = size > prior ? size-prior : 0;
        if (growth > frame.available)
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        /* EN: Refuse domainMemory resize rather than raise a guest error.
         * RU: Отклонить изменение domainMemory без исключения гостя. */
        if (bytes.domain_subscribed())
        {
            return FRE_ILLEGAL_STATE;
        }
        fvm_avm2::ByteArrayWriteAccess access(bytes);
        const FVM_Result status = access.resize(frame.owner, work, size);
        if (status != FVM_OK)
        {
            return fvm_fre_collections::result(status);
        }
        bytes.position = std::min(bytes.position, size);
        frame.available -= growth;
    }
    return FRE_OK;
}
}
