/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode FLV metadata and call the stream's ActionScript client.
 * RU: Декодировать метаданные FLV и вызвать клиента ActionScript.
 */
#include "net_stream.hpp"
#include "net_remoting.hpp"
#include "../../avm2/library_connections.hpp"
#include "../../avm2/library_services.hpp"
#include "../../core/optional_method.hpp"
#include "../../core/value_vector_root_scope.hpp"

namespace fvm_net
{


/* [GC:] EN: Decode the indexed metadata payload once, then call this stream's
 * handler on context. Unsupported auxiliary data leaves playback available.
 * RU: Прочитать ожидающие метаданные и вызвать обработчик потока. Неподдерживаемые
 * вспомогательные данные не мешают воспроизведению. */
FVM_Result send_metadata(FVM_Context *context, FVM_NetStreamState &stream)
{
    if (stream.metadata_sent || !stream.media.metadata_size)
    {
        return FVM_OK;
    }
    const FVM_FLVPlayback &media = stream.media;
    const Connection *source = connection(context, stream.connection);
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope retained(context, values);
    FVM_Value &metadata = values[0];
    const FVM_Result read = fvm_sol::read_value(context, source ? source->storage : 0,
        media.bytes.begin() + media.metadata_offset, media.metadata_size, &metadata);
    if (read == FVM_OUT_OF_MEMORY)
    {
        return read;
    }
    stream.metadata_sent = true;
    if (read != FVM_OK)
    {
        return FVM_OK;
    }
    const char name[] = "onMetaData";
    return fvm_avm2::service_value_id(context, stream.object) == fvm_avm2::NativeNetStream ?
        fvm_avm2::call_connection_client(*stream.object, name, sizeof(name) - 1, 1, &metadata) :
        fvm_object_call_optional_args(context, stream.object, name, 1, &metadata);
}
}
