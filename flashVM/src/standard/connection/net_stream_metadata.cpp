/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode FLV metadata and call the stream's ActionScript client.
 * RU: Декодировать метаданные FLV и вызвать клиента ActionScript.
 */
#include "net_stream.hpp"
#include "../../avm2/builtin_version.hpp"
#include "net_remoting.hpp"
#include "../../avm2/library_connections.hpp"
#include "../../avm2/library_services.hpp"
#include "../../core/optional_method.hpp"
#include "../../core/value_vector_root_scope.hpp"

namespace fvm_net
{


/* EN: FlashVM FLV extension. Read only a numeric own AMF field, before exposing
 * the object to script. Never coerce, invoke getters or round arbitrary angles.
 * RU: Расширение FLV в FlashVM. До вызова скрипта читать только собственное
 * числовое поле AMF, без преобразований, геттеров или округления углов. */
static unsigned int picture_rotation(const FVM_Value &metadata)
{
    if (metadata.type != FVM_VALUE_OBJECT || !metadata.object)
    {
        return 0;
    }
    const FVM_Object &object = *metadata.object;
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator field =
        object.properties.find("rotation");
    if (field == object.properties.end() || field->second.type != FVM_VALUE_NUMBER)
    {
        return 0;
    }
    const double value = field->second.number;
    if (value == 90 || value == -270)
    {
        return 90;
    }
    if (value == 270 || value == -90)
    {
        return 270;
    }
    return value == 180 || value == -180 ? 180 : 0;
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
void reset_metadata(FVM_NetStreamState &stream, bool skip)
{
    stream.targets->properties.erase("$metadata");
    stream.metadata_sent = skip;
}


/* [GC:] EN: Decode the indexed metadata payload once, then call this stream's
 * handler on context. Unsupported auxiliary data leaves playback available.
 * RU: Прочитать ожидающие метаданные и вызвать обработчик потока. Неподдерживаемые
 * вспомогательные данные не мешают воспроизведению. */
FVM_Result send_metadata(FVM_Context *context, FVM_NetStreamState &stream, bool preview)
{
    if (!stream.media.metadata_size || (stream.metadata_sent && (!preview || stream.media.oriented)))
    {
        return FVM_OK;
    }
    const bool orient = fvm_avm2::native_api_level(stream.version, context->avm2_api_profile)
        >= FVM_AVM2_API_FP20;
    if (preview && !orient)
    {
        return FVM_OK;
    }
    const FVM_FLVPlayback &media = stream.media;
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope retained(context, values);
    FVM_Value &metadata = values[0];
    typedef fvm_detail::map<fvm_detail::string, FVM_Value> Properties;
    Properties &pending = stream.targets->properties;
    const Properties::iterator cached = pending.find("$metadata");
    if (cached != pending.end())
    {
        if (preview)
        {
            return FVM_OK;
        }
        metadata = cached->second;
        pending.erase("$metadata");
    }
    else
    {
        const Connection *source = connection(context, stream.connection);
        const FVM_Result read = fvm_sol::read_value(context, source ? source->storage : 0,
            media.bytes.begin() + media.metadata_offset, media.metadata_size, &metadata);
        if (read == FVM_OUT_OF_MEMORY)
        {
            return read;
        }
        if (read != FVM_OK)
        {
            stream.media.oriented = true;
            stream.metadata_sent = true;
            return FVM_OK;
        }
        stream.media.rotation = orient ? picture_rotation(metadata) : 0;
        stream.media.oriented = true;
        if (stream.metadata_sent)
        {
            return FVM_OK;
        }
        if (preview)
        {
            /* [GC:] EN: Reuse the traced private video table until refill or close.
             * RU: До refill или close удерживать объект в закрытой таблице видео. */
            pending["$metadata"] = metadata;
            return FVM_OK;
        }
    }
    stream.metadata_sent = true;
    const char name[] = "onMetaData";
    return fvm_avm2::service_value_id(context, stream.object) == fvm_avm2::NativeNetStream ?
        fvm_avm2::call_connection_client(*stream.object, name, sizeof(name) - 1, 1, &metadata) :
        fvm_object_call_optional_args(context, stream.object, name, 1, &metadata);
}
}
