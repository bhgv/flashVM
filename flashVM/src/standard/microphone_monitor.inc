/* Copyright (c) 2026 bhgv
 * EN: Route granted microphone samples to an independent local progressive voice.
 * RU: Направить разрешённый захват микрофона в отдельный локальный потоковый голос.
 */
namespace
{


/* [GC:] EN: AVM1 setLoopBack([enable=true]) shares the native monitor with
 * AVM2. Validate the receiver and coerce the optional argument; leave the
 * remote publication unchanged. No device I/O inside this callback.
 * RU: AVM1 setLoopBack([enable=true]) использует монитор AVM2. Проверить
 * получателя, привести необязательный аргумент; не менять публикацию.
 * Callback не выполняет I/O устройства. */
FVM_Result set_loopback(FVM_Context *context, FVM_Object *self, unsigned int count,
    const FVM_Value *args, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (!state(context, self))
    {
        return FVM_OK;
    }
    FVM_Value enabled;
    fvm_value_boolean(&enabled, true);
    const FVM_Result result = count ? fvm_exec_to_boolean(context, args, &enabled) : FVM_OK;
    return result == FVM_OK ? fvm_microphone::set_monitor(*self, enabled.boolean != 0) : result;
}


/* EN: Copy local volume and stereo routing without modifying the captured mono block.
 * RU: Скопировать локальную громкость и стереоматрицу, сохраняя исходный моноблок. */
void monitor_gains(const double *profile, FVM_ScriptSoundRequest &request)
{
    request.has_effective_gains = 1;
    for (unsigned int i = 0; i < FVM_SCRIPT_SOUND_MATRIX_SIZE; ++i)
    {
        const double gain = profile[0] * profile[i + 1];
        request.effective_gains[i] = gain >= -DBL_MAX && gain <= DBL_MAX ? gain : 0;
    }
}


/* [GC:] EN: Retire just this source's voice on mute, rate change or release.
 * RU: Остановить только голос источника при отключении, смене частоты или отзыве. */
FVM_Result stop_monitor(FVM_Context *context, State &source)
{
    if (!source.voice)
    {
        return FVM_OK;
    }
    FVM_ScriptSoundRequest command = {};
    command.operation = FVM_SCRIPT_SOUND_STOP;
    command.instance = source.voice;
    const FVM_Result result = fvm_linked_sound_deliver(context, context->swf_root, command);
    if (result == FVM_OK || result == FVM_NOT_FOUND)
    {
        source.voice = 0;
        return FVM_OK;
    }
    return result;
}


/* [GC:] EN: Start or append gain-adjusted mono PCM. The provider owns its copy
 * and compacts consumed samples. Losing a voice to stopAll cancels monitoring.
 * RU: Начать или продолжить моно PCM после усиления. Поставщик владеет копией
 * и удаляет отыгранные отсчёты. Удаление голоса через stopAll завершает прослушивание. */
FVM_Result monitor_pcm(FVM_Context *context, State &source, const short *samples, size_t count)
{
    if (!source.monitor || !context->script_sound_progressive || !count)
    {
        return FVM_OK;
    }
    if (!source.voice && context->script_sound_sequence == FVM_SCRIPT_SOUND_MAX_TICKET)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_ScriptSoundRequest command = {};
    command.operation = source.voice ? FVM_SCRIPT_SOUND_APPEND : FVM_SCRIPT_SOUND_START;
    command.instance = source.voice ? source.voice : ++context->script_sound_sequence;
    command.plays = 1;
    command.stream_open = 1;
    command.compact_pcm = 1;
    command.pcm = samples;
    command.pcm_frames = count;
    command.pcm_channels = 1;
    command.pcm_rate = source.hz;
    monitor_gains(source.profile, command);
    const FVM_Result result = fvm_linked_sound_deliver(context, context->swf_root, command);
    if (result == FVM_NOT_FOUND)
    {
        source.voice = 0;
        source.monitor = false;
        return FVM_OK;
    }
    if (result == FVM_OK)
    {
        source.voice = command.instance;
    }
    return result;
}
}

namespace fvm_microphone
{


/* [GC:] EN/RU: See microphone.hpp. / См. microphone.hpp. */
FVM_Result set_monitor(FVM_Object &microphone, bool enable)
{
    FVM_Context *context = microphone.owner;
    State *source = state(context, &microphone);
    if (!source || context->avm1_microphone != &microphone)
    {
        return FVM_OK;
    }
    const FVM_Result result = enable ? FVM_OK : stop_monitor(context, *source);
    if (result == FVM_OK)
    {
        source->monitor = enable;
    }
    return result;
}


/* [GC:] EN/RU: See microphone.hpp. / См. microphone.hpp. */
void reset_monitor(FVM_Context *context)
{
    if (State *source = state(context, context->avm1_microphone))
    {
        if (!context->destroying)
        {
            stop_monitor(context, *source);
        }
        source->monitor = false;
        source->voice = 0;
    }
}


/* [GC:] EN/RU: See microphone.hpp. / См. microphone.hpp. */
FVM_Result monitor_transform(FVM_Object &microphone, double *profile, bool write)
{
    FVM_Context *context = microphone.owner;
    State *source = state(context, &microphone);
    if (!source)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!write)
    {
        std::memcpy(profile, source->profile, sizeof(source->profile));
        return FVM_OK;
    }
    if (source->voice)
    {
        FVM_ScriptSoundRequest command = {};
        command.operation = FVM_SCRIPT_SOUND_TRANSFORM;
        command.instance = source->voice;
        monitor_gains(profile, command);
        const FVM_Result result = fvm_linked_sound_deliver(context, context->swf_root, command);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    std::memcpy(source->profile, profile, sizeof(source->profile));
    return FVM_OK;
}
}
