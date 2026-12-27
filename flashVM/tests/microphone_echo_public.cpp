/* Copyright (c) 2026 bhgv
 * EN: Verify the public owner reference API through the actual processed PCM path.
 * RU: Проверить публичный API опоры владельца через реально обработанный PCM.
 */
#include "flashvm/avm1_microphone.h"
#include "flashvm/standard.h"
#include "flashvm/property.h"
#include "flashvm/gc.h"
#include "../src/standard/microphone.hpp"
#include "../src/swf/script_sound.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace
{
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "microphone echo line %d: %s\n", __LINE__, #condition); \
    std::exit(EXIT_FAILURE); } } while (0)

struct Monitor
{
    unsigned int blocks;
    unsigned int stops;
    int tail;
};


/* EN: Inspect the adjusted mono samples without retaining the borrowed block.
 * RU: Проверить обработанные моноотсчёты без удержания заимствованного блока. */
FVM_Result observe(FVM_Context *context, FVM_Object *, FVM_ScriptSoundRequest *command, void *userdata)
{
    Monitor &monitor = *static_cast<Monitor *>(userdata);
    if (command->operation == FVM_SCRIPT_SOUND_STOP)
    {
        ++monitor.stops;
        return FVM_OK;
    }
    if ((command->operation != FVM_SCRIPT_SOUND_START && command->operation != FVM_SCRIPT_SOUND_APPEND) ||
        !command->pcm || command->pcm_channels != 1 || !command->pcm_frames ||
        command->pcm_rate != FVM_AVM1_MICROPHONE_HIGH_HZ)
    {
        return FVM_ERROR;
    }
    int sentinel = 99;
    CHECK(fvm_avm1_microphone_echo_requested(context, &sentinel) == FVM_INVALID_ARGUMENT && sentinel == 99);
    monitor.tail = std::abs(static_cast<int>(command->pcm[command->pcm_frames - 1]));
    ++monitor.blocks;
    return FVM_OK;
}


/* EN: Change the existing script echo preference; never grant a new device.
 * RU: Изменить существующий запрос скрипта; не выдавать новое устройство. */
void request(FVM_Context *context, FVM_Object *microphone, int enabled)
{
    FVM_Value argument, result;
    fvm_value_boolean(&argument, enabled);
    CHECK(fvm_object_call(context, microphone, "setUseEchoSuppression", 1, &argument, &result) == FVM_OK);
    int readback = -1;
    CHECK(fvm_avm1_microphone_echo_requested(context, &readback) == FVM_OK && readback == enabled);
}


/* EN: Generate deterministic original delayed PCM and verify suppression, release and rollback.
 * RU: Сгенерировать исходный задержанный PCM и проверить подавление, восстановление и откат. */
void exercise(FVM_Context *context, FVM_Object *microphone, Monitor &monitor)
{
    const unsigned int rate = FVM_AVM1_MICROPHONE_HIGH_HZ;
    const unsigned int comparison = FVM_AVM1_MICROPHONE_ECHO_REFERENCE_HZ;
    const unsigned int window = 64, delay = 32;
    short played[delay + window], captured[(window * rate + comparison - 1U) / comparison];
    unsigned long sequence = 17;
    for (size_t i = 0; i < delay + window; ++i)
    {
        sequence = (sequence * 1664525UL + 1013904223UL) & 0xffffffffUL;
        played[i] = sequence & 0x80000000UL ? 8192 : -8192;
    }
    for (size_t i = 0; i < sizeof(captured) / sizeof(*captured); ++i)
    {
        const size_t bin = ((i + 1U) * comparison - 1U) / rate;
        captured[i] = played[delay + (bin < window ? bin : window - 1U)] / 2;
    }
    FVM_MediaFrame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.kind = FVM_MEDIA_AUDIO;
    frame.data = reinterpret_cast<const unsigned char *>(captured);
    frame.size = sizeof(captured);
    frame.samples = sizeof(captured) / sizeof(*captured);
    frame.channels = 1;
    frame.sample_rate = rate;
    request(context, microphone, 0);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, played, delay + window) == FVM_OK);
    CHECK(monitor.blocks == 1 && monitor.tail == 4096);
    request(context, microphone, 1);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, played, delay + window) == FVM_OK);
    CHECK(monitor.blocks == 2 && monitor.tail == 1024);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, 0, 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, played,
        FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES + 1U) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, 0, played, 1) == FVM_INVALID_ARGUMENT);
    frame.sample_rate = rate - 1U;
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, played, delay + window) == FVM_INVALID_ARGUMENT);
    frame.sample_rate = rate;
    CHECK(monitor.blocks == 2 && monitor.stops == 0);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, played, delay + window) == FVM_OK);
    CHECK(monitor.blocks == 3 && monitor.tail == 1024);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, 0, 0) == FVM_OK);
    CHECK(monitor.blocks == 4 && monitor.tail == 4096);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, played, delay + window) == FVM_OK);
    CHECK(monitor.blocks == 5 && monitor.tail == 1024);
    for (size_t i = 0; i < frame.samples; ++i)
    {
        CHECK(std::abs(static_cast<int>(captured[i])) == 4096);
        captured[i] = 2048;
    }
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, played, delay + window) == FVM_OK);
    CHECK(monitor.blocks == 6 && monitor.tail == 2048);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, &frame, 0, 0) == FVM_OK);
    CHECK(monitor.blocks == 7 && monitor.tail == 2048);
    CHECK(fvm_avm1_microphone_frame(context, &frame) == FVM_OK);
    CHECK(monitor.blocks == 8 && monitor.tail == 2048);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, 0, 0, 0) == FVM_OK);
    CHECK(monitor.stops == 1);
    int readback = 0;
    CHECK(fvm_avm1_microphone_echo_requested(context, &readback) == FVM_OK && readback == 1);
}
}


/* [GC:] EN: Exercise one granted source and two independent contexts.
 * RU: Проверить один разрешённый источник и два независимых контекста. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0, *other = 0;
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_context_create(runtime, &other) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    int sentinel = 9;
    CHECK(fvm_avm1_microphone_echo_requested(0, &sentinel) == FVM_INVALID_ARGUMENT && sentinel == 9);
    CHECK(fvm_avm1_microphone_echo_requested(context, &sentinel) == FVM_NOT_FOUND && sentinel == 9);
    CHECK(fvm_avm1_microphone_frame_with_reference(context, 0, 0, 0) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_set_microphone_source(context, "Synthetic PCM") == FVM_OK);
    FVM_Value klass, microphone, arg, result;
    CHECK(fvm_get_global(context, "Microphone", &klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
    CHECK(fvm_object_call(context, klass.object, "get", 0, 0, &microphone) == FVM_OK && microphone.type == FVM_VALUE_OBJECT);
    CHECK(fvm_gc_pin(context, microphone.object) == FVM_OK);
    fvm_value_number(&arg, 44);
    CHECK(fvm_object_call(context, microphone.object, "setRate", 1, &arg, &result) == FVM_OK);
    Monitor monitor = {0, 0, 0};
    CHECK(fvm_script_sound_set_streaming_callback(context, observe, &monitor) == FVM_OK);
    CHECK(fvm_microphone::set_monitor(*microphone.object, true) == FVM_OK);
    unsigned int rate = 0;
    CHECK(fvm_avm1_microphone_rate(context, &rate) == FVM_OK && rate == FVM_AVM1_MICROPHONE_HIGH_HZ);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    exercise(context, microphone.object, monitor);
    CHECK(fvm_avm1_microphone_echo_requested(other, &sentinel) == FVM_NOT_FOUND && sentinel == 9);
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);
    CHECK(fvm_avm1_microphone_echo_requested(context, &sentinel) == FVM_NOT_FOUND && sentinel == 9);
    CHECK(fvm_avm1_set_microphone_source(context, "Replacement") == FVM_OK);
    CHECK(fvm_avm1_microphone_echo_requested(context, &sentinel) == FVM_OK && sentinel == 0);
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);
    CHECK(fvm_gc_unpin(context, microphone.object) == FVM_OK);
    CHECK(fvm_script_sound_set_streaming_callback(context, 0, 0) == FVM_OK);
    fvm_context_destroy(other);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    std::puts("PASS public microphone reference, suppression, release, invalid rollback and revocation");
    return EXIT_SUCCESS;
}
