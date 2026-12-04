/* Copyright (c) 2026 bhgv
 * EN: Coordinate the progressive Sound reservoir and one independently owned mixer voice.
 * RU: Согласовать состояние декодера Sound с одним независимо владеющим голосом микшера.
 */


/* [GC:] EN: Open one progressive voice or transfer its newly decoded suffix.
 * A missing native voice means an earlier stop cancelled output, while loading remains valid.
 * RU: Открыть потоковый голос или передать добавленные сэмплы. Если голос уже
 * отсутствует после остановки, продолжить загрузку без воспроизведения. */
FVM_Result submit(Source &source, FVM_Object *self, FVM_Object *state, FVM_Object *data, bool final)
{
    const FVM_Value &autoplay = data->properties[autoplay_key];
    if (autoplay.type != FVM_VALUE_BOOLEAN || !autoplay.boolean)
    {
        return FVM_OK;
    }
    const size_t values = source.pcm.samples.size() - source.submitted;
    if (!values && (!final || !source.playing))
    {
        return FVM_OK;
    }

    FVM_ScriptSoundRequest request = {};
    request.operation = source.playing ? FVM_SCRIPT_SOUND_APPEND : FVM_SCRIPT_SOUND_START;
    request.instance = static_cast<unsigned long>(state->indexed[INSTANCE].number);
    request.plays = 1;
    request.stream_open = !final;
    if (values)
    {
        request.pcm = source.pcm.samples.begin() + source.submitted;
        request.pcm_frames = values / source.pcm.channels;
        request.pcm_rate = source.pcm.rate;
        request.pcm_channels = source.pcm.channels;
    }
    copy_transform(state, request);
    FVM_Context *context = source.owner;
    FVM_Object *root = context->swf_root;
    if (source.playing)
    {
        const FVM_Result result = fvm_linked_sound_deliver(context, root, request);
        if (result == FVM_NOT_FOUND)
        {
            fvm_value_boolean(&data->properties[autoplay_key], 0);
            source.playing = false;
            return FVM_OK;
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    else
    {
        if (!context->script_sound_callback || context->movieclip_sound_busy)
        {
            return FVM_OK;
        }
        const FVM_Result result = fvm_linked_sound_start(context, self, root, request);
        if (result != FVM_OK)
        {
            return result;
        }
        if (request.outcome != FVM_SCRIPT_SOUND_PENDING)
        {
            return FVM_OK;
        }
    }
    source.submitted += values;
    source.playing = !final;
    return FVM_OK;
}


/* EN: Feed one accepted response portion and reconcile aggregate memory accounting.
 * RU: Разобрать очередную принятую порцию и обновить общий учёт памяти. */
FVM_Result decode_chunk(Source &source, const void *bytes, size_t size, bool final)
{
    const size_t available = source_available(source);
    if (available < sizeof(FVM_ExternalSoundStream))
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (!source.stream)
    {
        source.stream = new (std::nothrow) FVM_ExternalSoundStream;
        if (!source.stream)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    const FVM_Result result = source.stream->append(source.owner, bytes, size, final,
        available - sizeof(FVM_ExternalSoundStream), source.pcm);
    if (final && result == FVM_OK)
    {
        const size_t pcm_bytes = source.stream->pcm_bytes();
        delete source.stream;
        source.stream = 0;
        charge(source, pcm_bytes);
    }
    else
    {
        charge(source, sizeof(FVM_ExternalSoundStream) + source.stream->retained());
    }
    return result;
}


/* [GC:] EN: Cancel an open native stream and any automatic restart while retaining
 * independently decoded file PCM. RU: Отменить открытый поток и автозапуск,
 * сохранив самостоятельно декодированный PCM файла. */
FVM_Result cancel_output(Source &source, FVM_Object *state, FVM_Object *data)
{
    const bool playing = source.playing;
    source.playing = false;
    fvm_value_boolean(&data->properties[autoplay_key], 0);
    return playing ? stop_source(source.owner, state) : FVM_OK;
}
