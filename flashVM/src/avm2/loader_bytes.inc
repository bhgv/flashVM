/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep the encoded child source under the Loader budget and return isolated snapshots.
 * RU: Учитывать исходные байты потомка в бюджете Loader и выдавать независимые снимки.
 */
namespace
{


/* EN: Own only encoded bytes. Provider handles and decoder state remain on the job.
 * RU: Владеть только входными байтами. Дескриптор поставщика и декодер остаются у запроса. */
struct StoredBytes
{
    FVM_Context *context; /* Budget owner, valid through native finalization. */
    Bytes data;           /* Private, immutable after publication. */
};


/* [GC:] EN: Return the reservation on unload, replacement or collection of the info.
 * RU: Освободить резерв при выгрузке, замене или сборке LoaderInfo. */
void release_bytes(void *value)
{
    StoredBytes *stored = static_cast<StoredBytes *>(value);
    stored->context->swf_stream_bytes -= stored->data.size();
    delete stored;
}


/* [GC:] EN: Check the calling movie against the resolved child URL. loadBytes
 * inherits the initiating SWF's location. A child can always inspect its own source.
 * RU: Сверить фильм вызывающего кода с разрешённым адресом потомка. loadBytes
 * наследует адрес инициатора. Фильм может прочитать собственные данные. */
FVM_Result check_bytes_origin(Script &script, FVM_Object &info, FVM_Object *content)
{
    if (script.root == content)
    {
        return FVM_OK;
    }
    FVM_Value caller;
    const FVM_Result result = read_movie_origin(script.context, script.root, caller);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Value source = load_slot(&info, InfoURL);
    if (source.type == FVM_VALUE_NULL)
    {
        source = load_slot(&info, InfoLoaderURL);
    }
    const fvm_connections::Origin from = fvm_connections::origin(caller, 0);
    const fvm_connections::Origin to = fvm_connections::origin(source, 0);
    if ((caller.type == FVM_VALUE_NULL || verified_location(caller, from)) &&
        (source.type == FVM_VALUE_NULL || verified_location(source, to)) && fvm_connections::same_origin(from, to))
    {
        return FVM_OK;
    }
    return raise_error(script.context, NativeSecurityError, "Loader bytes are outside the source sandbox", 2122);
}
}


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
FVM_Result keep_loader_bytes(FVM_Object &job, const FVM_SWFLibrarySource &source, FVM_ExecutionWorkScope &work)
{
    FVM_Object &info = *load_object(&job, JobInfo);
    FVM_Context *context = info.owner;
    LoadStream *stream = static_cast<LoadStream *>(job.resource);
    ByteArray *input = local_byte_array(context, load_slot(&job, JobInput));
    const size_t limit = context->runtime->config.memory_limit_bytes ?
        context->runtime->config.memory_limit_bytes : FVM_SWF_DEFAULT_LIMIT;
    if (info.resource || (stream && stream->loaded != stream->reserved))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!stream && source.size > limit - context->swf_stream_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Bytes copy;
    if (!stream && !input)
    {
        const FVM_Result result = charge_byte_array(work, source.size);
        if (result != FVM_OK)
        {
            return result;
        }
        copy.resize(source.size);
        std::memcpy(copy.begin(), source.bytes, source.size);
    }
    StoredBytes *stored = new (std::nothrow) StoredBytes;
    if (!stored)
    {
        return FVM_OUT_OF_MEMORY;
    }
    stored->context = context;
    if (stream)
    {
        stored->data.swap(stream->data);
        stream->reserved = 0;
    }
    else
    {
        stored->data.swap(input ? input->data : copy);
        context->swf_stream_bytes += stored->data.size();
    }
    info.resource = stored;
    info.release_resource = release_bytes;
    return FVM_OK;
}


/* [GC:] EN/RU: See loader_stream.hpp. / См. loader_stream.hpp. */
FVM_Result read_loader_bytes(Script &script, FVM_Object &info, FVM_Value &out)
{
    FVM_Object *content = load_object(&info, InfoContent);
    if (!content || (!info.resource && content != script.context->swf_root))
    {
        out = fvm_movieclip_storage::object(0);
        return FVM_OK;
    }
    FVM_Result result = check_bytes_origin(script, info, content);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope owner(script.context, &info);
    const Bytes &source = info.resource ? static_cast<StoredBytes *>(info.resource)->data : script.context->swf_bytes;
    result = new_byte_array(script, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script.context, out.object);
    Bytes &data = byte_array(script.context, out)->data;
    result = resize_byte_array(script, data, source.size());
    if (result == FVM_OK && !data.empty())
    {
        std::memcpy(data.begin(), source.begin(), data.size());
    }
    return result;
}
