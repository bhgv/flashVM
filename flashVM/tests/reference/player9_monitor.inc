/* Copyright (c) 2026 bhgv
 * EN: Check microphone monitoring against native stereo samples and a single voice ticket.
 * RU: Сверить прослушивание микрофона по стереоотсчётам и одному билету голоса.
 */


/* EN: Keep the output mixer alive until the movie has released its callback.
 * RU: Удержать выходной микшер до освобождения обработчика роликом. */
struct Monitor
{
    FVM_SWFSoundMixer *mixer; /* Owned local stereo mixer. */
    unsigned long ticket;     /* Voice retained across transform and append operations. */
    unsigned int commands;    /* Ordered start, transform, append and stop. */


    /* EN: Prepare an empty owner. / RU: Подготовить пустого владельца. */
    Monitor() : mixer(0), ticket(0), commands(0) {}


    /* EN: Release remaining voices. / RU: Освободить оставшиеся голоса. */
    ~Monitor()
    {
        if (mixer)
        {
            fvm_swf_sound_mixer_close(mixer);
        }
    }
};


/* EN: Apply the VM command to the test mixer only after checking order and identity.
 * RU: Исполнить команду VM в тестовом микшере после сверки порядка и билета. */
FVM_Result monitor_audio(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *command, void *userdata)
{
    Monitor &host = *static_cast<Monitor *>(userdata);
    const unsigned int sequence[] = {FVM_SCRIPT_SOUND_START, FVM_SCRIPT_SOUND_TRANSFORM,
                            FVM_SCRIPT_SOUND_APPEND, FVM_SCRIPT_SOUND_STOP};
    if (host.commands >= sizeof(sequence) / sizeof(*sequence) || sequence[host.commands] != command->operation ||
        !command->instance || (host.ticket && host.ticket != command->instance))
    {
        std::fprintf(stderr, "Unexpected monitor command %u at %u\n", unsigned(command->operation), host.commands);
        return FVM_ERROR;
    }
    ++host.commands;
    if (command->operation == FVM_SCRIPT_SOUND_START)
    {
        host.ticket = command->instance;
        FVM_SWFSoundVoice *voice = 0;
        FVM_Result result = fvm_script_sound_open(context, command, 65536, &voice);
        if (result == FVM_OK)
        {
            result = fvm_swf_sound_mixer_submit_prepared(host.mixer, &voice);
        }
        if (voice)
        {
            fvm_swf_sound_voice_close(voice);
        }
        return result;
    }
    if (command->operation == FVM_SCRIPT_SOUND_APPEND)
    {
        return fvm_script_sound_mixer_append(host.mixer, command, 65536);
    }
    return fvm_script_sound_mixer_control(host.mixer, command);
}


/* EN: Verify one actual output frame. / RU: Проверить один выходной стереокадр. */
FVM_Result check_sample(Monitor &host, int left, int right)
{
    short sample[2] = {};
    size_t written = 0;
    if (fvm_swf_sound_mixer_read(host.mixer, 1, sample, 2, &written) != FVM_OK ||
        written != 2 || sample[0] != left || sample[1] != right)
    {
        std::fprintf(stderr, "Monitor expected %d %d, received %d %d\n", left, right, sample[0], sample[1]);
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN: Capture another block without a publisher and check both sides of the splice.
 * RU: Принять блок без публикации и проверить отсчёты по обе стороны стыка. */
FVM_Result monitor_only(FVM_Context *context, Monitor &host)
{
    unsigned int rate = 0;
    if (fvm_avm1_microphone_rate(context, &rate) != FVM_OK || rate != FVM_AVM1_MICROPHONE_MEDIUM_HZ)
    {
        return FVM_ERROR;
    }
    const short pcm[] = {4096, -4096};
    FVM_MediaFrame frame = {};
    frame.kind = FVM_MEDIA_AUDIO;
    frame.data = reinterpret_cast<const unsigned char *>(pcm);
    frame.size = sizeof(pcm);
    frame.sample_rate = rate;
    frame.channels = 1;
    frame.samples = 2;
    FVM_Result result = fvm_avm1_microphone_frame(context, &frame);
    if (result == FVM_OK)
    {
        result = check_sample(host, -2048, -2048);
    }
    return result == FVM_OK ? check_sample(host, 1024, 1024) : result;
}
