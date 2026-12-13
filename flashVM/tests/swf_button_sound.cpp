/* Copyright (c) 2026 bhgv
 * EN: Exercise DefineButtonSound through retained input and the real PCM event decoder.
 * RU: Проверка DefineButtonSound через ввод и штатное декодирование PCM-событий.
 */
#include "swf_button_fixture.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/mouse.h"
#include "flashvm/clip_actions.h"
#include "flashvm/input.h"
#include "flashvm/swf.h"
#include "flashvm/swf_sound.h"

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
Bytes film(bool as3)
{
    Bytes tags, sound, button, events, start, empty;
    if (as3)
    {
        button_as3_header(tags);
    }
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
    if (as3)
    {
        button.push_back(0);
        u16(button, 0);
    }
    child(button, FVM_SWF_BUTTON_STATES, 1, 0, as3);
    button.push_back(0);
    if (!as3)
    {
        button.push_back(0);
    }
    tag(tags, as3 ? FVM_SWF_DEFINE_BUTTON2 : FVM_SWF_DEFINE_BUTTON, button);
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
    Bytes image = movie(tags, 1);
    if (as3)
    {
        image[3] = 9;
    }
    return image;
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


/* EN: Run the root timeline and pointer transitions under the selected engine.
 * RU: Выполнить шкалу и переходы указателя в выбранном режиме. */
void verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, bool as3)
{
    FVM_Context *context = 0;
    expect(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK, "initialize the execution mode");
    Received received = {0, 0};
    const Bytes swf = film(as3);
    expect(fvm_load_memory(context, swf.begin(), swf.size()) == FVM_OK &&
        fvm_swf_root(context, &received.root) == FVM_OK, "import button sounds");
    size_t count = 0;
    expect(fvm_swf_sound_event_count(context, &count) == FVM_OK && count == 4, "count root and button events");
    expect(fvm_movieclip_set_sound_callback(context, receive, &received) == FVM_OK &&
        fvm_movieclip_advance(context, received.root, 1) == FVM_OK && received.count == 1, "play only StartSound");
    if (as3)
    {
        expect(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 8, 8) == FVM_OK &&
            fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 9, 8) == FVM_OK &&
            fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 8, 8) == FVM_OK &&
            fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 8, 8) == FVM_OK,
            "deliver the AS3 Stage pointer events");
        FVM_ExecutionStats stats;
        stats.struct_size = sizeof(stats);
        const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
        expect(fvm_execution_get_stats(context, &stats) == FVM_OK &&
            (native ? stats.native_entries && !stats.fallbacks : stats.interpreter_entries),
            "execute the AS3 movie in the selected backend");
    }
    else
    {
        expect(fvm_input_set_pointer(context, 8, 8) == FVM_OK &&
            fvm_movieclip_dispatch_input(context, received.root, FVM_CLIP_EVENT_MOUSE_MOVE) == FVM_OK &&
            fvm_movieclip_dispatch_input(context, received.root, FVM_CLIP_EVENT_MOUSE_DOWN) == FVM_OK &&
            fvm_movieclip_dispatch_input(context, received.root, FVM_CLIP_EVENT_MOUSE_UP) == FVM_OK,
            "deliver the AVM1 pointer events");
    }
    expect(received.count == count, "dispatch all three button sounds exactly once");
    fvm_context_destroy(context);
}
}


/* EN: Retain AVM1 behavior and check SWF 9 audio in both engines.
 * RU: Сохранить поведение AVM1 и проверить звук SWF 9 в обоих режимах. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK, "initialize VM");
    verify(runtime, FVM_EXECUTION_INTERPRETER, false);
    verify(runtime, FVM_EXECUTION_INTERPRETER, true);
    verify(runtime, FVM_EXECUTION_JIT, true);
    fvm_runtime_destroy(runtime);
}
