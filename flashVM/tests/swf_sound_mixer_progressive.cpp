/* Copyright (c) 2026 bhgv
 * EN: Compare progressive Sound resampling with the same finite PCM mixer voice.
 * RU: Сравнение передискретизации потокового Sound с тем же конечным голосом.
 */
#include "../src/details/vector.hpp"
#include "../src/swf/script_sound.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
const unsigned int channels = 2;  /* Use stereo data to verify both interpolation channels. */
const size_t frame_count = 57;    /* Cross independently timed append boundaries. */
const size_t quantum = 512;       /* Force each available prefix to run dry. */
const size_t budget = 8192;       /* Leave space for a small retained stereo voice. */
const unsigned long instance = 1; /* Use one mixer voice throughout this fixture. */


/* EN: Stop at a failed comparison and identify the relevant test.
 * RU: Остановиться при отличии и указать проверку. */
void expect(bool success, const char *description)
{
    if (!success)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Make an owner-local converting stereo mixer at the selected output rate.
 * RU: Создать стереомикшер с преобразованием для заданной выходной частоты. */
FVM_SWFSoundMixer *make_mixer(unsigned int rate)
{
    FVM_SWFSoundMixerConfig config = {sizeof(config), rate, channels, 2,
        FVM_SWF_SOUND_MIXER_CONVERT | FVM_SWF_SOUND_MIXER_DECLICK};
    FVM_SWFSoundMixer *mixer = 0;
    expect(fvm_swf_sound_mixer_create_configured(&config, &mixer) == FVM_OK && mixer, "create mixer");
    return mixer;
}


/* EN: Prepare and transfer a private finite or progressive PCM voice to mixer.
 * RU: Подготовить и передать в mixer конечный или потоковый голос PCM. */
void start(FVM_SWFSoundMixer *mixer, const short *pcm, size_t frames, unsigned int rate, bool more,
    unsigned int input_channels = channels)
{
    FVM_ScriptSoundRequest request = {};
    request.operation = FVM_SCRIPT_SOUND_START;
    request.instance = instance;
    request.plays = 1;
    request.volume = FVM_SCRIPT_SOUND_GAIN_MAX;
    request.transform[FVM_SCRIPT_SOUND_LL] = request.transform[FVM_SCRIPT_SOUND_RR] = FVM_SCRIPT_SOUND_GAIN_MAX;
    request.pcm = pcm;
    request.pcm_frames = frames;
    request.pcm_rate = rate;
    request.pcm_channels = input_channels;
    request.stream_open = more;
    FVM_SWFSoundVoice *voice = 0;
    expect(fvm_script_sound_open(0, &request, budget, &voice) == FVM_OK && voice, "open voice");
    expect(fvm_swf_sound_mixer_submit_prepared(mixer, &voice) == FVM_OK && !voice, "transfer voice");
}


/* EN: Feed borrowed frames or an empty end marker into the same active voice.
 * RU: Передать заимствованные кадры или пустую метку конца в тот же голос. */
FVM_Result append(FVM_SWFSoundMixer *mixer, const short *pcm, size_t frames, unsigned int rate, bool more,
    size_t available = budget, unsigned int input_channels = channels)
{
    FVM_ScriptSoundRequest request = {};
    request.operation = FVM_SCRIPT_SOUND_APPEND;
    request.instance = instance;
    request.pcm = pcm;
    request.pcm_frames = frames;
    request.pcm_rate = rate;
    request.pcm_channels = input_channels;
    request.stream_open = more;
    return fvm_script_sound_mixer_append(mixer, &request, available);
}


/* EN: Render one large block and collect its audible stereo frames in order.
 * RU: Смешать крупный блок и собрать слышимые стереокадры по порядку. */
void render(FVM_SWFSoundMixer *mixer, fvm_detail::vector<short> &out)
{
    short samples[quantum * channels];
    size_t written = 0;
    expect(fvm_swf_sound_mixer_read(mixer, quantum, samples, quantum * channels, &written) == FVM_OK &&
        written == quantum * channels, "render stereo");
    for (size_t i = 0; i < written; i += channels)
    {
        if (samples[i] || samples[i + 1])
        {
            out.push_back(samples[i]);
            out.push_back(samples[i + 1]);
        }
    }
}


/* EN: Check both dormant and drained states while preserving the original
 * conversion grid across two different byte boundaries.
 * RU: Проверить ожидание и завершение, сохранив исходную фазу
 * преобразования через две различные границы входа. */
void compare(const short *pcm, unsigned int input_rate, unsigned int output_rate, bool trailing_pcm)
{
    FVM_SWFSoundMixer *finite = make_mixer(output_rate);
    FVM_SWFSoundMixer *split = make_mixer(output_rate);
    fvm_detail::vector<short> reference;
    fvm_detail::vector<short> mixed;
    start(finite, pcm, frame_count, input_rate, false);
    render(finite, reference);
    expect(!reference.empty(), "finite snapshot produces audio");

    start(split, pcm, 3, input_rate, true);
    render(split, mixed);
    expect(!mixed.empty() && mixed.size() < reference.size() && fvm_script_sound_mixer_stream_active(split, instance),
        "audible before full input");
    size_t horizon = quantum;
    expect(fvm_swf_sound_mixer_active_frames(split, quantum, &horizon) == FVM_OK && !horizon,
        "an empty open stream predicts no audible frames");
    const size_t played = mixed.size();
    render(split, mixed);
    expect(mixed.size() == played, "starvation does not duplicate the last source frame");
    expect(append(split, pcm + 3 * channels, 8, input_rate, true, 0) == FVM_OUT_OF_MEMORY,
        "append is bounded before any PCM is transferred");
    expect(append(split, pcm + 3 * channels, 8, input_rate, true) == FVM_OK, "resume one conversion grid");
    render(split, mixed);
    expect(mixed.size() > played && fvm_script_sound_mixer_stream_active(split, instance), "consume resumed PCM");
    expect(append(split, pcm + 11 * channels, frame_count - 11, input_rate, !trailing_pcm) == FVM_OK, "append last PCM");
    if (!trailing_pcm)
    {
        render(split, mixed);
        expect(fvm_script_sound_mixer_stream_active(split, instance), "last open prefix remains active");
        expect(append(split, 0, 0, 0, false) == FVM_OK, "seal without further PCM");
    }
    render(split, mixed);
    expect(!fvm_script_sound_mixer_stream_active(split, instance) && !reference.empty() &&
        reference.size() == mixed.size() &&
        !std::memcmp(reference.begin(), mixed.begin(), mixed.size() * sizeof(short)), "same exact source phase");
    expect(append(split, 0, 0, 0, false) == FVM_NOT_FOUND, "reject a late append");

    start(split, pcm, 3, input_rate, true);
    render(split, mixed);
    FVM_ScriptSoundRequest stop = {};
    stop.operation = FVM_SCRIPT_SOUND_STOP;
    stop.instance = instance;
    expect(fvm_script_sound_mixer_control(split, &stop) == FVM_OK &&
        !fvm_script_sound_mixer_stream_active(split, instance) &&
        append(split, 0, 0, 0, false) == FVM_NOT_FOUND, "stop while waiting for PCM");
    fvm_swf_sound_mixer_close(finite);
    fvm_swf_sound_mixer_close(split);
}


/* EN: Finish a drained voice even if a finite producer never reads again.
 * RU: Завершить исчерпанный голос без следующего чтения конечного производителя. */
void seal_drained(const short *pcm, unsigned int input_rate, unsigned int output_rate)
{
    FVM_SWFSoundMixer *split = make_mixer(output_rate);
    fvm_detail::vector<short> mixed;
    start(split, pcm, 3, input_rate, true);
    render(split, mixed);
    expect(!mixed.empty() && fvm_script_sound_mixer_stream_active(split, instance), "wait through last open prefix");
    expect(append(split, 0, 0, 0, false) == FVM_OK, "seal drained PCM");
    size_t horizon = quantum;
    expect(fvm_swf_sound_mixer_active_frames(split, quantum, &horizon) == FVM_OK && !horizon &&
        !fvm_script_sound_mixer_stream_active(split, instance), "retire immediately at zero final horizon");
    fvm_swf_sound_mixer_close(split);
}
}


/* EN: A mono progressive producer at the output clock may emit every frame,
 * even one-sample packets. Check horizon before and after each packet, exact
 * stereo mapping, starvation and sealing without replaying the last sample.
 * RU: Поток моно на выходной частоте выдаёт каждый кадр, даже пакеты в один
 * сэмпл. Проверить горизонт, стерео, ожидание и завершение без повтора. */
void same_rate_mono()
{
    const unsigned int rate = 44100;
    const short pcm[] = {1000, -1800, 2300, -3000};
    FVM_SWFSoundMixer *split = make_mixer(rate);
    fvm_detail::vector<short> mixed;
    start(split, pcm, 1, rate, true, 1);
    for (size_t i = 0; i < sizeof(pcm) / sizeof(pcm[0]); ++i)
    {
        if (i)
        {
            expect(append(split, pcm + i, 1, rate, true, budget, 1) == FVM_OK, "append mono frame");
        }
        size_t horizon = quantum;
        expect(fvm_swf_sound_mixer_active_frames(split, quantum, &horizon) == FVM_OK && horizon == 1,
            "equal-rate mono horizon includes last frame");
        render(split, mixed);
        expect(mixed.size() == (i + 1) * channels && mixed[i * channels] == pcm[i] &&
            mixed[i * channels + 1] == pcm[i], "equal-rate mono duplicates exactly");
        expect(fvm_swf_sound_mixer_active_frames(split, quantum, &horizon) == FVM_OK && !horizon &&
            fvm_script_sound_mixer_stream_active(split, instance), "empty mono horizon is waiting");
        render(split, mixed);
        expect(mixed.size() == (i + 1) * channels, "no repeat during starvation");
    }
    expect(append(split, 0, 0, 0, false, budget, 1) == FVM_OK &&
        !fvm_script_sound_mixer_stream_active(split, instance), "seal drained mono");
    fvm_swf_sound_mixer_close(split);
}


/* EN: Verify exact resampling for upsampling, downsampling and matching rates.
 * RU: Проверить преобразование при повышении, понижении и совпадении частот. */
int main()
{
    short pcm[frame_count * channels];
    for (size_t i = 0; i < frame_count; ++i)
    {
        pcm[i * channels] = static_cast<short>(200 + (i * 371) % 7000);
        pcm[i * channels + 1] = static_cast<short>(-100 - static_cast<int>((i * 571) % 4000));
    }
    compare(pcm, 22050, 48000, false); /* Non-integral output ratio, followed by held last sample. */
    compare(pcm, 48000, 11025, true); /* More than one source frame per output frame. */
    compare(pcm, 48000, 48000, false); /* Direct playback without source lookahead. */
    seal_drained(pcm, 48000, 11025);
    seal_drained(pcm, 48000, 48000);
    same_rate_mono();
    return EXIT_SUCCESS;
}
