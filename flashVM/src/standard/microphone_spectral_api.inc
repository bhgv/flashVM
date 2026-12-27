/* Copyright (c) 2026 bhgv
 * EN: Host-only spectral isolation control for the current capture grant.
 * RU: Управление спектральным разделением текущего разрешения только у хоста.
 */


/* EN/RU: See flashvm/microphone_spectral.h. / См. flashvm/microphone_spectral.h. */
extern "C" FVM_Result fvm_avm1_microphone_set_spectral_mode(FVM_Context *context, unsigned int mode)
{
    if (!available(context) || (mode != FVM_MICROPHONE_SPECTRAL_OFF &&
        mode != FVM_MICROPHONE_SPECTRAL_5_TO_3))
    {
        return FVM_INVALID_ARGUMENT;
    }
    State *source = state(context, context->avm1_microphone);
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    if (mode == FVM_MICROPHONE_SPECTRAL_OFF)
    {
        delete source->spectral;
        source->spectral = 0;
        return FVM_OK;
    }
    if (source->spectral)
    {
        return FVM_OK; /* EN/RU: No reset on repeated write / Без сброса при повторе. */
    }
    const unsigned long limit = context->runtime->config.memory_limit_bytes;
    if (limit && limit < sizeof(FVM_MicrophoneSpectral))
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_MicrophoneSpectral *filter = new (std::nothrow) FVM_MicrophoneSpectral(context->runtime->acceleration_backend, context->runtime->compute);
    if (!filter)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!filter->configure(source->hz))
    {
        delete filter;
        return FVM_ERROR;
    }
    source->spectral = filter;
    return FVM_OK;
}


/* EN/RU: See flashvm/microphone_spectral.h. / См. flashvm/microphone_spectral.h. */
extern "C" FVM_Result fvm_avm1_microphone_get_spectral_mode(FVM_Context *context,
    unsigned int *mode, unsigned int *latency_samples)
{
    if (!available(context) || !mode || !latency_samples || mode == latency_samples)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const State *source = state(context, context->avm1_microphone);
    if (!source)
    {
        return FVM_NOT_FOUND;
    }
    *mode = source->spectral ? FVM_MICROPHONE_SPECTRAL_5_TO_3 : FVM_MICROPHONE_SPECTRAL_OFF;
    *latency_samples = source->spectral ? source->spectral->latency() : 0;
    return FVM_OK;
}
