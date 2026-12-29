/* Copyright (c) 2026 bhgv
 * EN: Apply microphone controls and hand one timestamped PCM block to RTMP publication.
 * RU: Применять параметры микрофона и передавать блок PCM с меткой времени в RTMP.
 */


/* [GC:] EN: Stage the name and optional movie permission before publishing the
 * new device in context. Old-source callbacks see the replacement's final scope.
 * RU: До публикации в context подготовить имя и разрешение movie. Обработчики
 * прежнего источника уже видят окончательные ограничения нового. */
static FVM_Result register_microphone(FVM_Context *context, FVM_Object *movie, const char *label)
{
    if (!available(context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        fvm_detail::string url;
        const FVM_Result permission = fvm_capture::permission(context, movie, url);
        if (permission != FVM_OK)
        {
            return permission;
        }
        FVM_Object *next = 0;
        if (label)
        {
            const size_t size = std::strlen(label);
            if (!size || size > FVM_AVM1_MICROPHONE_NAME_MAX_BYTES || fvm_utf8_validate(label, size, 0) != FVM_UTF8_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Object *base = prototype(context);
            if (!base)
            {
                return FVM_NOT_FOUND;
            }
            FVM_Value name_value;
            FVM_Result result = fvm_value_string_bytes(&name_value, label, size);
            result = fvm_native_result(context, result, &name_value);
            if (result == FVM_OK)
            {
                result = create(context, base, name_value, &next);
            }
            if (result != FVM_OK)
            {
                return result;
            }
            state(context, next)->url.swap(url);
        }
        FVM_Object *previous = context->avm1_microphone;
        FVM_ObjectRootScope root(context, previous);
        fvm_microphone::reset_monitor(context);
        context->avm1_microphone = next;
        if (State *old = state(context, previous))
        {
            fvm_net::revoke_microphone(context, previous);
            fvm_gc_unpin(context, previous);
            old->level = -1;
            old->enhanced_modes = 0;
            old->enhanced_ticket = 0;
            old->enhanced_pending = false;
            delete old->spectral;
            old->spectral = 0;
            return notify(context, previous, *old, true, false);
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_set_microphone_source(FVM_Context *context, const char *label)
{
    return register_microphone(context, 0, label);
}


/* [GC:] EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm2_set_microphone_source_for_movie(FVM_Context *context,
    FVM_Object *movie, const char *name)
{
    return movie && name ? register_microphone(context, movie, name) : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_rate(FVM_Context *context, unsigned int *out)
{
    if (!available(context) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *microphone = context->avm1_microphone;
    const State *source = state(context, microphone);
    *out = source && ((source->monitor && context->script_sound_progressive) ||
        fvm_net::uses_microphone(context, microphone)) ? source->hz : 0;
    return FVM_OK;
}

/* [GC:] EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_frame(FVM_Context *context, const FVM_MediaFrame *frame)
{
    return fvm_microphone_echo_frame(context, frame, 0);
}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_echo_requested(FVM_Context *context, int *out)
{
    if (!available(context) || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const State *source = state(context, context->avm1_microphone);
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    *out = source->echo ? 1 : 0;
    return FVM_OK;
}


/* [GC:] EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_frame_with_reference(FVM_Context *context,
    const FVM_MediaFrame *frame, const short *reference, size_t count)
{
    if (!available(context) || count > FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES ||
        (count && (!reference || !frame)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!state(context, context->avm1_microphone))
    {
        return FVM_NOT_FOUND;
    }
    if (!count)
    {
        return fvm_microphone_echo_frame(context, frame, 0);
    }
    FVM_MicrophoneReference snapshot;
    snapshot.count = count;
    std::memcpy(snapshot.samples, reference, count * sizeof(short));
    return fvm_microphone_echo_frame(context, frame, &snapshot);
}


/* [GC:] EN/RU: See microphone_echo.h. / См. microphone_echo.h. */
extern "C" int fvm_microphone_echo_enabled(FVM_Context *context)
{
    const State *source = available(context) ? state(context, context->avm1_microphone) : 0;
    return source && legacy_echo_enabled(*source);
}


/* [GC:] EN/RU: See microphone_echo.h. / См. microphone_echo.h. */
extern "C" FVM_Result fvm_microphone_echo_frame(FVM_Context *context, const FVM_MediaFrame *frame,
    const FVM_MicrophoneReference *reference)
{
    if (!available(context))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *microphone = context->avm1_microphone;
    State *source = state(context, microphone);
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    if (frame && (!fvm_media_frame_valid(frame, FVM_MEDIA_AUDIO) || frame->channels != 1 ||
        frame->samples > FVM_AVM1_MICROPHONE_MAX_SAMPLES || frame->sample_rate != source->hz ||
        frame->size != frame->samples * sizeof(short) || (frame->has_timestamp &&
         !(frame->seconds >= 0 && frame->seconds < std::numeric_limits<double>::max() / milliseconds))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_ObjectRootScope root(context, microphone);
        if (!frame)
        {
            const FVM_Result stopped = stop_monitor(context, *source);
            if (stopped != FVM_OK)
            {
                return stopped;
            }
            source->level = -1;
            source->echo_gain = 1;
            if (source->spectral)
            {
                source->spectral->reset();
            }
            return notify(context, microphone, *source, true, false);
        }
        if (!(source->monitor && context->script_sound_progressive) && !fvm_net::uses_microphone(context, microphone))
        {
            if (source->spectral)
            {
                source->spectral->reset();
            }
            return FVM_OK;
        }
        short samples[FVM_AVM1_MICROPHONE_MAX_SAMPLES];
        const double duration = frame->samples * milliseconds / frame->sample_rate;
        const double received = fvm_net::clock();
        const double start = frame->has_timestamp ? frame->seconds * milliseconds :
            received > duration ? received - duration : 0;
        const double end = start + duration;
        source->level = adjusted(*frame, *source, reference, samples);
        if (source->spectral)
        {
            source->level = source->spectral->process(samples, frame->samples) * max_level / -s16_min;
        }
        const bool loud = source->silence == 0 || source->level > source->silence;
        if (loud)
        {
            source->last_loud = end;
        }
        const bool active = loud || (source->active && end - source->last_loud < source->timeout);
        const FVM_Result result = notify(context, microphone, *source, false, active);
        if (result != FVM_OK || frame->sample_rate != source->hz || microphone != context->avm1_microphone)
        {
            return result;
        }
        const FVM_Result sent = fvm_net::publish_pcm(context, microphone, samples, frame->samples, frame->sample_rate, start);
        return sent == FVM_OK ? monitor_pcm(context, *source, samples, frame->samples) : sent;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}

#include "microphone_spectral_api.inc"
