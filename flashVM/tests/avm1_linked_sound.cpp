/* Exercise real linked AVM1 playback through an embedding mixer without a sound device. */
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "../src/swf/script_sound.h"
#include "swf_sound_fixture.hpp"
#include <cstdio>
#include <cstdlib>
#include <cmath>

#define CHECK(condition)                                                                                               \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(condition))                                                                                              \
        {                                                                                                              \
            std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);                                        \
            std::exit(EXIT_FAILURE);                                                                                   \
        }                                                                                                              \
    } while (0)

namespace
{
using namespace sound_fixture;

const unsigned rate = 11025;
const unsigned frames = 24;
const unsigned short id = 7;

struct Audio
{
    FVM_SWFSoundMixer *mixer;
    unsigned starts, stops;
    unsigned long ticket;
    bool finished;
};

FVM_Result process(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *request, void *userdata)
{
    Audio &audio = *static_cast<Audio *>(userdata);
    if (request->operation == FVM_SCRIPT_SOUND_POLL)
    {
        if (request->ticket == audio.ticket)
        {
            request->outcome = audio.finished ? FVM_SCRIPT_SOUND_COMPLETE : FVM_SCRIPT_SOUND_PENDING;
            if (audio.finished)
            {
                audio.ticket = 0;
            }
        }
        return FVM_OK;
    }
    if ((request->instance || request->scope) && request->operation == FVM_SCRIPT_SOUND_STOP)
    {
        ++audio.stops;
        audio.ticket = 0;
        return fvm_script_sound_mixer_control(audio.mixer, request);
    }
    if (request->operation == FVM_SCRIPT_SOUND_STOP)
    {
        ++audio.stops;
        audio.ticket = 0;
        return request->sound_id ? fvm_swf_sound_mixer_stop_id(audio.mixer, request->sound_id)
                                 : fvm_swf_sound_mixer_stop_all(audio.mixer);
    }
    if (request->operation != FVM_SCRIPT_SOUND_START)
    {
        return fvm_script_sound_mixer_control(audio.mixer, request);
    }
    CHECK(request->sound_id == id && request->plays == 2);
    ++audio.starts;
    FVM_SWFSoundVoice *voice = 0;
    FVM_Result result = fvm_script_sound_open(context, request, 4096, &voice);
    if (result == FVM_OK)
    {
        result = fvm_swf_sound_mixer_submit_prepared(audio.mixer, &voice);
        if (result == FVM_OK)
        {
            audio.ticket = request->ticket;
            audio.finished = false;
            request->outcome = FVM_SCRIPT_SOUND_PENDING;
        }
    }
    fvm_swf_sound_voice_close(voice);
    return result;
}

/* EN: Generate a sound dictionary with a distinct sample ramp when requested.
 * RU: Сгенерировать словарь звука с отдельной амплитудой нарастания по запросу. */
Bytes audio_movie(bool exported, unsigned version, unsigned step = 200)
{
    Bytes tags, pcm, links;
    for (unsigned i = 0; i < frames; ++i)
    {
        word(pcm, (i + 1U) * step);
        word(pcm, 65536U - (i + 1U) * step);
    }
    tag(tags, 14, sound(id, 0x37, frames, pcm.begin(), pcm.size()));
    if (exported)
    {
        word(links, 1);
        word(links, id);
        const char name[] = "linked";
        for (size_t i = 0; i < sizeof(name); ++i)
        {
            links.push_back(name[i]);
        }
        tag(tags, 56, links);
    }
    return movie(tags, version);
}

FVM_Value call(FVM_Context *context, FVM_Object *object, const char *name, unsigned argc = 0,
    const FVM_Value *argv = 0)
{
    FVM_Value result;
    CHECK(fvm_object_call(context, object, name, argc, argv, &result) == FVM_OK);
    return result;
}

double number(FVM_Context *context, FVM_Object *object, const char *name)
{
    FVM_Value result;
    CHECK(fvm_object_get(context, object, name, &result) == FVM_OK && result.type == FVM_VALUE_NUMBER);
    return result.number;
}

struct Completion
{
    FVM_Object *receiver;
    FVM_Value start[2];
    unsigned calls;
};

FVM_Result complete(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *, FVM_Value *out,
    void *userdata)
{
    Completion &completion = *static_cast<Completion *>(userdata);
    CHECK(self == completion.receiver && argc == 0);
    CHECK(fvm_script_sound_poll(context) == FVM_OK);
    ++completion.calls;
    if (completion.calls == 1)
    {
        call(context, self, "start", 2, completion.start);
    }
    fvm_value_undefined(out);
    return FVM_OK;
}

unsigned long pins(FVM_Context *context, FVM_Object *object)
{
    unsigned long count = 0;
    CHECK(fvm_gc_pin_count(context, object, &count) == FVM_OK);
    return count;
}
}

/* EN: Confirm active linked voices use the shared transform of their explicit MovieClip.
 * RU: Проверить общую матрицу активных связанных голосов одного MovieClip. */
static void check_clip_transform(FVM_Context *context, FVM_SWFSoundMixer *mixer)
{
    CHECK(fvm_swf_sound_mixer_stop_all(mixer) == FVM_OK);
    FVM_Object *root = 0;
    CHECK(fvm_swf_root(context, &root) == FVM_OK);
    FVM_Value target;
    fvm_value_undefined(&target);
    target.type = FVM_VALUE_OBJECT;
    target.object = root;
    FVM_Object *voice = 0, *control = 0;
    CHECK(fvm_construct(context, "Sound", 1, &target, &voice) == FVM_OK);
    CHECK(fvm_construct(context, "Sound", 1, &target, &control) == FVM_OK);
    FVM_Value name;
    CHECK(fvm_value_string(&name, "linked") == FVM_OK);
    call(context, voice, "attachSound", 1, &name);
    FVM_Value start[2];
    fvm_value_number(start, 0);
    fvm_value_number(start + 1, 2);
    call(context, voice, "start", 2, start);
    short pcm[2];
    size_t written = 0;
    CHECK(fvm_swf_sound_mixer_read(mixer, 1, pcm, 2, &written) == FVM_OK &&
        written == 2 && pcm[0] == 200 && pcm[1] == -200);
    FVM_Value value;
    fvm_value_number(&value, 25);
    call(context, control, "setVolume", 1, &value);
    fvm_value_number(&value, 100);
    call(context, control, "setPan", 1, &value);
    CHECK(call(context, voice, "getVolume").number == 25 && call(context, voice, "getPan").number == 100);
    CHECK(fvm_swf_sound_mixer_read(mixer, 1, pcm, 2, &written) == FVM_OK &&
        written == 2 && pcm[0] == 0 && pcm[1] == -100);
    call(context, control, "stop");
    CHECK(fvm_swf_sound_mixer_read(mixer, 1, pcm, 2, &written) == FVM_OK &&
        written == 2 && pcm[0] == 0 && pcm[1] == 0);
    fvm_value_number(&value, 100);
    call(context, control, "setVolume", 1, &value);
    fvm_value_number(&value, 0);
    call(context, control, "setPan", 1, &value);
}


/* [GC:] EN: Keep an attached child sound available after unload and collection without shadowing the root dictionary.
 * RU: Сохранить привязанный звук дочернего клипа после выгрузки и сборки без подмены словаря корня. */
static void check_detached_binding(FVM_Context *context, FVM_SWFSoundMixer *mixer)
{
    CHECK(fvm_swf_sound_mixer_stop_all(mixer) == FVM_OK);
    FVM_Object *root = 0, *child = 0, *voice = 0;
    const Bytes source = audio_movie(true, 8, 320);
    CHECK(fvm_swf_root(context, &root) == FVM_OK);
    CHECK(fvm_movieclip_load_child_swf(context, root, source.begin(), source.size(), "child.swf", &child) == FVM_OK);
    FVM_Value target;
    fvm_value_undefined(&target);
    target.type = FVM_VALUE_OBJECT;
    target.object = child;
    CHECK(fvm_construct(context, "Sound", 1, &target, &voice) == FVM_OK && fvm_gc_pin(context, voice) == FVM_OK);
    FVM_Value name;
    CHECK(fvm_value_string(&name, "linked") == FVM_OK);
    call(context, voice, "attachSound", 1, &name);
    CHECK(number(context, voice, "duration") == std::floor(frames * 1000.0 / rate + 0.5));
    CHECK(fvm_movieclip_unload(context, child) == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK);
    FVM_Value start[2];
    fvm_value_number(start, 0);
    fvm_value_number(start + 1, 2);
    call(context, voice, "start", 2, start);
    short pcm[2];
    size_t written = 0;
    CHECK(fvm_swf_sound_mixer_read(mixer, 1, pcm, 2, &written) == FVM_OK &&
        written == 2 && pcm[0] == 320 && pcm[1] == -320);
    CHECK(fvm_swf_sound_read_pcm(context, id, 0, 1, pcm, 2, &written) == FVM_OK &&
        written == 2 && pcm[0] == 200 && pcm[1] == -200);
    call(context, voice, "stop");
    CHECK(fvm_gc_unpin(context, voice) == FVM_OK);
}


int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK);
    const Bytes source = audio_movie(true, 8);
    CHECK(fvm_load_memory(context, source.begin(), source.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK);
    FVM_Object *root = 0;
    CHECK(fvm_swf_root(context, &root) == FVM_OK && fvm_script_sound_has_exports(root));
    Audio audio = {0, 0, 0, 0, false};
    CHECK(fvm_swf_sound_mixer_create(rate, 2, 4, &audio.mixer) == FVM_OK &&
        fvm_script_sound_set_callback(context, process, &audio) == FVM_OK);
    FVM_Object *object = 0;
    CHECK(fvm_construct(context, "Sound", 0, 0, &object) == FVM_OK && fvm_gc_pin(context, object) == FVM_OK);
    CHECK(call(context, object, "getVolume").number == 100 && call(context, object, "getPan").number == 0);
    FVM_Value linkage;
    CHECK(fvm_value_string(&linkage, "linked") == FVM_OK);
    call(context, object, "attachSound", 1, &linkage);
    CHECK(number(context, object, "duration") == std::floor(frames * 1000.0 / rate + 0.5));
    CHECK(!audio.starts);
    FVM_Value control;
    fvm_value_number(&control, 50);
    call(context, object, "setVolume", 1, &control);
    fvm_value_number(&control, -100);
    call(context, object, "setPan", 1, &control);
    FVM_Value start[2];
    fvm_value_number(start, 3.5 / rate);
    fvm_value_number(start + 1, 2);
    Completion completion = {object, {start[0], start[1]}, 0};
    CHECK(fvm_object_define_method_rooted(context, object, "onSoundComplete", complete, &completion, 0) == FVM_OK);
    call(context, object, "start", 2, start);
    CHECK(audio.starts == 1 && pins(context, object) == 2 && fvm_script_sound_poll(context) == FVM_OK &&
        completion.calls == 0);
    short output[2];
    size_t written = 0;
    CHECK(fvm_swf_sound_mixer_read(audio.mixer, 1, output, 2, &written) == FVM_OK &&
        written == 2 && output[0] == 400 && output[1] == 0);
    fvm_value_number(&control, 100);
    call(context, object, "setPan", 1, &control);
    CHECK(fvm_swf_sound_mixer_read(audio.mixer, 1, output, 2, &written) == FVM_OK &&
        output[0] == 0 && output[1] == -500);
    FVM_Value transform = call(context, object, "getTransform");
    CHECK(transform.type == FVM_VALUE_OBJECT && number(context, transform.object, "ll") == 0 &&
        number(context, transform.object, "rr") == 100);
    fvm_value_number(&control, 100);
    CHECK(fvm_object_set(context, transform.object, "lr", &control) == FVM_OK);
    fvm_value_number(&control, 0);
    CHECK(fvm_object_set(context, transform.object, "rr", &control) == FVM_OK);
    call(context, object, "setTransform", 1, &transform);
    CHECK(fvm_swf_sound_mixer_read(audio.mixer, 1, output, 2, &written) == FVM_OK &&
        output[0] == -600 && output[1] == 0);
    short later[32];
    CHECK(fvm_swf_sound_mixer_read(audio.mixer, 16, later, 32, &written) == FVM_OK &&
        number(context, object, "position") == 1);
    call(context, object, "stop", 1, &linkage);
    CHECK(audio.stops == 1 && fvm_swf_sound_mixer_read(audio.mixer, 1, output, 2, &written) == FVM_OK &&
        output[0] == 0 && output[1] == 0);
    CHECK(fvm_script_sound_poll(context) == FVM_OK && completion.calls == 0 && pins(context, object) == 1);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    call(context, object, "start", 2, start);
    const unsigned long first = audio.ticket;
    call(context, object, "start", 2, start);
    CHECK(audio.starts == 3 && audio.ticket != first && pins(context, object) == 2);
    CHECK(fvm_gc_unpin(context, object) == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK &&
        pins(context, object) == 1);
    short drained[90];
    CHECK(fvm_swf_sound_mixer_read(audio.mixer, 45, drained, 90, &written) == FVM_OK);
    audio.finished = true;
    CHECK(fvm_script_sound_poll(context) == FVM_OK && completion.calls == 1 &&
        audio.starts == 4 && pins(context, object) == 1);
    CHECK(fvm_gc_pin(context, object) == FVM_OK);
    CHECK(fvm_script_sound_poll(context) == FVM_OK && completion.calls == 1);
    CHECK(fvm_swf_sound_mixer_read(audio.mixer, 45, drained, 90, &written) == FVM_OK);
    audio.finished = true;
    CHECK(fvm_script_sound_poll(context) == FVM_OK && completion.calls == 2 && pins(context, object) == 1);
    call(context, object, "start", 2, start);
    CHECK(audio.starts == 5 && pins(context, object) == 2);
    audio.finished = true;
    const Bytes replacement = audio_movie(false, 8);
    CHECK(fvm_load_memory(context, replacement.begin(), replacement.size()) == FVM_OK);
    call(context, object, "start", 2, start);
    CHECK(audio.starts == 5 && pins(context, object) == 1 && fvm_script_sound_poll(context) == FVM_OK &&
        completion.calls == 2);
    CHECK(fvm_load_memory(context, source.begin(), source.size()) == FVM_OK);
    check_clip_transform(context, audio.mixer);
    check_detached_binding(context, audio.mixer);
    CHECK(fvm_script_sound_set_callback(context, 0, 0) == FVM_OK);
    fvm_swf_sound_mixer_close(audio.mixer);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    return 0;
}
