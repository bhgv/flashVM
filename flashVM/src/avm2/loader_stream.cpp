/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read owned Loader streams in bounded chunks and retire their provider leases.
 * RU: Читать потоки Loader ограниченными порциями и завершать заимствование у поставщика.
 */
#include "loader_stream.hpp"
#include "loader_source.hpp"
#include "loader_state.hpp"
#include "../core/native_call_guard.hpp"
#include "../swf/import_assets.hpp"
#include <new>

namespace fvm_avm2
{
namespace
{


/* EN: Store transient bytes and the host's lease between playback ticks.
 * RU: Хранить временные байты и ресурс поставщика между тиками плеера. */
struct LoadStream
{
    FVM_Context *context;                  /* Owner that tracks pending byte buffers. */
    FVM_SWFLibraryStream source;            /* Provider's counted stream and cleanup. */
    fvm_detail::vector<unsigned char> data; /* Bytes progressively filled by the provider. */
    size_t loaded;                         /* Valid prefix size, measured in encoded bytes. */


    /* EN: Start an empty lease under owner. RU: Начать пустое заимствование у owner. */
    explicit LoadStream(FVM_Context *owner) : context(owner), loaded(0)
    {
        std::memset(&source, 0, sizeof(source));
    }


    /* EN: Release the accounted buffer and run the provider's finalizer on owner.
     * RU: Освободить учтённый буфер и вызвать завершение ресурса у владельца. */
    ~LoadStream()
    {
        context->swf_stream_bytes -= data.size();
        if (source.release)
        {
            source.release(source.state);
        }
    }
};


/* EN: Delete state when the job ends or the owner disposes its context.
 * RU: Удалить state после завершения запроса или уничтожения контекста. */
void release_stream(void *state)
{
    delete static_cast<LoadStream *>(state);
}
}


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
FVM_Result open_load_stream(FVM_Object &job, const FVM_Value &url)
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
    if (result == FVM_OK && (!stream->source.size || !stream->source.read || !stream->source.location ||
        !*stream->source.location || std::strlen(stream->source.location) > FVM_SWF_IMPORT_LOCATION_MAX))
    {
        result = FVM_INVALID_ARGUMENT;
    }
    const size_t configured = context->runtime->config.memory_limit_bytes;
    const size_t limit = configured ? configured : FVM_SWF_DEFAULT_LIMIT;
    if (result == FVM_OK && stream->source.size > limit)
    {
        result = FVM_INVALID_ARGUMENT;
    }
    if (result == FVM_OK && stream->source.size > limit - context->swf_stream_bytes)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result == FVM_OK)
    {
        stream->data.resize(stream->source.size);
        context->swf_stream_bytes += stream->data.size();
    }
    else
    {
        close_load_stream(job);
    }
    return result;
}


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
FVM_Result read_load_stream(FVM_Object &job, size_t &loaded, FVM_SWFLibrarySource &source)
{
    LoadStream &stream = *static_cast<LoadStream *>(job.resource);
    const size_t remaining = stream.data.size() - stream.loaded;
    const size_t capacity = remaining > FVM_AVM2_LOADER_CHUNK_BYTES ? FVM_AVM2_LOADER_CHUNK_BYTES : remaining;
    size_t used = 0;
    FVM_Result result;
    {
        FVM_NativeCallGuard guard(job.owner);
        result = stream.source.read(stream.source.state, stream.loaded, stream.data.begin() + stream.loaded,
                                    capacity, &used);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!used || used > capacity)
    {
        return FVM_ERROR;
    }
    stream.loaded += used;
    loaded = stream.loaded;
    source.size = stream.data.size();
    source.bytes = stream.data.begin();
    source.location = stream.source.location;
    return FVM_OK;
}


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
void close_load_stream(FVM_Object &job)
{
    fvm_release_object_resource(job.owner, &job);
}
}
