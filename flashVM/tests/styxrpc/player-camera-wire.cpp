/* Copyright (c) 2026 bhgv
 * EN: Real paired camera controller and AVM1 against a separate DisVM frame provider.
 * RU: Настоящий контроллер камеры и AVM1 с отдельным провайдером кадров DisVM.
 */
#define _POSIX_C_SOURCE 200809L
#define FVM_SCENE_FIXTURE_ONLY
#include "../swf_scene.cpp"
#include "../../src/standard/movieclip_video.hpp"
#include "../../src/standard/bitmap_state.hpp"
#include "../../src/standard/movieclip_storage.hpp"
#include "../../src/swf/video.hpp"
#include "../../src/styxrpc/player_camera.h"
#include "../../src/styxrpc/playback_internal.h"
#include "../../src/standard/camera.hpp"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "camera_fixture.h"
#include "client.h"
#include <cstdio>
#include <cstdlib>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); std::exit(1); } } while (0)


/* EN: Short bounded test wait; the owner itself never waits for RPC.
 * RU: Короткое ожидание теста; сам владелец не ждёт RPC. */
static void delay()
{
    struct timespec time = {0, 1000000L};
    nanosleep(&time, 0);
}


/* EN: Build an authored one-frame Video SWF, install standard globals and grant.
 * RU: Построить однокадровый SWF с Video, установить классы и разрешение. */
static void prepare(FVM_Runtime *runtime, FVM_ExecutionMode mode, FVM_StyxRpcPlayback &p,
    FVM_PairedCamera &camera)
{
    Bytes tags, definition, empty;
    u16(definition, 1);
    u16(definition, 0);
    u16(definition, TEST_CAMERA_WIDTH);
    u16(definition, TEST_CAMERA_HEIGHT);
    definition.push_back(0);
    definition.push_back(FVM_VIDEO_EMPTY);
    tag(tags, FVM_SWF_DEFINE_VIDEO, definition);
    tag(tags, 26, place(0x22, 1, 1, 0, 0, "preview"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes swf = movie(tags, 1);
    CHECK(fvm_context_create(runtime, &p.context) == FVM_OK);
    CHECK(fvm_execution_set_mode(p.context, mode, 0) == FVM_OK);
    CHECK(fvm_load_memory(p.context, swf.begin(), swf.size()) == FVM_OK);
    CHECK(fvm_standard_install(p.context) == FVM_OK);
    CHECK(fvm_swf_root(p.context, &p.root) == FVM_OK);
    CHECK(fvm_movieclip_advance(p.context, p.root, 1) == FVM_OK);
    CHECK(fvm_paired_camera_setup(&camera, p.context) == FVM_OK);
    ++p.scene_epoch;
    p.state = PLAYBACK_RUNNING;
}


/* EN: Execute actual AVM1 this.attachVideo(Camera.get()) using source-authored ActionPush
 * instructions, not a compiled resource. Return current object via native class.
 * RU: Выполнить AVM1 this.attachVideo(Camera.get()) ручными ActionPush, не
 * скомпилированным ресурсом. Вернуть текущий объект через нативный класс. */
static FVM_Object *guest_camera(FVM_Context *context, FVM_Object *root, FVM_ExecutionMode mode)
{
    static const unsigned char actions[] = {
        0x96,5,0,7,0,0,0,0, /* No arguments. */
        0x96,8,0,0,'C','a','m','e','r','a',0, 0x1c,
        0x96,5,0,0,'g','e','t',0, 0x52,
        0x96,11,0,7,1,0,0,0,0,'t','h','i','s',0, 0x1c,
        0x96,13,0,0,'a','t','t','a','c','h','V','i','d','e','o',0, 0x52,0x17,0
    };
    FVM_Value video;
    CHECK(fvm_object_get(context, root, "preview", &video) == FVM_OK && video.type == FVM_VALUE_OBJECT);
    CHECK(fvm_avm1_execute_receiver(context, actions, sizeof(actions), video.object) == FVM_OK);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(context, &stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    FVM_Value klass, camera;
    CHECK(fvm_get_global(context, "Camera", &klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
    CHECK(fvm_object_call(context, klass.object, "get", 0, 0, &camera) == FVM_OK &&
        camera.type == FVM_VALUE_OBJECT);
    return camera.object;
}


/* EN: Poll one owner turn; camera route must never fail during normal operation.
 * RU: Опросить владельца; нормальный маршрут камеры не должен отказывать. */
static void poll_camera(FVM_PairedCamera &camera, FVM_StyxRpcPlayback &p)
{
    int wait = -1;
    CHECK(fvm_paired_camera_poll(&camera, &p, &wait) == FVM_OK && !camera.unavailable);
    if (camera.worker)
    {
        CHECK(wait >= 0 && wait <= 10);
    }
}


/* EN: Wait for latest second frame and compare every copied RGBA byte on the owner.
 * RU: Дождаться последнего второго кадра и сверить каждый байт RGBA у владельца. */
static void picture(FVM_PairedCamera &camera, FVM_StyxRpcPlayback &p,
    FVM_Object *object, unsigned generation)
{
    const fvm_camera::State *source = fvm_camera::state(p.context, object);
    CHECK(source);
    for (unsigned i = 0; i < 4000; ++i)
    {
        poll_camera(camera, p);
        if (source->pixels.size() == TEST_CAMERA_BYTES && source->pixels[0] == test_camera_byte(generation, 1, 0))
        {
            CHECK(source->width == TEST_CAMERA_WIDTH && source->height == TEST_CAMERA_HEIGHT);
            for (size_t j = 0; j < source->pixels.size(); ++j)
            {
                CHECK(source->pixels[j] == test_camera_byte(generation, 1, j));
            }
            FVM_Value video;
            FVM_Object *data = 0, *symbol = 0, *surface = 0;
            CHECK(fvm_object_get(p.context, p.root, "preview", &video) == FVM_OK &&
                video.type == FVM_VALUE_OBJECT && fvm_movieclip_video_state(video.object, data, symbol) &&
                fvm_movieclip_storage::private_object(data, "swf_video_surface", surface) == FVM_OK);
            FVM_BitmapState *bitmap = fvm_bitmap_pixels(surface);
            CHECK(bitmap && bitmap->width == TEST_CAMERA_WIDTH && bitmap->height == TEST_CAMERA_HEIGHT &&
                bitmap->pixels.size() == TEST_CAMERA_BYTES);
            for (size_t j = 0; j < bitmap->pixels.size(); ++j)
            {
                CHECK(bitmap->pixels[j] == test_camera_byte(generation, 1, j));
            }
            FVM_Value muted;
            CHECK(fvm_object_get(p.context, object, "muted", &muted) == FVM_OK &&
                muted.type == FVM_VALUE_BOOLEAN && !muted.boolean);
            return;
        }
        delay();
    }
    CHECK(false);
}


/* EN: Pause until reader exits; source is muted on the first resumed owner turn.
 * RU: Пауза до завершения читателя; mute в первом возобновлённом такте. */
static void pause_camera(FVM_PairedCamera &camera, FVM_StyxRpcPlayback &p, FVM_Object *object)
{
    p.state = PLAYBACK_PAUSED;
    for (unsigned i = 0; i < 4000 && camera.worker; ++i)
    {
        poll_camera(camera, p);
        delay();
    }
    CHECK(!camera.worker);
    p.state = PLAYBACK_RUNNING;
    poll_camera(camera, p);
    const fvm_camera::State *source = fvm_camera::state(p.context, object);
    CHECK(source && source->pixels.empty() && !camera.worker);
}


/* EN: Exercise explicit grant, pause/reopen and replacement with separate context.
 * RU: Проверить явное разрешение, паузу/повторное открытие и замену контекста. */
static void run_movie(StyxClient *session, FVM_ExecutionMode mode)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_StyxRpcPlayback p = {};
    FVM_PairedCamera camera = {};
    camera.session = session;
    const char *args[] = {"camera", "cameractl", "17", "19"};
    char *values[4];
    for (unsigned i = 0; i < 4; ++i)
    {
        values[i] = const_cast<char *>(args[i]);
    }
    CHECK(fvm_paired_camera_parse(&camera.source, values));
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    prepare(runtime, mode, p, camera);
    FVM_Object *object = guest_camera(p.context, p.root, mode);
    picture(camera, p, object, 1);
    pause_camera(camera, p, object);
    picture(camera, p, object, 2);
    fvm_context_destroy(p.context);
    p.context = 0;
    p.root = 0;
    prepare(runtime, mode, p, camera);
    object = guest_camera(p.context, p.root, mode);
    picture(camera, p, object, 3);
    fvm_paired_camera_stop(camera.worker);
    styxclientshutdown(session);
    fvm_paired_camera_destroy(camera.worker);
    fvm_context_destroy(p.context);
    fvm_runtime_destroy(runtime);
}


/* EN: One actual socket connection/provider per execution mode.
 * RU: Отдельное соединение и провайдер для каждого режима исполнения. */
static void test_mode(FVM_ExecutionMode mode)
{
    int fd[2], code;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(test_camera_serve(fd[1], 3));
    }
    close(fd[1]);
    StyxClient *session = styxclientmountfd(fd[0], 1024, "paired-camera-test", "", 2000, 8);
    CHECK(session);
    run_movie(session, mode);
    styxclientfree(session);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
}


/* EN: A geometry disagreement is a terminal refusal before data admission.
 * Repeated owner polls cannot reopen the device, and Camera.get becomes null.
 * RU: Несовпадение геометрии терминально до открытия данных; повторные такты
 * не открывают устройство, а Camera.get возвращает null. */
static void test_refusal()
{
    int fd[2], code;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(test_camera_serve(fd[1], 0));
    }
    close(fd[1]);
    StyxClient *session = styxclientmountfd(fd[0], 1024, "camera-refusal", "", 2000, 8);
    CHECK(session);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_StyxRpcPlayback p = {};
    FVM_PairedCamera camera = {};
    camera.session = session;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    camera.source.data = "camera";
    camera.source.control = "cameractl";
    camera.source.width = TEST_CAMERA_WIDTH + 1;
    camera.source.height = TEST_CAMERA_HEIGHT;
    prepare(runtime, FVM_EXECUTION_INTERPRETER, p, camera);
    for (unsigned i = 0; i < 4000 && !camera.unavailable; ++i)
    {
        int wait = -1;
        CHECK(fvm_paired_camera_poll(&camera, &p, &wait) == FVM_OK);
        delay();
    }
    CHECK(camera.unavailable && !camera.worker);
    for (unsigned i = 0; i < 10; ++i)
    {
        int wait = -1;
        CHECK(fvm_paired_camera_poll(&camera, &p, &wait) == FVM_OK && !camera.worker);
    }
    FVM_Value klass, object;
    CHECK(fvm_get_global(p.context, "Camera", &klass) == FVM_OK &&
        fvm_object_call(p.context, klass.object, "get", 0, 0, &object) == FVM_OK && object.type == FVM_VALUE_NULL);
    fvm_context_destroy(p.context);
    fvm_runtime_destroy(runtime);
    styxclientshutdown(session);
    styxclientfree(session);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
}


/* EN: Exercise interpreter and native JIT when available.
 * RU: Проверить интерпретатор и нативный JIT при наличии. */
int main()
{
    test_mode(FVM_EXECUTION_INTERPRETER);
    if (fvm_jit_available())
    {
        test_mode(FVM_EXECUTION_JIT);
    }
    test_refusal();
    std::puts("PASS paired camera RGBA -> AVM1");
    return 0;
}
