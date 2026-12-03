/* Copyright (c) 2026 bhgv
 * EN: Exercise DefineButtonSound through retained input and the real PCM event decoder.
 * RU: Проверка DefineButtonSound через ввод и штатное декодирование PCM-событий.
 */
#define FVM_SHAPE_FIXTURE_ONLY
#include "swf_shape.cpp"
#include "flashvm/clip_actions.h"
#include "flashvm/input.h"
#include "flashvm/swf.h"
#include "flashvm/swf_sound.h"
#include "../src/swf/button_constants.h"

namespace
{


/* EN: Report the first failed input/audio invariant. / RU: Сообщить о нарушенном условии ввода или звука. */
void expect(bool passed, const char *message)
{
    if (!passed)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, message);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Author one button with three sound slots followed by a separate StartSound control.
 * RU: Создать кнопку с тремя звуками и следующей за тегом командой StartSound. */
Bytes film()
{
    Bytes tags, sound, button, events, start, empty;
    tag(tags, 32, shape(1, 32));
    u16(sound, 3);
    sound.push_back(4);
    u16(sound, 4);
    u16(sound, 0);
    sound.push_back(128);
    sound.push_back(129);
    sound.push_back(130);
    sound.push_back(131);
    tag(tags, 14, sound);
    u16(button, 2);
    button.push_back(FVM_SWF_BUTTON_STATES);
    u16(button, 1);
    u16(button, 1);
    append(button, matrix(0, 0));
    button.push_back(0);
    button.push_back(0);
    tag(tags, FVM_SWF_DEFINE_BUTTON, button);
    u16(events, 2);
    u16(events, 0);
    u16(events, 3);
    events.push_back(0);
    u16(events, 3);
    events.push_back(FVM_SWF_SOUND_EVENT_NO_MULTIPLE);
    u16(events, 3);
    events.push_back(FVM_SWF_SOUND_EVENT_STOP);
    tag(tags, FVM_SWF_DEFINE_BUTTON_SOUND, events);
    u16(start, 3);
    start.push_back(0);
    tag(tags, 15, start);
    tag(tags, 26, place(38, 1, 2, 0, 0, "button"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    return movie(tags, 1);
}


/* EN: Capture the complete event order and identify the source root.
 * RU: Собрать порядок событий и сверить исходный корень. */
struct Received
{
    FVM_Object *root; /* Expected source root for the audio mixer. */
    size_t count;     /* Successfully received events. */
};


/* EN: Compare each event's ordinal, flags and decoded samples. / RU: Сверить номер, флаги и декодированные отсчёты. */
FVM_Result receive(FVM_Context *context, FVM_Object *root, size_t ordinal, void *raw)
{
    Received &received = *static_cast<Received *>(raw);
    const size_t expected[] = {3, 0, 1, 2};
    const unsigned int flags[] = {0, 0, FVM_SWF_SOUND_EVENT_NO_MULTIPLE, FVM_SWF_SOUND_EVENT_STOP};
    expect(root == received.root && received.count < sizeof(expected) / sizeof(expected[0]) &&
        ordinal == expected[received.count], "deliver the canonical timeline or button event");
    FVM_SWFSoundEvent event;
    event.struct_size = sizeof(event);
    expect(fvm_swf_sound_event_at(context, ordinal, &event) == FVM_OK && event.sound_id == 3 &&
        event.frame == (received.count ? 0U : 1U) && event.flags == flags[received.count],
        "preserve event metadata");
    if (!(event.flags & FVM_SWF_SOUND_EVENT_STOP))
    {
        FVM_SWFSoundVoice *voice = 0;
        short samples[4] = {0};
        size_t written = 0;
        expect(fvm_swf_sound_voice_open(context, ordinal, &voice) == FVM_OK && voice &&
            fvm_swf_sound_voice_read(voice, 4, samples, 4, &written) == FVM_OK && written == 4 &&
            samples[0] == 0 && samples[1] == 256 && samples[2] == 512 && samples[3] == 768,
            "decode the exact PCM of each event");
        fvm_swf_sound_voice_close(voice);
    }
    ++received.count;
    return FVM_OK;
}
}


/* EN: Run the root timeline, hover, press and release through the stock input dispatcher.
 * RU: Прогнать корневую шкалу, наведение, нажатие и отпускание через штатный ввод. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK, "initialize VM");
    Received received = {0, 0};
    const Bytes swf = film();
    expect(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK &&
        fvm_swf_root(context, &received.root) == FVM_OK, "import a SWF with button sounds");
    size_t count = 0;
    expect(fvm_swf_sound_event_count(context, &count) == FVM_OK && count == 4, "count root and button events");
    expect(fvm_movieclip_set_sound_callback(context, receive, &received) == FVM_OK &&
        fvm_movieclip_advance(context, received.root, 1) == FVM_OK && received.count == 1, "play only StartSound");
    expect(fvm_input_set_pointer(context, 8, 8) == FVM_OK &&
        fvm_movieclip_dispatch_input(context, received.root, FVM_CLIP_EVENT_MOUSE_MOVE) == FVM_OK &&
        fvm_movieclip_dispatch_input(context, received.root, FVM_CLIP_EVENT_MOUSE_DOWN) == FVM_OK &&
        fvm_movieclip_dispatch_input(context, received.root, FVM_CLIP_EVENT_MOUSE_UP) == FVM_OK &&
        received.count == count, "dispatch all three button sounds");
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}
