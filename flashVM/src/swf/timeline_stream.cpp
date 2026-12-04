/* Copyright (c) 2026 bhgv
 * EN: Decode complete child stream segments and retain portable, frame-indexed PCM.
 * RU: Декодирование сегментов дочернего потока и хранение переносимого PCM по кадрам.
 */
#include "timeline_stream.hpp"
#include "sound_stream_internal.hpp"
#include "sound_stream_constants.h"
#include "sound_constants.h"
#include "retained_bytes.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cstring>

namespace fvm_swf
{


/* EN/RU: See timeline_stream.hpp. / См. timeline_stream.hpp. */
FVM_Result read_timeline_stream(const unsigned char *source, size_t offset, size_t size,
    unsigned int tag, unsigned int version, unsigned int frame, TimelineStream &stream)
{
    if (tag != FVM_SWF_SOUND_STREAM_BLOCK)
    {
        const FVM_Result result = fvm_swf_stream_header(source + offset, size, tag, version, stream.header);
        if (result != FVM_OK)
        {
            return result;
        }
        if (stream.header.format != FVM_SWF_SOUND_PCM_NATIVE && stream.header.format != FVM_SWF_SOUND_PCM_LE &&
            stream.header.format != FVM_SWF_SOUND_ADPCM && stream.header.format != FVM_SWF_SOUND_STREAM_MP3)
        {
            return FVM_UNSUPPORTED;
        }
        ++stream.segment;
        return FVM_OK;
    }
    if (!stream.segment || (!stream.blocks.empty() && stream.blocks.back().frame == frame))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if ((stream.header.format == FVM_SWF_SOUND_PCM_NATIVE || stream.header.format == FVM_SWF_SOUND_PCM_LE) &&
        size % (stream.header.channels * (stream.header.bits_per_sample / FVM_SWF_SOUND_BYTE_BITS)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const TimelineStreamBlock block = {offset, size, frame, stream.segment, stream.header.format,
        stream.header.sample_rate, stream.header.bits_per_sample, stream.header.channels, stream.header.latency_seek};
    stream.blocks.push_back(block);
    return FVM_OK;
}


namespace
{
using namespace fvm_movieclip_storage;


/* EN: Own a prepared native segment while its PCM is copied into the graph.
 * RU: Владеть готовым нативным сегментом на время копирования PCM в граф. */
struct PreparedSegment
{
    FVM_SWFStreamSoundSnapshot *pcm; /* Released even if graph construction throws. */


    /* EN: Start without ownership. / RU: Начать без владения. */
    PreparedSegment() : pcm(0)
    {
    }


    /* EN: Release the snapshot. / RU: Освободить снимок. */
    ~PreparedSegment()
    {
        fvm_swf_stream_sound_snapshot_close(pcm);
    }
};


/* EN: Copy precisely one compressed segment and decode it with the root's codec preparation.
 * RU: Скопировать один сжатый сегмент и декодировать средствами подготовки корневого потока. */
FVM_Result prepare_segment(const fvm_detail::vector<unsigned char> &source, const TimelineStream &stream,
    size_t first, size_t end, size_t limit, PreparedSegment &prepared)
{
    const TimelineStreamBlock &first_block = stream.blocks[first];
    if (first_block.format == FVM_SWF_SOUND_PCM_NATIVE || first_block.format == FVM_SWF_SOUND_PCM_LE)
    {
        return FVM_OK;
    }
    size_t size = 0;
    for (size_t i = first; i < end; ++i)
    {
        if (stream.blocks[i].size > limit - size)
        {
            return FVM_OUT_OF_MEMORY;
        }
        size += stream.blocks[i].size;
    }
    FVM_SWFStreamSoundInfo info = {};
    info.struct_size = sizeof(info);
    info.stream_index = first_block.segment;
    info.frame = first_block.frame;
    info.format = first_block.format;
    info.sample_rate = first_block.rate;
    info.bits_per_sample = first_block.bits;
    info.channels = first_block.channels;
    info.latency_seek = first_block.latency;
    FVM_SWFStreamSoundSnapshot *encoded = 0;
    const FVM_Result allocated = fvm_swf_stream_allocate_snapshot(info, end - first, size, limit, &limit, &encoded);
    if (allocated != FVM_OK)
    {
        return allocated;
    }
    size_t offset = 0;
    for (size_t i = first; i < end; ++i)
    {
        const TimelineStreamBlock &source_block = stream.blocks[i];
        FVM_SWFStreamSoundEntry &entry = encoded->blocks[i - first];
        entry.block.struct_size = sizeof(entry.block);
        entry.block.stream_index = info.stream_index;
        entry.block.block_index = i - first;
        entry.block.frame = source_block.frame;
        entry.block.data_size = source_block.size;
        entry.offset = offset;
        if (source_block.size)
        {
            std::memcpy(encoded->bytes.begin() + offset, source.begin() + source_block.offset, source_block.size);
            offset += source_block.size;
        }
    }
    return fvm_swf_stream_prepare_child_pcm(encoded, limit, &prepared.pcm);
}


/* EN: Serialize native samples explicitly little-endian for cross-host MovieClip graphs.
 * RU: Сохранить нативные сэмплы в порядке little-endian для переноса графов MovieClip. */
void portable_pcm(const FVM_SWFStreamSoundSnapshot &snapshot, size_t ordinal, fvm_detail::vector<unsigned char> &out)
{
    const FVM_SWFStreamSoundEntry &entry = snapshot.blocks[ordinal];
    const size_t first = entry.offset / FVM_SWF_SOUND_PCM_BYTES;
    const size_t values = entry.block.data_size / FVM_SWF_SOUND_PCM_BYTES;
    out.resize(entry.block.data_size);
    for (size_t i = 0; i < values; ++i)
    {
        const unsigned int sample = static_cast<unsigned short>(snapshot.pcm[first + i]);
        out[i * FVM_SWF_SOUND_PCM_BYTES] = static_cast<unsigned char>(sample);
        out[i * FVM_SWF_SOUND_PCM_BYTES + 1] = static_cast<unsigned char>(sample >> FVM_SWF_SOUND_BYTE_BITS);
    }
}


/* EN: Retain the same discontinuous seek point as the root stream. In a child
 * timeline, forward skips can cross a block that the timeline has yet to admit.
 * RU: Сохранить ту же точку перемотки, что и у корневого потока. Смещение
 * вперёд может зайти в блок, который дочерняя шкала ещё не разрешила. */
void store_mp3_seek(const FVM_SWFStreamSoundSnapshot &snapshot, size_t ordinal, FVM_Object *record)
{
    if (!snapshot.prepared_mp3)
    {
        return;
    }
    FVM_SWFStreamSoundSeekPoint point = {};
    point.struct_size = sizeof(point);
    const FVM_SWFStreamSoundEntry &source = snapshot.blocks[ordinal];
    if (fvm_swf_stream_sound_snapshot_seek_point(&snapshot, source.block.frame, &point) != FVM_OK)
    {
        return; /* Keep continuous playback usable when only the authored seek point is invalid. */
    }
    const FVM_SWFStreamSoundEntry *target = point.block_index < snapshot.blocks.size() ?
        &snapshot.blocks[point.block_index] : 0;
    const size_t frame_bytes = snapshot.info.channels * FVM_SWF_SOUND_PCM_BYTES;
    const size_t current = source.offset / frame_bytes;
    const size_t sample = target ? target->offset / frame_bytes + point.first : snapshot.pcm.size() / snapshot.info.channels;
    if (sample < current)
    {
        record->properties["seek_frame"] = number(target->block.frame);
        record->properties["seek_first"] = number(point.first);
    }
    else if (sample > current)
    {
        record->properties["seek_skip"] = number(sample - current);
    }
}


/* [GC:] EN: Store playable PCM in frame order, retaining phase through explicit empty MP3 blocks.
 * RU: Сохранить PCM по кадрам с сохранением фазы на явных пустых блоках MP3. */
FVM_Result store_segment(FVM_Context *context, FVM_Object *table, const fvm_detail::vector<unsigned char> &source,
    const TimelineStream &stream, size_t first, size_t end, size_t limit, size_t *remaining)
{
    PreparedSegment prepared;
    FVM_Result result = prepare_segment(source, stream, first, end, limit, prepared);
    if (result != FVM_OK)
    {
        return result;
    }
    if (prepared.pcm && prepared.pcm->pcm.empty())
    {
        return FVM_OK; /* An entirely empty segment has no seek position that can produce PCM. */
    }
    if (prepared.pcm && remaining)
    {
        const size_t size = prepared.pcm->pcm.size() * FVM_SWF_SOUND_PCM_BYTES;
        if (size > *remaining)
        {
            return FVM_OUT_OF_MEMORY;
        }
        *remaining -= size;
    }
    fvm_detail::vector<unsigned char> encoded;
    FVM_Object *prior = 0;
    unsigned int last_frame = 0, prior_frame = 0;
    for (size_t i = first; i < end; ++i)
    {
        const TimelineStreamBlock &block = stream.blocks[i];
        if (block.frame != last_frame + 1)
        {
            prior = 0;
        }
        last_frame = block.frame;
        const size_t size = prepared.pcm ? prepared.pcm->blocks[i - first].block.data_size : block.size;
        if (!size && block.format != FVM_SWF_SOUND_STREAM_MP3)
        {
            prior = 0;
            continue;
        }
        const unsigned char *data = source.begin() + block.offset;
        if (prepared.pcm)
        {
            portable_pcm(*prepared.pcm, i - first, encoded);
            data = encoded.begin();
        }
        FVM_Object *record = 0;
        result = fvm_object_create(context, &record);
        if (result != FVM_OK)
        {
            return result;
        }
        if (size)
        {
            result = store_block(context, record, 0, data, size);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else
        {
            record->properties["empty"] = number(1);
        }
        record->properties["format"] = number(prepared.pcm ? FVM_SWF_SOUND_PCM_LE : block.format);
        record->properties["rate"] = number(prepared.pcm ? prepared.pcm->info.sample_rate : block.rate);
        record->properties["bits"] = number(prepared.pcm ? FVM_SWF_SOUND_BITS_16 : block.bits);
        record->properties["channels"] = number(prepared.pcm ? prepared.pcm->info.channels : block.channels);
        record->properties["previous"] = number(prior != 0);
        record->properties["following"] = number(0);
        if (prior)
        {
            prior->properties["following"] = number(1);
            if (prior_frame + 1 != block.frame)
            {
                record->properties["previous_frame"] = number(prior_frame);
            }
        }
        if (prepared.pcm)
        {
            store_mp3_seek(*prepared.pcm, i - first, record);
        }
        table->indexed[block.frame] = object(record);
        prior = record;
        prior_frame = block.frame;
    }
    return FVM_OK;
}
}


/* [GC:] EN/RU: See timeline_stream.hpp. / См. timeline_stream.hpp. */
FVM_Result build_timeline_stream(FVM_Context *context, FVM_Object *frames,
    const fvm_detail::vector<unsigned char> &source, const TimelineStream &stream, size_t *remaining)
{
    if (stream.blocks.empty())
    {
        return FVM_OK;
    }
    FVM_Object *table = 0;
    FVM_Result result = fvm_object_create(context, &table);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t limit = context->runtime->config.memory_limit_bytes ? context->runtime->config.memory_limit_bytes :
        FVM_SWF_DEFAULT_LIMIT;
    for (size_t first = 0; first < stream.blocks.size();)
    {
        size_t end = first + 1;
        while (end < stream.blocks.size() && stream.blocks[end].segment == stream.blocks[first].segment)
        {
            ++end;
        }
        result = store_segment(context, table, source, stream, first, end, limit, remaining);
        if (result != FVM_OK)
        {
            return result;
        }
        first = end;
    }
    if (!table->indexed.empty())
    {
        frames->properties["pcm_stream"] = object(table);
    }
    return FVM_OK;
}
}
