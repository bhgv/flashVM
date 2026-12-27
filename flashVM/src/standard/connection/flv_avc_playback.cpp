/* Copyright (c) 2026 bhgv
 * EN: Index FLV AVC packets in decode order and present by the decoded PTS.
 * RU: Индексировать AVC FLV в порядке декодирования, показывать по PTS кадра.
 */
#include "flv_playback.hpp"
#include "flv_playback_constants.h"
#include "../../multimedia/video/avc_decoder.hpp"
#include "../../core/execution_work_scope.hpp"
#include <cstring>

FVM_FLVAVCState::FVM_FLVAVCState() : config_offset(0), config_size(0), nal_length(0),
    last_presentation(FVM_AVC_PTS_MIN), picture_time(0), eos(false), final(false),
    pending_picture(false), need_input(true), draining(false), drained(false), caught_up(false)
{
}


/* EN: Return to the unconfigured source state. / RU: Вернуться к состоянию без источника. */
void FVM_FLVAVCState::reset()
{
    config_offset = config_size = 0;
    nal_length = 0;
    last_presentation = FVM_AVC_PTS_MIN;
    eos = final = false;
    fvm_detail::vector<size_t>().swap(keys);
    reset_decoder();
}


/* EN: Clear only the decoding state, preserving the retained source index.
 * RU: Сбросить лишь состояние декодирования, сохранить индекс источника. */
void FVM_FLVAVCState::reset_decoder()
{
    picture_time = 0;
    pending_picture = draining = drained = caught_up = false;
    need_input = true;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
FVM_Result FVM_FLVPlayback::append_avc(const unsigned char *body, size_t offset,
                                      size_t size, unsigned long dts, unsigned int kind)
{
    if ((codec && codec != FVM_FLV_AVC_CODEC) || !fvm_avc_decoder_has())
    {
        return FVM_UNSUPPORTED;
    }
    if (kind < FVM_FLV_KEYFRAME || kind > FVM_FLV_DISPOSABLE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_FLVAVCPacket packet;
    FVM_Result result = fvm_flv_avc_packet(body + offset, size, &packet);
    if (result != FVM_OK)
    {
        return result;
    }
    if (packet.kind == FVM_FLV_AVC_CONFIGURATION)
    {
        unsigned int prefix;
        result = fvm_flv_avc_configuration(packet.data, packet.size, &prefix);
        if (result != FVM_OK)
        {
            return result;
        }
        if (kind != FVM_FLV_KEYFRAME || avc.eos)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (avc.config_size)
        {
            /* EN: Do not silently reuse the wrong configuration after a stream switch.
             * RU: Не переиспользовать неверную конфигурацию после смены потока. */
            return packet.size == avc.config_size &&
                !std::memcmp(body + avc.config_offset, packet.data, packet.size) ? FVM_OK : FVM_UNSUPPORTED;
        }
        codec = FVM_FLV_AVC_CODEC;
        avc.config_offset = static_cast<size_t>(packet.data - body);
        avc.config_size = packet.size;
        avc.nal_length = prefix;
        return FVM_OK;
    }
    if (!avc.config_size || avc.eos)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (packet.kind == FVM_FLV_AVC_END)
    {
        avc.eos = true;
        return FVM_OK;
    }

    int idr;
    result = fvm_flv_avc_access_unit(packet.data, packet.size, avc.nal_length, &idr);
    if (result != FVM_OK)
    {
        return result;
    }
    const bool key = kind == FVM_FLV_KEYFRAME;
    const double pts = static_cast<double>(dts) + packet.composition_ms;
    if ((key && !idr) || (!key && frames.empty()))
    {
        return FVM_UNSUPPORTED; /* Seek currently requires independent IDR access units. */
    }
    if ((!frames.empty() && dts < frames.back().time) ||
        (key && !avc.keys.empty() && pts < frames[avc.keys.back()].presentation))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t index = frames.size();
    const FVM_FLVFrame frame = {static_cast<size_t>(packet.data - body), packet.size,
        key ? index : frames.back().key, dts, pts};
    frames.push_back(frame);
    if (key)
    {
        avc.keys.push_back(index);
    }
    if (pts > avc.last_presentation)
    {
        avc.last_presentation = pts;
    }
    return FVM_OK;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
double FVM_FLVPlayback::seek_avc(double time_ms)
{
    size_t begin = 0, end = avc.keys.size();
    const double absolute = origin + time_ms;
    while (begin < end)
    {
        const size_t middle = begin + (end - begin) / 2;
        if (frames[avc.keys[middle]].presentation <= absolute)
        {
            begin = middle + 1;
        }
        else
        {
            end = middle;
        }
    }
    next = begin ? avc.keys[begin - 1] : 0;
    const double position = begin ? frames[next].presentation - origin : time_ms;
    const double clamped = position > 0 ? position : 0;
    clear_frame = !begin && !pixels.empty();
    fvm_video_decoder_destroy(decoder);
    decoder = 0;
    avc.reset_decoder();
    audio.seek(clamped, origin);
    return clamped;
}


/* EN/RU: See flv_playback.hpp. / См. flv_playback.hpp. */
FVM_Result FVM_FLVPlayback::advance_avc(FVM_Context *context, double time_ms, bool &changed)
{
    const double absolute = time_ms + origin;
    if (!decoder)
    {
        const FVM_Result opened = fvm_avc_decoder_create(bytes.begin() + avc.config_offset,
            avc.config_size, &decoder);
        if (opened != FVM_OK)
        {
            return opened;
        }
    }
    avc.caught_up = false;
    FVM_ExecutionWorkScope work(context);
    for (unsigned int i = 0; i < FVM_FLV_FRAMES_PER_POLL; ++i)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (avc.pending_picture)
        {
            if (avc.picture_time > absolute)
            {
                if (clear_frame)
                {
                    pixels.clear();
                    clear_frame = false;
                    changed = true;
                }
                avc.caught_up = true;
                break;
            }
            result = fvm_video_decoder_extent(decoder, width, height);
            if (result == FVM_OK)
            {
                result = fvm_video_decoder_pixels(decoder, pixels);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            avc.pending_picture = clear_frame = false;
            changed = true;
        }
        else if (avc.drained)
        {
            avc.caught_up = true;
            break;
        }
        else if (avc.need_input)
        {
            if (next < frames.size())
            {
                const FVM_FLVFrame &frame = frames[next];
                result = fvm_avc_decoder_send(decoder, bytes.begin() + frame.offset,
                    frame.size, frame.time, frame.presentation, frame.key == next);
                if (result == FVM_OK)
                {
                    ++next;
                }
            }
            else if (!avc.final && !avc.eos)
            {
                avc.caught_up = true;
                break;
            }
            else if (!avc.draining)
            {
                result = fvm_avc_decoder_send(decoder, 0, 0, 0, 0, false);
                avc.draining = result == FVM_OK;
            }
            else
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (result != FVM_OK)
            {
                return result;
            }
            avc.need_input = false;
        }
        else
        {
            FVM_AVCReceive state;
            result = fvm_avc_decoder_receive(decoder, state, avc.picture_time);
            if (result != FVM_OK)
            {
                return result;
            }
            avc.need_input = state == FVM_AVC_NEEDS_INPUT;
            avc.drained = state == FVM_AVC_DRAINED;
            avc.pending_picture = state == FVM_AVC_PICTURE;
            if (avc.pending_picture && decoded_frames < FVM_FLV_DECODED_FRAMES_MAX)
            {
                ++decoded_frames;
            }
        }
    }
    return FVM_OK;
}
