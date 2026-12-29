/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read a bounded ISO BMFF movie header supplied by a remuxing host.
 * RU: Разобрать ограниченный заголовок ISO BMFF от хоста, меняющего контейнер.
 */
#include "net_stream.hpp"
#include "../data/data_internal.hpp"
#include "../../avm2/builtin_version.hpp"
#include "../../core/native_call_guard.hpp"
#include "flashvm/avm2_net_stream.h"
#include "flashvm/utf8.h"
#include <cstring>
#include <new>

namespace
{
const size_t max_header = 1024UL * 1024UL; /* Input byte limit / Лимит входных байтов. */
const size_t max_boxes = 4096;              /* Total visits / Всего посещений. */
const size_t max_strings = 16;              /* Per video track / На видеодорожку. */
const unsigned char spherical_id[] = {      /* Spatial Media v1 / Идентификатор сферического видео v1. */
    0xff, 0xcc, 0x82, 0x63, 0xf8, 0x55, 0x4a, 0x93, 0x88, 0x14, 0x58, 0x7a, 0x02, 0x52, 0x1f, 0xdd
};


/* EN: Decode four validated big endian bytes from p on 32- and 64-bit hosts.
 * RU: Прочитать четыре проверенных байта big endian из p на хостах 32 и 64 бит. */
unsigned long word(const unsigned char *p)
{
    return (static_cast<unsigned long>(p[0]) << 24) | (static_cast<unsigned long>(p[1]) << 16) |
        (static_cast<unsigned long>(p[2]) << 8) | p[3];
}


/* EN: Borrow one box body within the host's immutable input for this call.
 * RU: Заимствовать тело одного блока из неизменяемого буфера на время вызова. */
struct Box
{
    const unsigned char *type; /* Four byte tag / Четыре байта типа. */
    const unsigned char *data; /* First payload byte / Начало тела. */
    size_t size;               /* Remaining bytes / Оставшиеся байты. */


    /* EN: Compare the validated tag with four bytes of name.
     * RU: Сравнить проверенный тип с четырьмя байтами name. */
    bool is(const char *name) const
    {
        return !std::memcmp(type, name, 4);
    }


    /* EN: Consume the next complete child under a shared work budget.
     * RU: Извлечь очередной полный блок child с общим бюджетом budget. */
    FVM_Result next(Box &child, size_t &budget)
    {
        if (!budget)
        {
            return FVM_UNSUPPORTED;
        }
        --budget;
        if (size < 8)
        {
            return FVM_INVALID_ARGUMENT;
        }
        size_t header = 8;
        unsigned long length = word(data);
        if (length == 1)
        {
            if (size < 16 || word(data + 8))
            {
                return FVM_INVALID_ARGUMENT;
            }
            length = word(data + 12);
            header = 16;
        }
        if (length < header || length > size)
        {
            return FVM_INVALID_ARGUMENT;
        }
        child.type = data + 4;
        child.data = data + header;
        child.size = length - header;
        data += length;
        size -= length;
        return FVM_OK;
    }
};


/* EN: Extract one v0/v1 header's fixed-point matrix into an empty output.
 * RU: Извлечь матрицу с фиксированной точкой из заголовка box v0/v1 в пустой out. */
FVM_Result matrix(Box box, fvm_detail::vector<double> &out)
{
    if (!out.empty() || !box.size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (box.data[0] > 1)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t offset = (box.is("tkhd") ? 40 : 36) + (box.data[0] ? 12 : 0);
    if (box.size < offset + 36 + (box.is("tkhd") ? 8 : 28))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < 9; ++i)
    {
        double value = word(box.data + offset + i * 4);
        if (value >= 2147483648.0)
        {
            value -= 4294967296.0;
        }
        out.push_back(value / (i % 3 == 2 ? 1073741824.0 : 65536.0));
    }
    return FVM_OK;
}


/* EN: Identify a unique media handler in mdia, charging budget and setting video.
 * RU: Найти единственный обработчик mdia, расходуя budget и задавая video. */
FVM_Result handler(Box mdia, size_t &budget, bool &video)
{
    bool found = false;
    while (mdia.size)
    {
        Box child;
        const FVM_Result read = mdia.next(child, budget);
        if (read != FVM_OK)
        {
            return read;
        }
        if (child.is("hdlr"))
        {
            if (found || child.size < 24)
            {
                return FVM_INVALID_ARGUMENT;
            }
            found = true;
            video = !std::memcmp(child.data + 8, "vide", 4);
        }
    }
    return found ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Validate the UTF-8 envelope for a recognized UUID. Copy text into out in
 * source order. Never interpret XML or fetch referenced resources.
 * RU: Проверить UTF-8 известного UUID из box и скопировать текст в out по
 * порядку. Не разбирать XML и не загружать указанные в нём ресурсы. */
FVM_Result spherical(Box box, FVM_MP4Metadata &out)
{
    if (box.size < sizeof(spherical_id))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (std::memcmp(box.data, spherical_id, sizeof(spherical_id)))
    {
        return FVM_OK;
    }
    const char *text = reinterpret_cast<const char *>(box.data + sizeof(spherical_id));
    const size_t length = box.size - sizeof(spherical_id);
    if (!length || std::memchr(text, 0, length) || fvm_utf8_validate(text, length, 0) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (out.spherical.size() >= max_strings)
    {
        return FVM_UNSUPPORTED;
    }
    out.spherical.push_back(fvm_detail::string(text, length));
    return FVM_OK;
}


/* EN: Select one video track in trak using budget, ignoring other tracks' fields.
 * Record selection in selected and copy matrices and optional FP24 strings to out.
 * RU: По trak и budget выбрать одну видеодорожку, игнорируя поля других дорожек.
 * Отметить выбор в selected, скопировать в out матрицу и строки для fp24. */
FVM_Result track(Box trak, size_t &budget, bool &selected, bool fp24, FVM_MP4Metadata &out)
{
    bool video = false;
    bool found = false;
    Box scan = trak;
    while (scan.size)
    {
        Box child;
        FVM_Result read = scan.next(child, budget);
        if (read != FVM_OK)
        {
            return read;
        }
        if (child.is("mdia"))
        {
            if (found)
            {
                return FVM_INVALID_ARGUMENT;
            }
            found = true;
            read = handler(child, budget, video);
            if (read != FVM_OK)
            {
                return read;
            }
        }
    }
    if (!found || !video)
    {
        return found ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (selected)
    {
        return FVM_UNSUPPORTED;
    }
    selected = true;
    while (trak.size)
    {
        Box child;
        FVM_Result read = trak.next(child, budget);
        if (read != FVM_OK)
        {
            return read;
        }
        if (child.is("tkhd"))
        {
            read = matrix(child, out.track);
        }
        else if (fp24 && child.is("uuid"))
        {
            read = spherical(child, out);
        }
        if (read != FVM_OK)
        {
            return read;
        }
    }
    return FVM_OK;
}


/* EN: Consume exactly one moov from input, collecting only profile-visible
 * fields into temporary out. fp24 enables Spatial Media v1.
 * RU: Принять один moov из input во временный out с учётом профиля.
 * Флаг fp24 включает Spatial Media v1. */
FVM_Result parse(Box input, bool fp24, FVM_MP4Metadata &out)
{
    Box movie;
    size_t budget = max_boxes;
    const FVM_Result result = input.next(movie, budget);
    if (result != FVM_OK || input.size || !movie.is("moov"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    bool selected = false;
    while (movie.size)
    {
        Box child;
        FVM_Result read = movie.next(child, budget);
        if (read != FVM_OK)
        {
            return read;
        }
        if (child.is("mvhd"))
        {
            read = matrix(child, out.movie);
        }
        else if (child.is("trak"))
        {
            read = track(child, budget, selected, fp24, out);
        }
        if (read != FVM_OK)
        {
            return read;
        }
    }
    return selected && !out.empty() ? FVM_OK : FVM_UNSUPPORTED;
}
}


/* [GC:] EN/RU: See flashvm/avm2_net_stream.h. / См. flashvm/avm2_net_stream.h. */
extern "C" FVM_Result fvm_avm2_net_stream_set_mp4_metadata(FVM_Context *context, FVM_Object *stream,
    unsigned long serial, const void *bytes, size_t size)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !stream || !serial || !bytes || !size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_NetStreamState *native = fvm_net::state(context, stream);
        FVM_Object *data = native ? fvm_data::state(context, stream) : 0;
        if (!data)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator pending =
            data->properties.find("serial");
        if (pending == data->properties.end() || pending->second.type != FVM_VALUE_NUMBER ||
            pending->second.number != static_cast<double>(serial) || native->rtmp ||
            !native->media.bytes.empty() || native->metadata_sent)
        {
            return FVM_NOT_FOUND;
        }
        const unsigned int level = fvm_avm2::native_api_level(native->version, context->avm2_api_profile);
        if (size > max_header || level < FVM_AVM2_API_FP20)
        {
            return FVM_UNSUPPORTED;
        }
        const Box input = {0, static_cast<const unsigned char *>(bytes), size};
        FVM_MP4Metadata staged;
        const FVM_Result read = parse(input, level >= FVM_AVM2_API_FP24, staged);
        if (read == FVM_OK)
        {
            native->media.mp4.swap(staged);
        }
        return read;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
