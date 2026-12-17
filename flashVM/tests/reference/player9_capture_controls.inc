/* Copyright (c) 2026 bhgv
 * EN: Observe cursor requests and processed microphone samples at the capture boundary.
 * RU: Сверить запросы курсора и обработанные отсчёты микрофона на границе захвата.
 */


/* EN: Keep the tail of each microphone block after the gain ramp.
 * RU: Запомнить последний отсчёт блока после плавного изменения усиления. */
struct CaptureMonitor
{
    unsigned int blocks; /* Number of observed microphone blocks. */
    int last;            /* Last observed sample magnitude. */
};


/* EN: Observe the adjusted microphone PCM before the host's mixer.
 * RU: Проверить обработанные отсчёты микрофона перед микшером хоста. */
FVM_Result capture_pcm(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *command, void *userdata)
{
    if (command->operation == FVM_SCRIPT_SOUND_STOP)
    {
        return FVM_OK;
    }
    if ((command->operation != FVM_SCRIPT_SOUND_START && command->operation != FVM_SCRIPT_SOUND_APPEND) ||
        !command->pcm || command->pcm_channels != 1 || !command->pcm_frames ||
        command->pcm_rate != FVM_AVM1_MICROPHONE_HIGH_HZ)
    {
        return FVM_ERROR;
    }
    CaptureMonitor &monitor = *static_cast<CaptureMonitor *>(userdata);
    monitor.last = std::abs(static_cast<int>(command->pcm[command->pcm_frames - 1]));
    ++monitor.blocks;
    return FVM_OK;
}


/* EN: Check both the requested value and the empty state after consumption.
 * RU: Сверить запрошенное значение и отсутствие запроса после его чтения. */
bool cursor_request(FVM_Context *context, int expected)
{
    int visible = -1;
    if (fvm_avm1_camera_take_cursor(context, &visible) != FVM_OK || visible != expected)
    {
        std::fprintf(stderr, "Capture cursor expected %d, received %d\n", expected, visible);
        return false;
    }
    visible = -1;
    return fvm_avm1_camera_take_cursor(context, &visible) == FVM_NOT_FOUND && visible == -1 &&
        fvm_input_get_cursor_visible(context, &visible) == FVM_OK && visible != expected;
}


/* EN: Send delayed, correlated PCM and a separate block with no correlation.
 * RU: Передать задержанный коррелированный PCM и отдельный блок без корреляции. */
FVM_Result check_echo_capture(FVM_Context *context, CaptureMonitor &monitor, bool enabled)
{
    const unsigned int rate = FVM_AVM1_MICROPHONE_HIGH_HZ;
    const unsigned int window = 64;
    const unsigned int comparison_rate = 4000;
    const unsigned int delay = 32;
    short samples[(window * rate + comparison_rate - 1) / comparison_rate];
    FVM_MicrophoneReference reference = {};
    reference.count = delay + window;
    unsigned long sequence = 17;
    for (size_t i = 0; i < reference.count; ++i)
    {
        sequence = (sequence * 1664525UL + 1013904223UL) & 0xffffffffUL;
        reference.samples[i] = sequence & 0x80000000UL ? 8192 : -8192;
    }
    for (size_t i = 0; i < sizeof(samples) / sizeof(*samples); ++i)
    {
        const size_t bin = ((i + 1U) * comparison_rate - 1U) / rate;
        samples[i] = reference.samples[delay + (bin < window ? bin : window - 1)] / 2;
    }
    FVM_MediaFrame frame = {};
    frame.kind = FVM_MEDIA_AUDIO;
    frame.data = reinterpret_cast<const unsigned char *>(samples);
    frame.size = sizeof(samples);
    frame.sample_rate = rate;
    frame.channels = 1;
    frame.samples = sizeof(samples) / sizeof(*samples);
    const unsigned int before = monitor.blocks;
    const int expected = enabled ? 1024 : 4096;
    FVM_Result result = fvm_microphone_echo_frame(context, &frame, &reference);
    if (result != FVM_OK || monitor.blocks != before + 1 || monitor.last != expected)
    {
        std::fprintf(stderr, "Echo capture expected %d, received %d\n", expected, monitor.last);
        return FVM_ERROR;
    }
    if (enabled)
    {
        for (size_t i = 0; i < frame.samples; ++i)
        {
            samples[i] = 2048;
        }
        result = fvm_microphone_echo_frame(context, &frame, &reference);
        if (result != FVM_OK || monitor.blocks != before + 2 || monitor.last != 2048)
        {
            std::fprintf(stderr, "Uncorrelated capture expected 2048, received %d\n", monitor.last);
            return FVM_ERROR;
        }
    }
    return FVM_OK;
}
