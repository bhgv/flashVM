/* Copyright (c) 2026 bhgv
 * EN: Verify that the real mixer extends a FLV voice across asynchronous PCM blocks.
 * RU: Проверить непрерывное пополнение голоса FLV в настоящем микшере.
 */

const size_t av_test_budget = 128U * 1024U; /* Includes the mixer and one bounded progressive voice. */


/* [GC:] EN: Route PCM to the real 48 kHz resampler with the same commands as the desktop.
 * RU: Передать PCM реальному преобразователю 48 кГц командами настольного плеера. */
FVM_Result mix_output(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *request, void *userdata)
{
    FVM_SWFSoundMixer *mixer = static_cast<FVM_SWFSoundMixer *>(userdata);
    FVM_SWFSoundMixerStorageInfo storage;
    storage.struct_size = sizeof(storage);
    FVM_Result result = fvm_swf_sound_mixer_storage_info(mixer, &storage);
    if (result != FVM_OK)
    {
        return result;
    }
    const size_t remaining = av_test_budget - storage.retained_bytes;
    if (request->operation == FVM_SCRIPT_SOUND_APPEND)
    {
        return fvm_script_sound_mixer_append(mixer, request, remaining);
    }
    if (request->operation != FVM_SCRIPT_SOUND_START)
    {
        return fvm_script_sound_mixer_control(mixer, request);
    }
    FVM_SWFSoundVoice *voice = 0;
    result = fvm_script_sound_open(context, request, remaining, &voice);
    if (result == FVM_OK)
    {
        result = fvm_swf_sound_mixer_submit_prepared_bounded(mixer, &voice, av_test_budget);
    }
    fvm_swf_sound_voice_close(voice);
    return result;
}


/* EN: Advance the output in blocks that do not divide the FLV scheduling slice.
 * RU: Читать из микшера блоки, которые не делят интервал выдачи FLV нацело. */
void continuous_audio(FVM_Context *context)
{
    const FVM_SWFSoundMixerConfig config = {sizeof(config), 48000, 2, 1, FVM_SWF_SOUND_MIXER_CONVERT};
    FVM_SWFSoundMixer *mixer = 0;
    check(fvm_swf_sound_mixer_create_bounded(&config, av_test_budget, &mixer) == FVM_OK &&
        fvm_script_sound_set_streaming_callback(context, mix_output, mixer) == FVM_OK, "bind a progressive mixer");
    FVM_FLVAudio audio;
    fvm_detail::vector<unsigned char> packet(44100 * 2 + 1U);
    packet[0] = 0x3e;
    for (size_t i = 1; i < packet.size(); i += 2)
    {
        packet[i] = 0;
        packet[i + 1] = 16;
    }
    check(audio.append(context, packet.begin(), packet.size(), 0) == FVM_OK, "decode one second of tagged PCM");
    for (size_t start = 0; start < config.sample_rate;)
    {
        short stereo[1024];
        size_t written = 0;
        const size_t step = config.sample_rate - start < 512 ? config.sample_rate - start : 512;
        check(audio.play(context, 0, start * 1000.0 / config.sample_rate, 0, true, 1000) == FVM_OK &&
            fvm_swf_sound_mixer_read(mixer, step, stereo, sizeof(stereo) / sizeof(*stereo), &written) == FVM_OK &&
            written == step * 2, "mix one device block even through source refill");
        for (size_t sample = 0; sample < written; ++sample)
        {
            check(stereo[sample] == 4096, "preserve all source samples without gaps or accumulated drift");
        }
        start += step;
    }
    check(audio.play(context, 0, 1000, 0, true, 1000) == FVM_OK && audio.finished(true),
        "seal the final source frame and retire the progressive voice");
    check(fvm_script_sound_set_callback(context, 0, 0) == FVM_OK, "detach the native callback");
    fvm_swf_sound_mixer_close(mixer);
}
