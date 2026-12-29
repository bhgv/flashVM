/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode FLV metadata and call the stream's ActionScript client.
 * RU: Декодировать метаданные FLV и вызвать клиента ActionScript.
 */
#include "net_stream.hpp"
#include "../base_state.hpp"
#include "../movieclip_storage.hpp"
#include "../../core/object_root_scope.hpp"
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


/* EN: Recognize the four unit rotations in a row-vector header matrix.
 * Translation is allowed. Return a negative value for scale, shear or projection.
 * RU: Найти четверть оборота в матрице для вектора-строки. Допустить перенос,
 * вернуть отрицательное число при масштабе, сдвиге осей или проекции. */
static int quarter_turn(const fvm_detail::vector<double> &m)
{
    if (m.empty())
    {
        return 0;
    }
    if (m[2] || m[5] || m[8] != 1 || m[0] != m[4] || m[1] != -m[3])
    {
        return -1;
    }
    if (!m[1] && (m[0] == 1 || m[0] == -1))
    {
        return m[0] == 1 ? 0 : 180;
    }
    if (!m[0] && (m[1] == 1 || m[1] == -1))
    {
        return m[1] == 1 ? 90 : 270;
    }
    return -1;
}


/* [GC:] EN: Build one own array on rooted info for the requested field. Use
 * numbers for a matrix or strings for spherical video. Propagate allocation errors.
 * RU: Создать в закреплённом info собственный массив field. Для матрицы брать
 * numbers, для сферического видео — strings. Передавать ошибки выделения памяти. */
static FVM_Result field_array(FVM_Context *context, FVM_Object &info, const char *field,
    const fvm_detail::vector<double> *numbers, const fvm_detail::vector<fvm_detail::string> *strings)
{
    const size_t count = numbers ? numbers->size() : strings->size();
    if (!count)
    {
        return FVM_OK;
    }
    FVM_Object *array = 0;
    FVM_Result result = fvm_array_create_like(context, 0, static_cast<unsigned long>(count), &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, array);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value item;
        if (numbers)
        {
            item = fvm_movieclip_storage::number((*numbers)[i]);
        }
        else
        {
            const fvm_detail::string &text = (*strings)[i];
            result = fvm_value_string_bytes(&item, text.c_str(), text.size());
            if (result != FVM_OK)
            {
                return result;
            }
        }
        result = fvm_array_store_own(context, array, static_cast<unsigned long>(i), item);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    info.properties[field] = fvm_movieclip_storage::object(array);
    return FVM_OK;
}


/* [GC:] EN: Merge copied MP4 fields into the unpublished info on context.
 * Compute rotation for exact quarter turns only. Keep the FLV angle otherwise.
 * RU: Добавить скопированные поля MP4 в ещё не переданный объект info.
 * Вычислить rotation для точных четвертей оборота, иначе оставить угол FLV. */
static FVM_Result apply_headers(FVM_Context *context, FVM_Object &info, const FVM_MP4Metadata &mp4,
    unsigned int &rotation)
{
    FVM_Result result = field_array(context, info, "movieHeaderBoxMatrix", &mp4.movie, 0);
    if (result == FVM_OK)
    {
        result = field_array(context, info, "trackHeaderBoxMatrix", &mp4.track, 0);
    }
    if (result == FVM_OK)
    {
        result = field_array(context, info, "sphericalVideoInfo", 0, &mp4.spherical);
    }
    if (result == FVM_OK && (!mp4.movie.empty() || !mp4.track.empty()))
    {
        const int movie = quarter_turn(mp4.movie);
        const int track = quarter_turn(mp4.track);
        if (movie >= 0 && track >= 0)
        {
            rotation = static_cast<unsigned int>((movie + track) % 360);
        }
    }
    return result;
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
    if ((!stream.media.metadata_size && stream.media.mp4.empty()) ||
        (stream.metadata_sent && (!preview || stream.media.oriented)))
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
        static const unsigned char empty[] = {3, 0, 0, 9}; /* Empty AMF0 object / Пустой объект AMF0. */
        FVM_Result read = FVM_ERROR;
        if (media.metadata_size)
        {
            read = fvm_sol::read_value(context, source ? source->storage : 0,
                media.bytes.begin() + media.metadata_offset, media.metadata_size, &metadata);
        }
        if (read != FVM_OK && read != FVM_OUT_OF_MEMORY && !media.mp4.empty())
        {
            read = fvm_sol::read_value(context, source ? source->storage : 0, empty, sizeof(empty), &metadata);
        }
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
        /* [GC:] EN: The legacy AMF reader creates a plain table. Expose the
         * new top-level object to AVM2 without enabling typed AMF constructors.
         * RU: Декодер AMF создаёт обычную таблицу. Открыть новый корневой
         * объект для AVM2 без включения конструкторов типизированного AMF. */
        if (metadata.type == FVM_VALUE_OBJECT && metadata.object &&
            metadata.object->resource_kind == FVM_RESOURCE_PLAIN_OBJECT &&
            fvm_avm2::service_value_id(context, stream.object) == fvm_avm2::NativeNetStream)
        {
            metadata.object->resource_kind = FVM_RESOURCE_OBJECT;
        }
        unsigned int rotation = orient ? picture_rotation(metadata) : 0;
        if (!media.mp4.empty() && metadata.type == FVM_VALUE_OBJECT && metadata.object)
        {
            const FVM_Result result = apply_headers(context, *metadata.object, media.mp4, rotation);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        stream.media.rotation = rotation;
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
