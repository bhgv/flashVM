/* Copyright (c) 2026 bhgv
 * EN: Owner-mailbox boundary for an initialized enhanced microphone adapter.
 * RU: Граница обмена с инициализированным адаптером enhanced microphone.
 */

namespace
{

/* EN: Validate before mutating either the mailbox or confirmed state.
 * RU: Проверить параметры до изменения запроса или подтверждённого состояния. */
bool enhanced_valid(unsigned int modes, const FVM_MicrophoneEnhancedOptions *options)
{
    return options && options->struct_size == sizeof(*options) &&
        options->mode >= FVM_MIC_ENHANCED_OFF && options->mode <= FVM_MIC_ENHANCED_SPEAKER_MUTE &&
        (modes & (1U << options->mode)) != 0 &&
        (options->echo_path_ms == 128 || options->echo_path_ms == 256) &&
        (options->non_linear_processing == 0 || options->non_linear_processing == 1) &&
        options->is_voice_detected >= -1 && options->is_voice_detected <= 1;
}


/* EN: Compare values, not structure padding. / RU: Сравнить значения, а не заполнение структуры. */
bool enhanced_equal(const FVM_MicrophoneEnhancedOptions &a, const FVM_MicrophoneEnhancedOptions &b)
{
    return a.mode == b.mode && a.echo_path_ms == b.echo_path_ms &&
        a.non_linear_processing == b.non_linear_processing && a.is_voice_detected == b.is_voice_detected;
}


/* EN: Guest calls are allowed during execution, but not during teardown/GC.
 * RU: Вызовы гостя допустимы при выполнении, но не при уничтожении/GC. */
bool enhanced_live(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting && !context->gc_releasing;
}

}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_enhanced_init(FVM_MicrophoneEnhancedOptions *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out->struct_size = sizeof(*out);
    out->mode = FVM_MIC_ENHANCED_FULL_DUPLEX;
    out->echo_path_ms = 128;
    out->non_linear_processing = 1;
    out->is_voice_detected = -1;
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_enhanced_adapter(FVM_Context *context,
    unsigned int modes, const FVM_MicrophoneEnhancedOptions *effective)
{
    if (!available(context) || (modes & ~FVM_MIC_ENHANCED_MODE_ALL) ||
        (modes ? (!(modes & ~FVM_MIC_ENHANCED_MODE_OFF) || !enhanced_valid(modes, effective)) : effective != 0))
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *source = state(context, context->avm1_microphone);
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    source->enhanced_modes = modes;
    source->enhanced_ticket = 0;
    source->enhanced_pending = false;
    source->echo_gain = 1;
    if (effective)
    {
        source->enhanced_effective = *effective;
    }
    else
    {
        fvm_avm1_microphone_enhanced_init(&source->enhanced_effective);
    }
    source->enhanced_requested = source->enhanced_effective;
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_enhanced_read(FVM_Context *context,
    FVM_Object *microphone, FVM_MicrophoneEnhancedOptions *out)
{
    if (!enhanced_live(context) || !out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (microphone != context->avm1_microphone)
    {
        return FVM_NOT_FOUND;
    }
    const State *source = state(context, microphone);
    if (!source || !source->enhanced_modes)
    {
        return FVM_NOT_FOUND;
    }
    *out = source->enhanced_effective;
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_enhanced_request(FVM_Context *context,
    FVM_Object *microphone, const FVM_MicrophoneEnhancedOptions *requested)
{
    if (!enhanced_live(context) || !requested || requested->struct_size != sizeof(*requested))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (microphone != context->avm1_microphone)
    {
        return FVM_NOT_FOUND;
    }
    State *source = state(context, microphone);
    if (!source || !source->enhanced_modes)
    {
        return FVM_NOT_FOUND;
    }
    if (!enhanced_valid(source->enhanced_modes, requested))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (enhanced_equal(source->enhanced_ticket ? source->enhanced_requested : source->enhanced_effective, *requested))
    {
        return FVM_OK;
    }
    /* EN: Never wrap a ticket: a late device response could otherwise match.
     * RU: Не допускать переполнения ticket: поздний ответ мог бы совпасть. */
    if (context->microphone_enhanced_sequence == ULONG_MAX)
    {
        return FVM_ERROR;
    }
    source->enhanced_requested = *requested;
    source->enhanced_ticket = ++context->microphone_enhanced_sequence;
    source->enhanced_pending = true;
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_enhanced_take(FVM_Context *context,
    unsigned long *ticket, FVM_MicrophoneEnhancedOptions *requested)
{
    if (!available(context) || !ticket || !requested || requested->struct_size != sizeof(*requested))
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *source = state(context, context->avm1_microphone);
    if (!source || !source->enhanced_pending)
    {
        return FVM_NOT_FOUND;
    }
    *ticket = source->enhanced_ticket;
    *requested = source->enhanced_requested;
    source->enhanced_pending = false;
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_enhanced_complete(FVM_Context *context,
    unsigned long ticket, const FVM_MicrophoneEnhancedOptions *effective)
{
    if (!available(context) || !ticket)
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *source = state(context, context->avm1_microphone);
    if (!source || source->enhanced_ticket != ticket || source->enhanced_pending)
    {
        return FVM_NOT_FOUND;
    }
    if (effective && !enhanced_valid(source->enhanced_modes, effective))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (effective)
    {
        source->enhanced_effective = *effective;
        source->echo_gain = 1;
    }
    source->enhanced_ticket = 0;
    return FVM_OK;
}


/* EN/RU: See flashvm/avm1_microphone.h. / См. flashvm/avm1_microphone.h. */
extern "C" FVM_Result fvm_avm1_microphone_enhanced_report_voice(FVM_Context *context,
    int detected)
{
    if (!available(context) || detected < -1 || detected > 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *source = state(context, context->avm1_microphone);
    if (!source || !source->enhanced_modes)
    {
        return FVM_NOT_FOUND;
    }
    source->enhanced_effective.is_voice_detected = detected;
    return FVM_OK;
}
