/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read owned Loader streams in bounded chunks and retire their provider leases.
 * RU: Читать потоки Loader ограниченными порциями и завершать заимствование у поставщика.
 */
#include "loader_stream.hpp"
#include "../standard/bitmap_stream.hpp"
#include "loader_source.hpp"
#include "script.hpp"
#include "host_bindings.hpp"
#include "media_origin.hpp"
#include "../core/object_root_scope.hpp"
#include "loader_job.hpp"
#include "../core/native_call_guard.hpp"
#include "../swf/format_constants.h"
#include "../swf/import_assets.hpp"
#include <climits>
#include <new>
#include "zlib.h"

namespace fvm_avm2
{
namespace
{

const size_t FileHeaderBytes = 8; /* SWF signature, version and canonical length. */
const size_t MinimumSWFBytes = 14; /* Existing SWF parser's minimum file extent. */
const size_t ShortTagHeaderBytes = 2; /* Packed tag type and short length. */
const size_t LongTagLengthBytes = 4; /* Length following a packed long-tag header. */


/* EN: Read a byte-aligned unsigned SWF extent from four available bytes.
 * RU: Прочитать беззнаковую длину SWF из четырёх доступных байтов. */
unsigned long file_extent(const unsigned char *p)
{
    return p[0] | (static_cast<unsigned long>(p[1]) << 8) |
        (static_cast<unsigned long>(p[2]) << 16) | (static_cast<unsigned long>(p[3]) << 24);
}


/* EN: Store transient bytes and the host's lease between playback ticks.
 * RU: Хранить временные байты и ресурс поставщика между тиками плеера. */
struct LoadStream
{
    FVM_Context *context;                  /* Owner that tracks pending byte buffers. */
    FVM_SWFLibraryStream source;            /* Provider's counted stream and cleanup. */
    fvm_detail::vector<unsigned char> data; /* Bytes progressively filled by the provider. */
    fvm_detail::vector<unsigned char> fws;  /* Canonical bytes of a CWS input. */
    size_t reserved;                       /* Bytes charged to the context's queue. */
    size_t loaded;                         /* Valid prefix size, measured in encoded bytes. */
    size_t cursor;                         /* Next root tag header to check in canonical bytes. */
    size_t limit;                          /* Configured ceiling for this context's pending buffers. */
    z_stream decoder;                      /* Owner-thread zlib state while CWS is incomplete. */
    FVM_BitmapStream image;                /* Private incremental bitmap decoder. */
    bool prepared;                         /* Exact length and buffer are available. */
    bool swf;                              /* The input has a supported SWF signature. */
    bool inflating;                        /* inflateInit succeeded and needs inflateEnd. */


    /* EN: Start an empty lease under owner. RU: Начать пустое заимствование у owner. */
    explicit LoadStream(FVM_Context *owner) : context(owner), reserved(0), loaded(0), cursor(0),
        limit(owner->runtime->config.memory_limit_bytes), prepared(false), swf(false), inflating(false)
    {
        std::memset(&source, 0, sizeof(source));
        std::memset(&decoder, 0, sizeof(decoder));
        if (!limit)
        {
            limit = FVM_SWF_DEFAULT_LIMIT;
        }
    }


    /* EN: Release the accounted buffer and run the provider's finalizer on owner.
     * RU: Освободить учтённый буфер и вызвать завершение ресурса у владельца. */
    ~LoadStream()
    {
        if (inflating)
        {
            inflateEnd(&decoder);
        }
        context->swf_stream_bytes -= reserved + fws.size() + image.bytes();
        if (source.release)
        {
            source.release(source.state);
        }
    }
};


/* EN: Classify a complete file header. For CWS, charge and prepare its canonical
 * output under the same budget as the encoded bytes in stream.
 * RU: Определить формат по полному заголовку. Для CWS учесть и подготовить
 * канонический буфер в общем бюджете с закодированными байтами stream. */
FVM_Result start_decoder(LoadStream &stream)
{
    const unsigned char *p = stream.data.begin();
#ifdef FVM_HAS_IMAGE_CODECS
    const FVM_BitmapImageFormat format = fvm_bitmap_image_format(p, stream.loaded);
    if (format != FVM_BITMAP_IMAGE_UNKNOWN)
    {
        return stream.image.open(format, stream.data.size());
    }
#endif
    stream.swf = (p[0] == 'F' || p[0] == 'C') && p[1] == 'W' && p[2] == 'S';
    if (!stream.swf)
    {
        return FVM_OK;
    }
    const unsigned long declared = file_extent(p + 4);
    if (declared < MinimumSWFBytes || !p[3])
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (p[0] == 'F')
    {
        return declared == stream.data.size() ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    if (p[3] < FVM_SWF_VERSION_5 || stream.data.size() - FileHeaderBytes > UINT_MAX ||
        declared - FileHeaderBytes > UINT_MAX)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (declared > stream.limit - stream.context->swf_stream_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stream.fws.resize(static_cast<size_t>(declared));
    stream.context->swf_stream_bytes += stream.fws.size();
    std::memcpy(stream.fws.begin(), p, FileHeaderBytes);
    stream.fws[0] = 'F';
    const int status = inflateInit(&stream.decoder);
    stream.inflating = status == Z_OK;
    return stream.inflating ? FVM_OK : (status == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_ERROR);
}


/* EN: Decode the new encoded range into the canonical buffer. Allow a zlib
 * trailer after all output, but reject excess output, extra input and early EOF.
 * RU: Разжать новый диапазон в канонический буфер. Допустить хвост zlib после
 * всех выходных байтов, отклонить лишний ввод, вывод и преждевременный EOF. */
FVM_Result decode_prefix(LoadStream &stream, size_t offset)
{
    z_stream &decoder = stream.decoder;
    decoder.next_in = stream.data.begin() + offset;
    decoder.avail_in = static_cast<uInt>(stream.loaded - offset);
    const size_t wanted = stream.fws.size() - FileHeaderBytes;
    while (decoder.avail_in)
    {
        unsigned char extra;
        const size_t left = wanted - decoder.total_out;
        decoder.next_out = left ? stream.fws.begin() + FileHeaderBytes + decoder.total_out : &extra;
        decoder.avail_out = left ? static_cast<uInt>(left) : 1;
        const uInt before = decoder.avail_in;
        const int status = inflate(&decoder, Z_NO_FLUSH);
        if (decoder.total_out > wanted)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (status == Z_STREAM_END)
        {
            return !decoder.avail_in && stream.loaded == stream.data.size() && decoder.total_out == wanted ?
                FVM_OK : FVM_INVALID_ARGUMENT;
        }
        if (status != Z_OK || (decoder.avail_in == before && decoder.avail_out))
        {
            return status == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
        }
    }
    return stream.loaded == stream.data.size() ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* EN: Advance the root tag cursor across received headers. Each payload may
 * still be incomplete. Reject extents beyond the declared movie and a wrong End.
 * RU: Продвинуть курсор по полученным заголовкам корневых тегов. Данные тега
 * могут прийти позже. Отклонить выход за длину фильма и неверный End. */
FVM_Result check_tags(LoadStream &stream, const unsigned char *bytes, size_t available, size_t size)
{
    if (!stream.cursor)
    {
        if (available <= FileHeaderBytes)
        {
            return FVM_OK;
        }
        const unsigned int rect_bits = bytes[FileHeaderBytes] >> 3;
        const unsigned int rect_bytes = (5 + 4 * rect_bits + 7) / 8;
        stream.cursor = FileHeaderBytes + rect_bytes + 4;
        if (!rect_bits || stream.cursor > size - ShortTagHeaderBytes)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    size_t pos = stream.cursor;
    if (pos == size)
    {
        return FVM_OK;
    }
    while (pos < available && available - pos >= ShortTagHeaderBytes)
    {
        const unsigned int header = bytes[pos] | (static_cast<unsigned int>(bytes[pos + 1]) << 8);
        pos += ShortTagHeaderBytes;
        unsigned long length = header & FVM_SWF_TAG_LENGTH_MASK;
        if (length == FVM_SWF_TAG_LENGTH_MASK)
        {
            if (available - pos < LongTagLengthBytes)
            {
                break;
            }
            length = file_extent(bytes + pos);
            pos += LongTagLengthBytes;
        }
        if (length > size - pos)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if ((header >> FVM_SWF_TAG_CODE_SHIFT) == FVM_SWF_TAG_END)
        {
            if (length || pos != size)
            {
                return FVM_INVALID_ARGUMENT;
            }
            stream.cursor = size;
            return FVM_OK;
        }
        pos += static_cast<size_t>(length);
        if (size - pos < ShortTagHeaderBytes)
        {
            return FVM_INVALID_ARGUMENT;
        }
        stream.cursor = pos;
    }
    return available == size ? FVM_INVALID_ARGUMENT : FVM_OK;
}


/* [GC:] EN: Borrow the private input buffer from the rooted unfinished data job or movie lease.
 * RU: Заимствовать закрытый входной буфер незавершённых данных либо ресурса фильма. */
Bytes &source_buffer(FVM_Object &job, LoadStream &stream)
{
    return load_job_kind(job) == DisplayLoad ? stream.data :
        byte_array(job.owner, load_slot(&job, JobTarget))->data;
}


/* EN: Delete state when the job ends or the owner disposes its context.
 * RU: Удалить state после завершения запроса или уничтожения контекста. */
void release_stream(void *state)
{
    delete static_cast<LoadStream *>(state);
}
}


#include "loader_bytes.inc"


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
FVM_Result open_load_stream(FVM_Object &job, const FVM_Value &url, const char *&location)
{
    FVM_Context *context = job.owner;
    if (!context->swf_stream_reader)
    {
        return FVM_UNSUPPORTED;
    }
    fvm_detail::string base, reference;
    FVM_Result result = load_reference(load_object(&job, JobDomain), url, base, reference);
    if (result != FVM_OK)
    {
        return result;
    }
    LoadStream *stream = new (std::nothrow) LoadStream(context);
    if (!stream)
    {
        return FVM_OUT_OF_MEMORY;
    }
    job.resource = stream;
    job.release_resource = release_stream;
    {
        FVM_NativeCallGuard guard(context);
        result = context->swf_stream_reader(base.c_str(), reference.c_str(), &stream->source,
                                            context->swf_stream_userdata);
    }
    if (result == FVM_OK && ((!stream->source.size && !stream->source.poll_size && load_job_kind(job) == DisplayLoad) ||
        !stream->source.read || !stream->source.location ||
        !*stream->source.location || std::strlen(stream->source.location) > FVM_SWF_IMPORT_LOCATION_MAX))
    {
        result = FVM_INVALID_ARGUMENT;
    }
    if (result != FVM_OK)
    {
        close_load_stream(job);
    }
    else
    {
        location = stream->source.location;
    }
    return result;
}


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
FVM_Result prepare_load_stream(FVM_Object &job, FVM_ExecutionWorkScope &work, size_t &encoded)
{
    LoadStream &stream = *static_cast<LoadStream *>(job.resource);
    if (!stream.prepared)
    {
        const bool raw = load_job_kind(job) != DisplayLoad;
        size_t size = stream.source.size;
        if (!size && stream.source.poll_size)
        {
            FVM_NativeCallGuard guard(job.owner);
            const FVM_Result result = stream.source.poll_size(stream.source.state, &size);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        if ((!raw && !size) || size > stream.limit || (raw && size > 0xffffffffUL))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (size > stream.limit - stream.context->swf_stream_bytes)
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (raw)
        {
            const FVM_Result result = charge_byte_array(work, size);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        source_buffer(job, stream).resize(size);
        stream.reserved = size;
        stream.context->swf_stream_bytes += size;
        stream.prepared = true;
    }
    encoded = stream.reserved;
    return FVM_OK;
}


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
FVM_Result read_load_stream(FVM_Object &job, size_t &loaded, size_t &encoded, FVM_SWFLibrarySource &source)
{
    LoadStream &stream = *static_cast<LoadStream *>(job.resource);
    Bytes &data = source_buffer(job, stream);
    source.location = stream.source.location;
    encoded = stream.reserved;
    const size_t capacity = encoded - stream.loaded;
    if (!capacity)
    {
        loaded = encoded;
        source.bytes = data.begin();
        source.size = encoded;
        return FVM_OK;
    }
    FVM_Result result;
    size_t used = 0;
    {
        FVM_NativeCallGuard guard(job.owner);
        result = stream.source.read(stream.source.state, stream.loaded, data.begin() + stream.loaded,
                                    capacity, &used);
    }
    if (result != FVM_OK)
    {
        return result == FVM_SWF_STREAM_PENDING && !stream.source.poll_size ? FVM_ERROR : result;
    }
    if (!used || used > capacity)
    {
        return FVM_ERROR;
    }
    const size_t offset = stream.loaded;
    stream.loaded += used;
    if (load_job_kind(job) != DisplayLoad)
    {
        loaded = stream.loaded;
        source.bytes = data.begin();
        source.size = encoded;
        return FVM_OK;
    }
    if (offset < FileHeaderBytes && stream.loaded >= FileHeaderBytes)
    {
        result = start_decoder(stream);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (stream.inflating)
    {
        result = decode_prefix(stream, offset < FileHeaderBytes ? FileHeaderBytes : offset);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (stream.image.active())
    {
        const size_t remaining = stream.limit - stream.context->swf_stream_bytes;
        const size_t budget = remaining < FVM_BITMAP_DECODE_RGBA_LIMIT ? remaining : FVM_BITMAP_DECODE_RGBA_LIMIT;
        const size_t before = stream.image.bytes();
        result = stream.image.feed(stream.data.begin(), stream.loaded, budget);
        stream.context->swf_stream_bytes += stream.image.bytes() - before;
        if (result != FVM_OK)
        {
            return result;
        }
    }
    const fvm_detail::vector<unsigned char> &canonical = stream.inflating ? stream.fws : stream.data;
    if (stream.swf)
    {
        const size_t available = stream.inflating ? FileHeaderBytes + stream.decoder.total_out : stream.loaded;
        result = check_tags(stream, canonical.begin(), available, canonical.size());
        if (result != FVM_OK)
        {
            return result;
        }
    }
    loaded = stream.loaded;
    source.size = canonical.size();
    source.bytes = canonical.begin();
    return FVM_OK;
}


/* EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
const FVM_BitmapStream *load_stream_image(const FVM_Object &job)
{
    const LoadStream *stream = static_cast<const LoadStream *>(job.resource);
    return stream && stream->image.active() ? &stream->image : 0;
}


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
void close_load_stream(FVM_Object &job)
{
    fvm_release_object_resource(job.owner, &job);
}
}
