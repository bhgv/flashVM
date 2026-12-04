/* Copyright (c) 2026 bhgv
 * EN: Encode and validate AMF0 HTTP envelopes independently of delivery callbacks.
 * RU: Кодирование и проверка HTTP-конвертов AMF0 независимо от вызовов скрипта.
 */
#include "amf_packet.hpp"
#include <cstdio>
#include <cstring>

#define FVM_AMF_PACKET_VERSION 0U            /* Legacy remoting envelope version. */
#define FVM_AMF_PACKET_UNKNOWN 0xffffffffUL  /* Record length determined by parsing its value. */
#define FVM_AMF_PACKET_URI_BUFFER 12U        /* Slash, ten decimal digits and terminator. */
#define FVM_AMF_PACKET_SHORT_BYTES 2U        /* Network-order width of short integers and text sizes. */
#define FVM_AMF_PACKET_LENGTH_BYTES 4U       /* Network-order width of a record's body size. */
#define FVM_AMF_PACKET_FLAG_BYTES 1U         /* Network-order width of a header flag. */

namespace fvm_amf
{
namespace
{
using fvm_sol::Bytes;
using fvm_sol::require;


/* EN: Add count bytes to output under the packet size bound.
 * RU: Добавить count байтов в output в пределах размера пакета. */
void append(Bytes &out, const void *input, size_t count)
{
    require(count <= FVM_AMF_PACKET_MAX_BYTES - out.size(), FVM_UNSUPPORTED);
    const unsigned char *bytes = static_cast<const unsigned char *>(input);
    for (size_t i = 0; i < count; ++i)
    {
        out.push_back(bytes[i]);
    }
}


/* EN: Append value as a width-byte network integer to out.
 * RU: Записать value в out как сетевое целое длиной width. */
void integer(Bytes &out, unsigned long value, unsigned int width)
{
    unsigned char bytes[FVM_AMF_PACKET_LENGTH_BYTES];
    for (unsigned int i = 0; i < width; ++i)
    {
        bytes[width - i - 1] = static_cast<unsigned char>(value >> (i * 8));
    }
    append(out, bytes, width);
}


/* EN: Encode a short counted wire name to out.
 * RU: Записать короткое имя с длиной в out. */
void text(Bytes &out, const char *name, size_t size)
{
    require(size <= FVM_AMF_PACKET_MAX_NAME, FVM_UNSUPPORTED);
    integer(out, size, FVM_AMF_PACKET_SHORT_BYTES);
    append(out, name, size);
}


/* EN: Borrow one complete envelope and advance a bounded read cursor.
 * RU: Заимствовать полный конверт и вести ограниченный курсор чтения. */
class PacketReader
{
    FVM_Context *context_;      /* Owner of decoded values. */
    FVM_Object *factories_;     /* [GC:] Borrowed Date/XML constructor captures. */
    const unsigned char *next_; /* First unconsumed input byte. */
    size_t remaining_;          /* Byte count remaining after next_. */


    /* EN: Consume count accessible bytes and return their borrowed address.
     * RU: Пропустить count доступных байтов и вернуть их адрес. */
    const unsigned char *take(size_t count)
    {
        require(count <= remaining_);
        const unsigned char *bytes = next_;
        next_ += count;
        remaining_ -= count;
        return bytes;
    }


    /* EN: Read a network integer of width bytes from this bounded envelope.
     * RU: Прочитать сетевое целое длиной width из конверта. */
    unsigned long number(size_t width)
    {
        const unsigned char *bytes = take(width);
        unsigned long value = 0;
        for (size_t i = 0; i < width; ++i)
        {
            value = (value << 8) | bytes[i];
        }
        return value;
    }


    /* EN: Borrow the next short counted name with its exact byte size.
     * RU: Заимствовать следующее короткое имя с его точной длиной. */
    const char *name(size_t &count)
    {
        count = number(FVM_AMF_PACKET_SHORT_BYTES);
        return reinterpret_cast<const char *>(take(count));
    }


    /* [GC:] EN: Decode the next value with its own references, accepting the uncounted marker.
     * RU: Прочитать значение со своей таблицей ссылок, включая запись неизвестной длины. */
    FVM_Value value()
    {
        const unsigned long count = number(FVM_AMF_PACKET_LENGTH_BYTES);
        size_t used = count;
        FVM_Value decoded;
        if (count == FVM_AMF_PACKET_UNKNOWN)
        {
            const FVM_Result result = fvm_sol::read_value(context_, factories_, next_, remaining_, &decoded, &used);
            require(result == FVM_OK, result);
            take(used);
        }
        else
        {
            const unsigned char *bytes = take(count);
            const FVM_Result result = fvm_sol::read_value(context_, factories_, bytes, count, &decoded);
            require(result == FVM_OK, result);
        }
        return decoded;
    }


    /* EN: Recognize a numbered callback target and classify result versus status.
     * RU: Распознать нумерованное имя события и различить результат и статус. */
    static unsigned int route(const char *target, size_t count, bool &error)
    {
        if (count < 3 || target[0] != '/')
        {
            return 0;
        }
        unsigned int index = 0;
        size_t at = 1;
        while (at < count && target[at] >= '0' && target[at] <= '9')
        {
            index = index * 10U + static_cast<unsigned int>(target[at++] - '0');
            if (index > FVM_AMF_PACKET_MAX_CALLS)
            {
                return 0;
            }
        }
        const char status[] = "/onStatus", result[] = "/onResult";
        error = count - at == sizeof(status) - 1 && !std::memcmp(target + at, status, sizeof(status) - 1);
        return error || (count - at == sizeof(result) - 1 &&
            !std::memcmp(target + at, result, sizeof(result) - 1)) ? index : 0;
    }

  public:


    /* EN: Borrow count input bytes and factories for the lifetime of this reader.
     * RU: Заимствовать count байтов и factories на время жизни читателя. */
    PacketReader(FVM_Context *context, FVM_Object *factories, const void *input, size_t count)
        : context_(context), factories_(factories), next_(static_cast<const unsigned char *>(input)), remaining_(count)
    {
    }


    /* [GC:] EN: Validate the whole AMF0 envelope before emitting a staged reply list.
     * RU: Проверить весь конверт AMF0 перед выдачей подготовленных ответов. */
    void packet(Replies &replies)
    {
        require(number(FVM_AMF_PACKET_SHORT_BYTES) == FVM_AMF_PACKET_VERSION, FVM_UNSUPPORTED);
        const size_t headers = number(FVM_AMF_PACKET_SHORT_BYTES);
        require(headers <= FVM_AMF_PACKET_MAX_HEADERS, FVM_UNSUPPORTED);
        for (size_t i = 0; i < headers; ++i)
        {
            size_t ignored = 0;
            name(ignored);
            require(number(FVM_AMF_PACKET_FLAG_BYTES) <= 1);
            value();
        }
        const size_t calls = number(FVM_AMF_PACKET_SHORT_BYTES);
        require(calls <= FVM_AMF_PACKET_MAX_CALLS, FVM_UNSUPPORTED);
        for (size_t i = 0; i < calls; ++i)
        {
            size_t length = 0, ignored = 0;
            const char *target = name(length);
            name(ignored);
            Reply reply;
            reply.error = false;
            reply.call = route(target, length, reply.error);
            reply.value = value();
            replies.push_back(reply);
        }
        require(!remaining_);
    }
};
}


/* EN/RU: See amf_packet.hpp. / См. amf_packet.hpp. */
FVM_Result encode(const Records &headers, const Records &calls, Bytes &out)
{
    try
    {
        require(!calls.empty() && calls.size() <= FVM_AMF_PACKET_MAX_CALLS &&
            headers.size() <= FVM_AMF_PACKET_MAX_HEADERS, FVM_UNSUPPORTED);
        Bytes bytes;
        integer(bytes, FVM_AMF_PACKET_VERSION, FVM_AMF_PACKET_SHORT_BYTES);
        integer(bytes, headers.size(), FVM_AMF_PACKET_SHORT_BYTES);
        for (size_t i = 0; i < headers.size(); ++i)
        {
            const Record &header = headers[i];
            text(bytes, header.name.data(), header.name.size());
            integer(bytes, header.required ? 1 : 0, FVM_AMF_PACKET_FLAG_BYTES);
            integer(bytes, header.body.size(), FVM_AMF_PACKET_LENGTH_BYTES);
            append(bytes, header.body.begin(), header.body.size());
        }
        integer(bytes, calls.size(), FVM_AMF_PACKET_SHORT_BYTES);
        for (size_t i = 0; i < calls.size(); ++i)
        {
            const Record &call = calls[i];
            char uri[FVM_AMF_PACKET_URI_BUFFER];
            const int length = std::sprintf(uri, "/%u", static_cast<unsigned int>(i + 1));
            text(bytes, call.name.data(), call.name.size());
            text(bytes, uri, static_cast<size_t>(length));
            integer(bytes, call.body.size(), FVM_AMF_PACKET_LENGTH_BYTES);
            append(bytes, call.body.begin(), call.body.size());
        }
        out.swap(bytes);
        return FVM_OK;
    }
    catch (const fvm_sol::Failure &error)
    {
        return error.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See amf_packet.hpp. / См. amf_packet.hpp. */
FVM_Result decode(FVM_Context *context, FVM_Object *factories, const void *input, size_t count, Replies &out)
{
    if (!input || !count || count > FVM_AMF_PACKET_MAX_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        Replies staged;
        PacketReader reader(context, factories, input, count);
        reader.packet(staged);
        out.swap(staged);
        return FVM_OK;
    }
    catch (const fvm_sol::Failure &error)
    {
        return error.result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
}
