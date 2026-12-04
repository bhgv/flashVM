/* Copyright (c) 2026 bhgv
 * EN: Route explicitly authorized microphone PCM to its timed RTMP publication.
 * RU: Передавать PCM разрешённого микрофона в его публикацию RTMP с метками времени.
 */
#include "rtmp_session.hpp"
#include "flv_audio_constants.h"
#include "../microphone.hpp"
#include "flashvm/avm1_microphone.h"
#include <cmath>

namespace
{
const unsigned long microphone_edge = 3UL; /* Traced optional Microphone in NetStream storage. */
const unsigned int flv_codec_shift = 4U;    /* Bit offset of the SoundFormat selector. */
const unsigned int flv_rate_shift = 2U;     /* Bit offset of the SoundRate selector. */
const unsigned int flv_pcm16 = 2U;         /* SoundSize bit for signed 16-bit samples. */
const size_t stamp_size = 4U;              /* Big-endian monotonic publication timestamp. */
const size_t header_size = stamp_size + 1U; /* Timestamp followed by the FLV AudioTagHeader byte. */
const double milliseconds = 1000.0;        /* Milliseconds per second. */
const double sample_roundoff = 0.00001;    /* Ignore tiny floating-point overlap between adjacent blocks. */


/* [GC:] EN: Borrow the optional attached source from the stream's traced object edges.
 * RU: Заимствовать присоединённый источник из отслеживаемых ссылок потока. */
FVM_Object *attached_source(const FVM_NetStreamState &stream)
{
    FVM_Object *fields = stream.object->resource_result.object;
    const fvm_detail::map<unsigned long, FVM_Value>::const_iterator at = fields->indexed.find(microphone_edge);
    return at == fields->indexed.end() ? 0 : at->second.object;
}


/* [GC:] EN: Drop the traced edge and invalidate unsent audio without closing video.
 * RU: Удалить отслеживаемую ссылку и отменить ожидающий звук, сохранив видео. */
void detach(FVM_Context *context, FVM_NetStreamState &stream)
{
    stream.object->resource_result.object->indexed.erase(microphone_edge);
    stream.rtmp_audio_at = 0;
    if (stream.rtmp_published)
    {
        if (const fvm_net::Connection *remote = fvm_net::connection(context, stream.connection))
        {
            fvm_net::rtmp_request(context, FVM_AVM1_RTMP_STOP_AUDIO, remote->rtmp_session, stream.rtmp_play, 0, 0);
        }
    }
}


/* EN: Pack the FLV PCM format, rate code, 16-bit size and mono channel flag.
 * RU: Упаковать формат PCM FLV, частоту, 16-битный отсчёт и флаг моно. */
unsigned char audio_header(unsigned int rate)
{
    const unsigned int code = rate == FVM_AVM1_MICROPHONE_HIGH_HZ ? 3U :
        rate == FVM_AVM1_MICROPHONE_MEDIUM_HZ ? 2U : rate == FVM_AVM1_MICROPHONE_DEFAULT_HZ ? 1U : 0U;
    return static_cast<unsigned char>((FVM_FLV_AUDIO_PCM_LE << flv_codec_shift) | (code << flv_rate_shift) | flv_pcm16);
}
}

namespace fvm_net
{


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result publish_audio(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *, void *)
{
    FVM_NetStreamState *stream = state(context, self);
    if (!stream)
    {
        return FVM_OK;
    }
    FVM_Object *current = attached_source(*stream);
    if (count && args[0].type == FVM_VALUE_OBJECT && args[0].object == context->avm1_microphone &&
        fvm_microphone::is_source(context, args[0].object))
    {
        if (current != args[0].object)
        {
            if (current)
            {
                detach(context, *stream);
            }
            stream->object->resource_result.object->indexed[microphone_edge] = args[0];
            stream->rtmp_audio_at = clock();
        }
    }
    else if (current && (!count || args[0].type == FVM_VALUE_NULL || args[0].type == FVM_VALUE_UNDEFINED ||
             (args[0].type == FVM_VALUE_BOOLEAN && !args[0].boolean)))
    {
        detach(context, *stream);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
bool uses_microphone(FVM_Context *context, FVM_Object *microphone)
{
    for (const FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (stream->rtmp_published && attached_source(*stream) == microphone)
        {
            return true;
        }
    }
    return false;
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
void revoke_microphone(FVM_Context *context, FVM_Object *microphone)
{
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (attached_source(*stream) == microphone)
        {
            detach(context, *stream);
        }
    }
}


/* [GC:] EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result publish_pcm(FVM_Context *context, FVM_Object *microphone, const short *samples, size_t count,
    unsigned int rate, double start)
{
    const double period = milliseconds / rate;
    const double end = start + count * period;
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (!stream->rtmp_published || attached_source(*stream) != microphone)
        {
            continue;
        }
        const Connection *remote = connection(context, stream->connection);
        if (!remote || !remote->rtmp_session)
        {
            continue;
        }
        const double first = stream->rtmp_audio_at > stream->rtmp_published_at ? stream->rtmp_audio_at :
            stream->rtmp_published_at;
        const double skip = std::ceil((first - start) / period - sample_roundoff);
        if (skip >= count)
        {
            continue;
        }
        const size_t offset = skip > 0 ? static_cast<size_t>(skip) : 0;
        const double packet_start = start + offset * period;
        const double elapsed = packet_start > stream->rtmp_published_at ? packet_start - stream->rtmp_published_at : 0;
        fvm_sol::Bytes packet(header_size + (count - offset) * 2U);
        if (!write_publish_timestamp(packet.begin(), elapsed))
        {
            continue;
        }
        packet[stamp_size] = audio_header(rate);
        for (size_t i = offset, at = header_size; i < count; ++i, at += 2U)
        {
            const unsigned short sample = static_cast<unsigned short>(samples[i]);
            packet[at] = static_cast<unsigned char>(sample);
            packet[at + 1U] = static_cast<unsigned char>(sample >> 8);
        }
        const FVM_Result result = rtmp_request(context, FVM_AVM1_RTMP_SEND_AUDIO, remote->rtmp_session, stream->rtmp_play,
            packet.begin(), packet.size());
        if (result == FVM_OUT_OF_MEMORY)
        {
            return result;
        }
        stream->rtmp_audio_at = end;
    }
    return FVM_OK;
}
}
