/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify camera and microphone visibility in real HTTP and HTTPS
 * guest domains with host-controlled sources and no physical devices.
 * RU: Проверить камеру и микрофон в гостевых доменах HTTP и HTTPS с
 * управляемыми источниками хоста без физических устройств.
 */
#include "avm2_fixture.hpp"
#include "../src/standard/microphone.hpp"
#include "../src/swf/script_sound.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/script.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/avm1_camera.h"
#include "flashvm/avm1_microphone.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/stage_video.h"
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "capture:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;


/* EN: One rooted closure per read. / RU: По замыканию на каждое чтение. */
enum Closure
{
    CameraNames = 1, /* Camera enumeration / Список камер. */
    MicNames,        /* Audio enumeration / Список микрофонов. */
    CameraGet,       /* Camera acquisition / Выдача камеры. */
    MicGet,          /* Microphone acquisition / Выдача микрофона. */
    End              /* Slot count / Число слотов. */
};


/* EN: Build a SWF of the requested version with four public ABC closures.
 * RU: Создать SWF версии version с четырьмя открытыми замыканиями ABC. */
Bytes film(unsigned char version)
{
    const char *names[] = {"Camera","Microphone","names","getCamera","getMicrophone",
        "flash.media","scanVideo","scanAudio","tryVideo","tryAudio"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,11};
    Bytes abc(prefix, prefix + sizeof(prefix));
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char ns[] = {3,0x16,0,0x16,6,0,11};
    abc.insert(abc.end(), ns, ns + sizeof(ns));
    for (unsigned char i = 1; i < 11; ++i)
    {
        abc.push_back(7);
        abc.push_back(i < 3 ? 2 : 1);
        abc.push_back(i);
    }
    abc.push_back(End);
    abc.insert(abc.end(), End * 4, 0);
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(), script, script + sizeof(script));
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(6+i),0,i,0,0};
        abc.insert(abc.end(), trait, trait + sizeof(trait));
        const unsigned char code[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(), code, code + sizeof(code));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc, 0, 2, 1, 0, 1, &init[0], init.size());
    const unsigned char cameras[] = {0x60,1,0x66,3,0x48};
    const unsigned char microphones[] = {0x60,2,0x66,3,0x48};
    const unsigned char camera[] = {0x60,1,0x46,4,0,0x48};
    const unsigned char microphone[] = {0x60,2,0x46,5,0,0x48};
    body(abc, CameraNames, 1, 1, 1, 1, cameras, sizeof(cameras));
    body(abc, MicNames, 1, 1, 1, 1, microphones, sizeof(microphones));
    body(abc, CameraGet, 1, 1, 1, 1, camera, sizeof(camera));
    body(abc, MicGet, 1, 1, 1, 1, microphone, sizeof(microphone));
    return movie(abc, 0, false, version);
}


/* [GC:] EN: Invoke method in clip's own domain, returning the borrowed result.
 * RU: Вызвать method в домене clip и вернуть заимствованное значение out. */
FVM_Result read(FVM_Object *clip, Closure method, FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner, plan->entries[0].state.values[method].object,
        receiver, 0, 0, 1024*1024, 0, work, out);
}


/* [GC:] EN: Check both names and the actual source objects for clip.
 * RU: Проверить имена и сами объекты camera и mic для clip. */
bool inspect(FVM_Object *clip, const char *camera, const char *mic)
{
    const char *labels[] = {camera, mic};
    for (unsigned i = 0; i < 2; ++i)
    {
        FVM_Value names, value;
        CHECK(read(clip, i ? MicNames : CameraNames, names) == FVM_OK);
        CHECK(names.type == FVM_VALUE_OBJECT && names.object->resource_kind == FVM_RESOURCE_ARRAY);
        CHECK(names.object->indexed.size() == (labels[i] ? 1U : 0U));
        if (labels[i])
        {
            const FVM_Value &name = names.object->indexed[0];
            CHECK(name.type == FVM_VALUE_STRING && !std::strcmp(name.string, labels[i]));
        }
        CHECK(read(clip, i ? MicGet : CameraGet, value) == FVM_OK);
        CHECK(labels[i] ? value.type == FVM_VALUE_OBJECT &&
            value.object == (i ? clip->owner->avm1_microphone : clip->owner->avm1_camera) :
            value.type == FVM_VALUE_NULL);
    }
    return true;
}


/* EN: Count complete mono blocks and stops in userdata, without retaining PCM.
 * RU: Считать полные моно-блоки и остановки в userdata, не сохраняя PCM. */
FVM_Result observe(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *command, void *userdata)
{
    unsigned *counts = static_cast<unsigned *>(userdata);
    if (command->operation == FVM_SCRIPT_SOUND_STOP)
    {
        ++counts[1];
        return FVM_OK;
    }
    if (!command->pcm || command->pcm_channels != 1 || command->pcm_frames != 4)
    {
        return FVM_ERROR;
    }
    ++counts[0];
    return FVM_OK;
}


/* [GC:] EN: Publish synthetic pixels and mono PCM from the approved devices
 * on context and record the displayed frame revision in plane.
 * RU: Передать тестовые пиксели и моно PCM разрешённых источников в context
 * и сохранить ревизию отображаемого кадра в plane. */
bool feed(FVM_Context *context, FVM_StageVideoInfo &plane)
{
    CHECK(fvm_stage_video_configure(context, 1) == FVM_OK);
    CHECK(fvm_stage_video_attach_camera(context, 0, context->avm1_camera) == FVM_OK);
    unsigned char rgba[] = {7, 11, 13, 255};
    FVM_MediaFrame frame;
    std::memset(&frame, 0, sizeof(frame));
    frame.kind = FVM_MEDIA_VIDEO;
    frame.data = rgba;
    frame.size = frame.stride = sizeof(rgba);
    frame.width = frame.height = 1;
    CHECK(fvm_avm1_camera_frame(context, &frame) == FVM_OK);
    plane.struct_size = sizeof(plane);
    CHECK(fvm_stage_video_info(context, 0, &plane) == FVM_OK && plane.attached && plane.frame_bytes == 4);
    short samples[] = {1, -2, 3, -4};
    std::memset(&frame, 0, sizeof(frame));
    frame.kind = FVM_MEDIA_AUDIO;
    frame.data = reinterpret_cast<const unsigned char *>(samples);
    frame.channels = 1;
    frame.samples = 4;
    frame.size = sizeof(samples);
    CHECK(fvm_avm1_microphone_rate(context, &frame.sample_rate) == FVM_OK && frame.sample_rate == 0);
    CHECK(fvm_microphone::set_monitor(*context->avm1_microphone, true) == FVM_OK);
    CHECK(fvm_avm1_microphone_rate(context, &frame.sample_rate) == FVM_OK && frame.sample_rate > 0);
    CHECK(fvm_avm1_microphone_frame(context, &frame) == FVM_OK);
    return true;
}


/* [GC:] EN: Play two domains on one context with independently selected grants.
 * Test source replacement and verify the actual engine under the selected profile.
 * RU: Запустить два домена в одном context с независимыми разрешениями.
 * Проверить замену источника и фактический движок engine при профиле profile. */
bool run(FVM_Context *context, unsigned char version, FVM_AVM2ApiProfile profile, FVM_ExecutionMode engine)
{
    const Bytes main = film(version);
    const Bytes sub = film(version == 35 ? 36 : 35);
    const char http[] = "http://example.test/clip.swf";
    const char https[] = "https://example.test/clip.swf";
    const char other[] = "https://example.test:9443/clip.swf";
    const char local[] = "test.swf";
    FVM_Object *root = 0, *child = 0;
    CHECK(fvm_context_set_avm2_api_profile(context, profile) == FVM_OK);
    CHECK(fvm_execution_set_mode(context, engine, 0) == FVM_OK);
    CHECK(fvm_load_memory(context, &main[0], main.size()) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK);
    CHECK(fvm_movieclip_set_source(context, root, http, sizeof(http)-1) == FVM_OK);
    CHECK(fvm_movieclip_advance(context, root, 1) == FVM_OK);
    CHECK(fvm_movieclip_load_swf(context, &sub[0], sub.size(), "child", &child) == FVM_OK);
    FVM_ObjectRootScope retained(context, child);
    CHECK(fvm_movieclip_set_source(context, child, https, sizeof(https)-1) == FVM_OK);
    CHECK(fvm_movieclip_advance(context, child, 1) == FVM_OK);
    CHECK(inspect(root, 0, 0) && inspect(child, 0, 0));
    CHECK(fvm_avm2_set_camera_source_for_movie(context, child, "camera") == FVM_OK);
    CHECK(fvm_avm2_set_microphone_source_for_movie(context, root, "mic") == FVM_OK);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(inspect(root, 0, "mic") && inspect(child, "camera", 0));
    CHECK(fvm_movieclip_set_source(context, child, other, sizeof(other)-1) == FVM_OK);
    CHECK(inspect(child, 0, 0));
    CHECK(fvm_movieclip_set_source(context, child, local, sizeof(local)-1) == FVM_OK);
    CHECK(fvm_avm2_set_camera_source_for_movie(context, child, "bad") == FVM_UNSUPPORTED);
    CHECK(fvm_avm2_set_microphone_source_for_movie(context, 0, "bad") == FVM_INVALID_ARGUMENT);
    CHECK(inspect(root, 0, "mic") && inspect(child, 0, 0));
    CHECK(fvm_movieclip_set_source(context, child, https, sizeof(https)-1) == FVM_OK);
    CHECK(inspect(child, "camera", 0));
    unsigned counts[2] = {0, 0};
    CHECK(fvm_script_sound_set_streaming_callback(context, observe, counts) == FVM_OK);
    FVM_StageVideoInfo plane;
    CHECK(feed(context, plane));
    const unsigned long revision = plane.revision;
    CHECK(fvm_avm2_set_camera_source_for_movie(context, root, "other") == FVM_OK);
    CHECK(fvm_stage_video_info(context, 0, &plane) == FVM_OK && !plane.attached);
    unsigned char stale[4] = {0, 0, 0, 0};
    CHECK(fvm_stage_video_copy(context, 0, revision, stale, sizeof(stale)) == FVM_NOT_FOUND);
    CHECK(fvm_avm2_set_microphone_source_for_movie(context, child, "audio") == FVM_OK);
    CHECK(counts[0] == 1 && counts[1] == 1);
    CHECK(inspect(root, "other", 0) && inspect(child, 0, "audio"));
    CHECK(feed(context, plane));
    CHECK(fvm_avm1_set_camera_source(context, 0) == FVM_OK);
    CHECK(fvm_stage_video_info(context, 0, &plane) == FVM_OK && !plane.attached);
    CHECK(fvm_avm1_set_microphone_source(context, 0) == FVM_OK);
    CHECK(counts[0] == 2 && counts[1] == 2);
    CHECK(fvm_script_sound_set_streaming_callback(context, 0, 0) == FVM_OK);
    CHECK(fvm_avm1_microphone_frame(context, 0) == FVM_NOT_FOUND);
    CHECK(fvm_avm1_camera_frame(context, 0) == FVM_NOT_FOUND);
    CHECK(fvm_gc_collect(context, 0) == FVM_OK);
    CHECK(inspect(root, 0, 0) && inspect(child, 0, 0));
    CHECK(fvm_avm1_set_camera_source(context, "all") == FVM_OK);
    CHECK(fvm_avm1_set_microphone_source(context, "all") == FVM_OK);
    CHECK(inspect(root, "all", "all") && inspect(child, "all", "all"));
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(context, &stats) == FVM_OK);
    CHECK(engine == FVM_EXECUTION_JIT && fvm_jit_available() ?
        stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
    return true;
}
}


/* EN: Compare both SWF versions and three caps on both engines.
 * RU: Сравнить обе версии SWF и три профиля в обоих движках. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO, FVM_AVM2_API_FP23, FVM_AVM2_API_FP25};
    bool ok = true;
    for (unsigned i = 0; i < 12 && ok; ++i)
    {
        FVM_Context *context = 0;
        ok = fvm_context_create(runtime, &context) == FVM_OK &&
            run(context, static_cast<unsigned char>(35 + i % 2), profiles[(i / 2) % 3],
                i < 6 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT);
        fvm_context_destroy(context);
    }
    fvm_runtime_destroy(runtime);
    std::printf("Capture URL 12 domain pairs %s (JIT %d)\n", ok ? "PASS" : "FAIL", fvm_jit_available());
    return ok ? 0 : 1;
}
