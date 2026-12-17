/* Copyright (c) 2026 bhgv
 * EN: Bind AVM1 publication, authorized camera input, and scripted data messages.
 * RU: Связать публикацию AVM1, разрешённую камеру и сообщения данных сценария.
 */
#include "rtmp_session.hpp"
#include "rtmp_uri.h"
#include "../camera.hpp"
#include "../../core/string_internal.hpp"
#include "../../swf/video.hpp"
#include <cstring>
#include <zlib.h>

namespace
{
const unsigned long camera_edge = 2UL; /* Traced optional camera in the NetStream storage object. */
const size_t native_count_bytes = 2U;  /* Prefix used only by the internal AMF0 argument buffer. */
const size_t stamp_bytes = 4U;        /* Size of a timestamp at the start of an outgoing payload. */
const unsigned int max_arguments = 64U; /* Maximum AMF0 publication arguments. */
const unsigned int max_extent = 1024U; /* Bound one uncompressed RGB frame and its work on the VM owner. */
const unsigned int tile_edge = 32U;  /* ScreenVideo tile length in pixels. */
const unsigned int tile_code = 0x1000U; /* Encodes a tile edge of 32 in an extent word. */
const unsigned int key_frame_header = 0x10U | FVM_VIDEO_SCREEN; /* FLV keyframe with ScreenVideo codec ID. */
const size_t video_header_size = 9U; /* Timestamp, FLV frame kind, and two extent words. */
const unsigned int rgb_bytes = 3U; /* Blue, green and red bytes per pixel. */
const unsigned int rgba_bytes = 4U; /* Red, green, blue and alpha bytes per captured pixel. */
const unsigned int max_tile_bytes = tile_edge * tile_edge * rgb_bytes; /* Largest uncompressed tile. */
const double timestamp_limit = 4294967295.0; /* Last representable 32-bit RTMP timestamp in milliseconds. */


/* [GC:] EN: Borrow the stream's storage containing the traced capture registration.
 * RU: Заимствовать хранилище потока с отслеживаемой камерой. */
FVM_Object *storage(FVM_NetStreamState &stream)
{
    return stream.object->resource_result.object;
}


/* [GC:] EN: Check both the active RTMP connection and the calling SWF's admission.
 * RU: Проверить активное RTMP-соединение и разрешение для вызывающего SWF. */
fvm_net::Connection *permitted(FVM_Context *context, FVM_NetStreamState &stream)
{
    fvm_net::Connection *remote = fvm_net::connection(context, stream.connection);
    return remote && remote->rtmp_session && remote->rtmp_open &&
        fvm_net::rtmp_allowed(context, remote->storage->properties.find("uri")->second) ? remote : 0;
}


#include "rtmp_screen_encoder.inc"
}

namespace fvm_net
{


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
bool write_publish_timestamp(unsigned char *bytes, double elapsed)
{
    if (!(elapsed >= 0 && elapsed <= timestamp_limit))
    {
        return false;
    }
    const unsigned long value = static_cast<unsigned long>(elapsed);
    bytes[0] = static_cast<unsigned char>(value >> 24);
    bytes[1] = static_cast<unsigned char>(value >> 16);
    bytes[2] = static_cast<unsigned char>(value >> 8);
    bytes[3] = static_cast<unsigned char>(value);
    return true;
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result publish(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args, FVM_Value *, void *)
{
    FVM_NetStreamState *stream = state(context, self);
    if (!stream || !count)
    {
        return FVM_OK;
    }
    if (args[0].type == FVM_VALUE_BOOLEAN && !args[0].boolean)
    {
        if (stream->rtmp_publishing)
        {
            close(*stream);
        }
        return FVM_OK;
    }
    Connection *remote = permitted(context, *stream);
    if (!remote)
    {
        return status(context, self, "NetStream.Publish.Failed", true);
    }
    const unsigned long session = remote->rtmp_session, generation = stream->generation;
    FVM_Value name, mode;
    FVM_Result result = fvm_exec_to_string(context, args, &name);
    if (result == FVM_OK && count > 1 && args[1].type != FVM_VALUE_UNDEFINED)
    {
        result = fvm_exec_to_string(context, args + 1, &mode);
    }
    else
    {
        fvm_value_undefined(&mode);
    }
    if (result != FVM_OK || stream->generation != generation || remote->rtmp_session != session)
    {
        return result;
    }
    for (FVM_NetStreamState *other = context->net_streams; other; other = other->next)
    {
        if (other != stream && other->connection == stream->connection && other->rtmp_play)
        {
            return status(context, self, "NetStream.Publish.Failed", true);
        }
    }
    unsigned int operation = FVM_AVM1_RTMP_PUBLISH_LIVE;
    if (!fvm_rtmp_segment(name.string, fvm_value_string_size(&name)))
    {
        return status(context, self, "NetStream.Publish.BadName", true);
    }
    if (mode.type == FVM_VALUE_STRING)
    {
        if (!fvm_rtmp_segment(mode.string, fvm_value_string_size(&mode)))
        {
            return status(context, self, "NetStream.Publish.Failed", true);
        }
        if (!std::strcmp(mode.string, "record"))
        {
            operation = FVM_AVM1_RTMP_PUBLISH_RECORD;
        }
        else if (!std::strcmp(mode.string, "append"))
        {
            operation = FVM_AVM1_RTMP_PUBLISH_APPEND;
        }
        else if (std::strcmp(mode.string, "live"))
        {
            return status(context, self, "NetStream.Publish.Failed", true);
        }
    }
    close(*stream);
    result = open_rtmp_play(context, *stream, *remote, name, operation);
    return result == FVM_OK || result == FVM_OUT_OF_MEMORY ? result :
        status(context, self, "NetStream.Publish.Failed", true);
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
void reset_encoder(FVM_NetStreamState &stream)
{
    stream.sent_width = 0;
    stream.sent_frames = 0;
    stream.paced_bandwidth = 0;
    stream.video_due = 0;
    fvm_sol::Bytes().swap(stream.sent_pixels);
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
void reset_camera(FVM_Object *camera)
{
    for (FVM_NetStreamState *stream = camera->owner->net_streams; stream; stream = stream->next)
    {
        if (stream->sent_pixels.empty())
        {
            continue;
        }
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator capture =
            storage(*stream)->indexed.find(camera_edge);
        if (capture != storage(*stream)->indexed.end() && capture->second.object == camera)
        {
            reset_encoder(*stream);
        }
    }
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result publish_camera(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *)
{
    FVM_NetStreamState *stream = state(context, self);
    if (!stream)
    {
        return FVM_OK;
    }
    if (count && args[0].type == FVM_VALUE_OBJECT && fvm_camera::state(context, args[0].object))
    {
        storage(*stream)->indexed[camera_edge] = args[0];
    }
    else if (!count || args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED)
    {
        storage(*stream)->indexed.erase(camera_edge);
    }
    else
    {
        return FVM_OK;
    }
    reset_encoder(*stream);
    return FVM_OK;
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result publish_data(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *)
{
    FVM_NetStreamState *stream = state(context, self);
    Connection *remote = stream && stream->rtmp_published ? permitted(context, *stream) : 0;
    if (!remote || !count || count > max_arguments || args[0].type != FVM_VALUE_STRING ||
        !fvm_rtmp_segment(args[0].string, fvm_value_string_size(args)))
    {
        return FVM_OK;
    }
    fvm_sol::Bytes body;
    FVM_Result result = fvm_sol::write_arguments(context, count, args, FVM_AVM1_RTMP_MAX_COMMAND + native_count_bytes, body);
    if (result == FVM_OK)
    {
        fvm_sol::Bytes packet(stamp_bytes + body.size() - native_count_bytes);
        if (write_publish_timestamp(packet.begin(), clock() - stream->rtmp_published_at))
        {
            std::memcpy(packet.begin() + stamp_bytes, body.begin() + native_count_bytes, body.size() - native_count_bytes);
            result = rtmp_request(context, FVM_AVM1_RTMP_SEND_DATA, remote->rtmp_session, stream->rtmp_play,
                packet.begin(), packet.size());
        }
    }
    return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result publish_frame(FVM_Context *context, FVM_Object *camera)
{
    const fvm_camera::State *capture_source = fvm_camera::state(context, camera);
    if (!capture_source)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_camera::State &source = *capture_source;
    const unsigned int width = source.width, height = source.height;
    const fvm_sol::Bytes &pixels = source.pixels;
    if (!width || !height || width > max_extent || height > max_extent || pixels.size() != width * height * rgba_bytes)
    {
        return FVM_OK;
    }
    const bool player9 = context->avm2_domains != 0;
    fvm_sol::Bytes packet, encoded;
    const double now = clock();
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (!stream->rtmp_published)
        {
            continue;
        }
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator capture = storage(*stream)->indexed.find(camera_edge);
        const Connection *remote = connection(context, stream->connection);
        if (capture == storage(*stream)->indexed.end() || capture->second.object != camera || !remote || !remote->rtmp_session)
        {
            continue;
        }
        if (player9 && source.bandwidth && stream->paced_bandwidth == source.bandwidth && now < stream->video_due)
        {
            continue;
        }
        const bool key = stream->sent_width != width || stream->sent_pixels.size() != pixels.size() ||
            stream->sent_frames >= static_cast<unsigned int>(source.interval);
        const FVM_Result prepared = player9 ?
            encode_picture(source, key ? 0 : &stream->sent_pixels, encoded, packet) :
            screen_frame(width, height, pixels, 0, packet);
        if (prepared != FVM_OK)
        {
            return prepared;
        }
        if (!write_publish_timestamp(packet.begin(), now - stream->rtmp_published_at))
        {
            continue;
        }
        const FVM_Result result = rtmp_request(context, FVM_AVM1_RTMP_SEND_VIDEO, remote->rtmp_session, stream->rtmp_play,
            packet.begin(), packet.size());
        if (result == FVM_OK && player9)
        {
            stream->sent_pixels.swap(encoded);
            stream->sent_width = width;
            stream->sent_frames = key ? 1 : stream->sent_frames + 1;
            stream->paced_bandwidth = source.bandwidth;
            stream->video_due = source.bandwidth ?
                now + (packet.size() - stamp_bytes) * FVM_FLV_TIME_SCALE / source.bandwidth : now;
        }
        if (result == FVM_OUT_OF_MEMORY)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
const fvm_sol::Bytes &camera_preview(FVM_Object *camera)
{
    const fvm_camera::State &source = *fvm_camera::state(camera->owner, camera);
    if (source.loopback && !source.pixels.empty())
    {
        for (FVM_NetStreamState *stream = camera->owner->net_streams; stream; stream = stream->next)
        {
            if (stream->rtmp_published && stream->sent_width == source.width &&
                stream->sent_pixels.size() == source.pixels.size())
            {
                const fvm_detail::map<unsigned long, FVM_Value>::const_iterator capture =
                    storage(*stream)->indexed.find(camera_edge);
                if (capture != storage(*stream)->indexed.end() && capture->second.object == camera)
                {
                    return stream->sent_pixels;
                }
            }
        }
    }
    return source.pixels;
}
}
