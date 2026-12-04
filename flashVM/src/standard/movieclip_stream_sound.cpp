/* Copyright (c) 2026 bhgv
 * EN: Deliver validated child timeline PCM to an owner-thread audio provider.
 * RU: Доставка проверенного PCM дочерней шкалы поставщику в потоке владельца.
 */
#include "movieclip_sound.hpp"
#include "linked_sound_completion.hpp"
#include "movieclip_storage.hpp"
#include "../swf/retained_bytes.hpp"
#include "../swf/sound_pcm.hpp"
#include <cstring>
#include <new>

namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Borrow an optional private PCM table without running script.
 * RU: Заимствовать необязательную скрытую таблицу PCM без вызова скрипта. */
FVM_Result table(FVM_Context *context, FVM_Object *frames, FVM_Object *&out)
{
    if (!frames || frames->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Properties::const_iterator entry = frames->properties.find("pcm_stream");
    if (entry == frames->properties.end())
    {
        out = 0;
        return FVM_OK;
    }
    if (entry->second.type != FVM_VALUE_OBJECT || !entry->second.object || entry->second.object->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = entry->second.object;
    return FVM_OK;
}


/* EN: Validate a transportable block's geometry and produce bounded S16 samples.
 * RU: Проверить геометрию переносимого блока и получить ограниченный буфер S16. */
FVM_Result decode(FVM_Context *context, FVM_Object *block, unsigned long frame, FVM_ScriptSoundRequest &request,
    fvm_detail::vector<short> &pcm)
{
    unsigned long format = 0, rate = 0, bits = 0, channels = 0, prior = 0, following = 0;
    if (integer_field(block, "format", FVM_SWF_SOUND_FORMAT_LE, format) != FVM_OK ||
        (format != FVM_SWF_SOUND_FORMAT_NATIVE && format != FVM_SWF_SOUND_FORMAT_LE) ||
        integer_field(block, "rate", FVM_SWF_SOUND_MIXER_MAX_RATE, rate) != FVM_OK || rate < FVM_SWF_SOUND_MIXER_MIN_RATE ||
        integer_field(block, "bits", FVM_SWF_SOUND_BITS_16, bits) != FVM_OK ||
        (bits != FVM_SWF_SOUND_BITS_8 && bits != FVM_SWF_SOUND_BITS_16) ||
        integer_field(block, "channels", FVM_SWF_SOUND_STEREO_CHANNELS, channels) != FVM_OK || !channels ||
        integer_field(block, "previous", 1, prior) != FVM_OK || integer_field(block, "following", 1, following) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned long previous_frame = prior ? frame - 1 : 0;
    if (block->properties.find("previous_frame") != block->properties.end() &&
        (!prior || integer_field(block, "previous_frame", previous_frame, previous_frame) != FVM_OK || !previous_frame))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Slots::const_iterator payload = block->indexed.find(0);
    const bool empty = payload == block->indexed.end();
    unsigned long marker = 0;
    if (empty && (integer_field(block, "empty", 1, marker) != FVM_OK || !marker))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t limit = context->runtime->config.memory_limit_bytes ? context->runtime->config.memory_limit_bytes :
        FVM_SWF_DEFAULT_LIMIT;
    fvm_detail::vector<unsigned char> bytes;
    const FVM_Result found = empty ? FVM_OK : fvm_swf::load_block(payload->second, limit, bytes);
    if (found != FVM_OK)
    {
        return found;
    }
    const size_t width = static_cast<size_t>(bits) / FVM_SWF_SOUND_BYTE_BITS;
    if (bytes.size() % (width * channels))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t values = bytes.size() / width;
    if (values > limit / sizeof(short))
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_SWFSoundInfo info = {};
    info.struct_size = sizeof(info);
    info.format = static_cast<unsigned int>(format);
    info.bits_per_sample = static_cast<unsigned int>(bits);
    info.channels = static_cast<unsigned int>(channels);
    info.sample_rate = static_cast<unsigned int>(rate);
    info.sample_count = static_cast<unsigned long>(values / channels);
    info.data = bytes.begin();
    info.data_size = bytes.size();
    pcm.resize(values);
    size_t written = 0;
    const FVM_Result result = empty ? FVM_OK :
        fvm_swf_sound_decode_pcm(info, 0, info.sample_count, pcm.begin(), values, &written);
    if (result != FVM_OK || written != values)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    request.pcm = pcm.begin();
    request.pcm_frames = info.sample_count;
    request.pcm_rate = info.sample_rate;
    request.pcm_channels = info.channels;
    request.stream_open = following;
    request.timeline_previous_frame = static_cast<unsigned int>(previous_frame);
    return FVM_OK;
}


/* EN: Read optional MP3 timing from a retained block and validate it before delivery.
 * RU: Прочитать и проверить необязательную точку перемотки сохранённого блока MP3. */
FVM_Result read_seek(FVM_Object *block, unsigned long frame, FVM_ScriptSoundRequest &request)
{
    unsigned long target = 0, first = 0, skip = 0;
    if (block->properties.find("seek_frame") != block->properties.end() &&
        (integer_field(block, "seek_frame", frame - 1, target) != FVM_OK || !target ||
         integer_field(block, "seek_first", FVM_SWF_SOUND_SIGN_RANGE, first) != FVM_OK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (block->properties.find("seek_skip") != block->properties.end() &&
        (target || integer_field(block, "seek_skip", FVM_SWF_SOUND_SIGN_RANGE, skip) != FVM_OK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    request.timeline_seek_frame = static_cast<unsigned int>(target);
    request.timeline_seek_first = first;
    request.timeline_seek_skip = skip;
    return FVM_OK;
}
}


/* [GC:] EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_clip_pcm_stream_id(FVM_Context *context, FVM_Object *clip, unsigned long *out)
{
    try
    {
        FVM_Object *data = 0, *frames = 0, *stream = 0;
        if (!context || !clip || clip->owner != context || !out || state(clip, data) != FVM_OK ||
            private_object(data, "frames", frames) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = table(context, frames, stream);
        if (result == FVM_OK)
        {
            *out = stream ? stream->sound_scope : 0;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_clip_pcm_sprite_streams(FVM_Object *clip, int *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Object *data = 0, *library = 0;
        FVM_Value present;
        *out = state(clip, data) == FVM_OK && private_object(data, "library", library) == FVM_OK && library &&
            field(library, "pcm_sprite_streams", present) == FVM_OK && present.type == FVM_VALUE_BOOLEAN && present.boolean;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See script_sound.h. / См. script_sound.h. */
extern "C" FVM_Result fvm_clip_pcm_seek_voice(FVM_Context *context, FVM_Object *clip, unsigned int selected,
    const FVM_ScriptSoundRequest *request, size_t budget, FVM_SWFSoundVoice **out)
{
    if (!request || !request->timeline_seek_frame || request->timeline_seek_frame >= selected ||
        (request->pcm_frames && !request->pcm) || !request->pcm_channels ||
        request->pcm_channels > FVM_SWF_SOUND_STEREO_CHANNELS || !clip || clip->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Object *data = 0, *frames = 0, *stream = 0;
        if (state(clip, data) != FVM_OK || private_object(data, "frames", frames) != FVM_OK ||
            table(context, frames, stream) != FVM_OK || !stream || stream->sound_scope != request->timeline_source)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned int channels = request->pcm_channels;
        const size_t frame_bytes = channels * sizeof(short);
        const size_t capacity = budget / frame_bytes;
        if (request->pcm_frames > capacity || stream->indexed.find(request->timeline_seek_frame) == stream->indexed.end())
        {
            return request->pcm_frames > capacity ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT;
        }
        fvm_detail::vector<short> prefix, samples;
        size_t used = 0;
        for (unsigned int frame = request->timeline_seek_frame; frame < selected; ++frame)
        {
            const Slots::const_iterator entry = stream->indexed.find(frame);
            if (entry == stream->indexed.end())
            {
                continue; /* Empty packets have no retained samples. */
            }
            const FVM_Value &value = entry->second;
            if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_ScriptSoundRequest prior = {};
            const FVM_Result result = decode(context, value.object, frame, prior, samples);
            if (result != FVM_OK)
            {
                return result;
            }
            const size_t first = frame == request->timeline_seek_frame ? request->timeline_seek_first : 0;
            if (prior.pcm_rate != request->pcm_rate || prior.pcm_channels != channels || first > prior.pcm_frames ||
                prior.pcm_frames - first > FVM_SWF_SOUND_SIGN_RANGE - used)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const size_t count = prior.pcm_frames - first;
            if (!count)
            {
                continue;
            }
            if (count > capacity - request->pcm_frames - used)
            {
                return FVM_OUT_OF_MEMORY;
            }
            prefix.resize((used + count) * channels);
            std::memcpy(prefix.begin() + used * channels, prior.pcm + first * channels, count * frame_bytes);
            used += count;
        }
        prefix.resize((used + request->pcm_frames) * channels);
        if (request->pcm_frames)
        {
            std::memcpy(prefix.begin() + used * channels, request->pcm, request->pcm_frames * frame_bytes);
        }
        FVM_ScriptSoundRequest start = *request;
        start.pcm = prefix.begin();
        start.pcm_frames += used;
        return fvm_script_sound_open(context, &start, budget, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See movieclip_sound.hpp. / См. movieclip_sound.hpp. */
FVM_Result fvm_movieclip_stream_run(FVM_Context *context, FVM_Object *clip, FVM_Object *frames, unsigned long frame)
{
    if (!context->script_sound_callback)
    {
        return FVM_OK;
    }
    FVM_Object *stream = 0;
    const FVM_Result found = table(context, frames, stream);
    if (found != FVM_OK || !stream)
    {
        return found;
    }
    const Slots::const_iterator entry = stream->indexed.find(frame);
    if (entry == stream->indexed.end())
    {
        return FVM_OK;
    }
    if (entry->second.type != FVM_VALUE_OBJECT || !entry->second.object || entry->second.object->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ScriptSoundRequest request = {};
        fvm_detail::vector<short> pcm;
        FVM_Result result = decode(context, entry->second.object, frame, request, pcm);
        if (result == FVM_OK)
        {
            result = read_seek(entry->second.object, frame, request);
        }
        if (result == FVM_OK)
        {
            result = fvm_clip_sound_profile(context, clip, &request);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (!stream->sound_scope)
        {
            if (context->script_sound_sequence == FVM_SCRIPT_SOUND_MAX_TICKET)
            {
                return FVM_OUT_OF_MEMORY;
            }
            stream->sound_scope = ++context->script_sound_sequence;
        }
        request.operation = FVM_SCRIPT_SOUND_TIMELINE;
        request.instance = request.scope;
        request.plays = 1;
        request.timeline_source = stream->sound_scope;
        return fvm_linked_sound_deliver(context, clip, request);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
