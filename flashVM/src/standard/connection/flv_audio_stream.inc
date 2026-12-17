/* Copyright (c) 2026 bhgv
 * EN: Refill one FLV voice while preserving mixer phase across decoded packets.
 * RU: Пополнять один голос FLV с сохранением фазы микшера между пакетами.
 */


/* [GC:] EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::play_stream(FVM_Context *context, FVM_Object *root, size_t cursor, size_t boundary, bool complete)
{
    FVM_ScriptSoundRequest request;
    std::memset(&request, 0, sizeof(request));
    request.instance = instance_;
    const size_t tolerance = rate_ / FVM_FLV_AUDIO_SYNC_DIVISOR;
    const bool waiting_at_boundary = !complete && cursor >= boundary;
    size_t mixed = scheduled_;
    if (active_)
    {
        request.operation = FVM_SCRIPT_SOUND_POSITION;
        request.seconds = -1;
        const FVM_Result result = fvm_linked_sound_deliver(context, root, request);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!(request.seconds >= 0))
        {
            active_ = stream_open_ = false;
        }
        else
        {
            if (!stream_open_)
            {
                return FVM_OK;
            }
            const double played = request.seconds * rate_ + 0.5;
            if (played < scheduled_ - voice_first_)
            {
                mixed = voice_first_ + static_cast<size_t>(played);
            }
            if (mixed == scheduled_ && !waiting_at_boundary && cursor > scheduled_ &&
                cursor - scheduled_ > tolerance)
            {
                const FVM_Result stopped = stop(context, root);
                if (stopped != FVM_OK)
                {
                    return stopped;
                }
            }
        }
    }
    if (!active_)
    {
        if (!waiting_at_boundary && cursor > scheduled_ && cursor - scheduled_ > tolerance)
        {
            scheduled_ = cursor < boundary ? cursor : boundary;
        }
        else if (scheduled_ > cursor && scheduled_ - cursor > tolerance)
        {
            return FVM_OK;
        }
        mixed = scheduled_;
    }
    if (scheduled_ >= boundary && !(active_ && complete))
    {
        return FVM_OK;
    }
    const size_t low = rate_ / FVM_FLV_AUDIO_LIVE_SLICE_DIVISOR;
    if (active_ && scheduled_ - mixed >= low && !(complete && scheduled_ >= boundary))
    {
        return FVM_OK;
    }
    const size_t lead = rate_ / FVM_FLV_AUDIO_LOOKAHEAD_DIVISOR;
    const size_t target = mixed >= boundary || boundary - mixed < lead ? boundary : mixed + lead;
    if (target <= scheduled_ && !(active_ && complete))
    {
        return FVM_OK;
    }
    const size_t appended = target > scheduled_ ? target - scheduled_ : 0;
    request.operation = active_ ? FVM_SCRIPT_SOUND_APPEND : FVM_SCRIPT_SOUND_START;
    request.seconds = 0;
    request.plays = 1;
    request.volume = FVM_SCRIPT_SOUND_GAIN_MAX;
    request.transform[FVM_SCRIPT_SOUND_LL] = request.transform[FVM_SCRIPT_SOUND_RR] = FVM_SCRIPT_SOUND_GAIN_MAX;
    route(request);
    request.pcm = appended ? pcm_.begin() + scheduled_ * channels_ : 0;
    request.pcm_frames = appended;
    request.pcm_rate = rate_;
    request.pcm_channels = channels_;
    request.stream_open = !complete || scheduled_ + appended < boundary;
    request.compact_pcm = 1;
    const FVM_Result result = fvm_linked_sound_deliver(context, root, request);
    if (result == FVM_NOT_FOUND && active_)
    {
        active_ = stream_open_ = false; /* Mixer cancellation raced with the owner's refilling request. */
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (!active_)
    {
        voice_first_ = scheduled_;
    }
    scheduled_ += appended;
    active_ = true;
    stream_open_ = request.stream_open != 0;
    return FVM_OK;
}
