/* Copyright (c) 2026 bhgv
 * EN: Read and write bounded SharedObject fields without transport or script callbacks.
 * RU: Читать и записывать поля SharedObject без входа в транспорт или сценарий.
 */
#include "remote_shared_wire.hpp"
#include "../../avm2/amf3.hpp"
#include "../../core/execution_work_scope.hpp"
#include "flashvm/avm1_rtmp.h"
#include "flashvm/utf8.h"
#include <cstring>

namespace fvm_remote_shared
{
namespace
{
const unsigned int Wide = 4;          /* Network version, flags and event length. */
const unsigned int Short = 2;         /* Network length for an untyped name. */
const unsigned int Persistent = 2;   /* Server-persistent object flag. */


/* EN: Append width network-order bytes from value.
 * RU: Добавить width байтов value в сетевом порядке. */
void write_integer(fvm_sol::Bytes &out, size_t width, unsigned long value)
{
    while (width)
    {
        --width;
        out.push_back(static_cast<unsigned char>(value >> (width * 8U)));
    }
}


/* EN: Append count borrowed bytes verbatim. / RU: Добавить заимствованные count байтов. */
void copy(fvm_sol::Bytes &out, const void *input, size_t count)
{
    if (count)
    {
        const size_t start = out.size();
        out.resize(start + count);
        std::memcpy(out.begin() + start, input, count);
    }
}
}


/* EN/RU: See remote_shared_wire.hpp. / См. remote_shared_wire.hpp. */
bool integer(Input &input, unsigned int width, unsigned long &out)
{
    if (input.size < width)
    {
        return false;
    }
    out = 0;
    for (unsigned int i = 0; i < width; ++i)
    {
        out = (out << 8U) | input.data[i];
    }
    input.data += width;
    input.size -= width;
    return true;
}


/* EN/RU: See remote_shared_wire.hpp. / См. remote_shared_wire.hpp. */
bool name(Input &input, fvm_detail::string &out)
{
    unsigned long count;
    const char *text;
    if (!integer(input, Short, count) || !count || count > input.size)
    {
        return false;
    }
    text = reinterpret_cast<const char *>(input.data);
    if (std::memchr(text, 0, count) || fvm_utf8_validate(text, count, 0) != FVM_UTF8_OK)
    {
        return false;
    }
    out = fvm_detail::string(text, count);
    input.data += count;
    input.size -= count;
    return true;
}


/* EN/RU: See remote_shared_wire.hpp. / См. remote_shared_wire.hpp. */
void header(fvm_sol::Bytes &out, const fvm_detail::string &key, unsigned long version, bool persistent)
{
    write_integer(out, Short, key.size());
    copy(out, key.data(), key.size());
    write_integer(out, Wide, version);
    write_integer(out, Wide, persistent ? Persistent : 0U);
    write_integer(out, Wide, 0);
}


/* EN/RU: See remote_shared_wire.hpp. / См. remote_shared_wire.hpp. */
FVM_Result append(fvm_sol::Bytes &out, Event kind, const fvm_detail::string *key, const fvm_sol::Bytes &values)
{
    const size_t key_bytes = key ? Short + key->size() : 0;
    const size_t size = key_bytes + values.size();
    if (out.size() + 1U + Wide + size > FVM_AVM1_RTMP_MAX_COMMAND)
    {
        return FVM_UNSUPPORTED;
    }
    out.push_back(static_cast<unsigned char>(kind));
    write_integer(out, Wide, size);
    if (key)
    {
        write_integer(out, Short, key->size());
        copy(out, key->data(), key->size());
    }
    copy(out, values.begin(), values.size());
    return FVM_OK;
}


/* [GC:] EN/RU: See remote_shared_wire.hpp. / См. remote_shared_wire.hpp. */
FVM_Result encode(FVM_Context *context, unsigned int encoding, size_t count, const FVM_Value *values,
                  fvm_sol::Bytes &out)
{
    if (encoding == FVM_AMF_ENCODING_0)
    {
        fvm_sol::Bytes packet;
        const FVM_Result result = fvm_sol::write_arguments(context, static_cast<unsigned int>(count), values,
            FVM_AVM1_RTMP_MAX_COMMAND, packet);
        if (result == FVM_OK)
        {
            copy(out, packet.begin() + Short, packet.size() - Short);
        }
        return result;
    }
    for (size_t i = 0; i < count; ++i)
    {
        if (out.size() >= FVM_AVM1_RTMP_MAX_COMMAND - 1U)
        {
            return FVM_UNSUPPORTED;
        }
        fvm_avm2::Bytes value;
        const FVM_Result result = fvm_avm2::write_amf3_transport(context, values[i],
            FVM_AVM1_RTMP_MAX_COMMAND - out.size() - 1U, value);
        if (result != FVM_OK)
        {
            return result;
        }
        out.push_back(fvm_sol::AVMPLUS);
        copy(out, value.begin(), value.size());
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See remote_shared_wire.hpp. / См. remote_shared_wire.hpp. */
FVM_Result decode(FVM_Context *context, Input &input, FVM_Value &out)
{
    if (!input.size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t used = 0;
    FVM_ExecutionWorkScope work(context);
    const FVM_Result result = fvm_sol::read_value(context, 0, input.data, input.size, &out, &used, &work);
    if (result == FVM_OK)
    {
        input.data += used;
        input.size -= used;
    }
    return result;
}
}
