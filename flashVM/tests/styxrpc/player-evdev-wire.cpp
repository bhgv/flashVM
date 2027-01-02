/* Copyright (c) 2026 bhgv
 * EN: Real evdev normalization and mounted DVI1 through an AVM1 movie.
 * RU: Настоящая нормализация evdev и маунт DVI1 до фильма AVM1.
 */
#define _POSIX_C_SOURCE 200809L
#define FVM_SCENE_FIXTURE_ONLY
#include "../swf_scene.cpp"
#include "../../src/styxrpc/player_input.h"
#include "../../src/styxrpc/playback_internal.h"
#include "../../src/styxrpc/playback_clock.h"
#include "flashvm/execution_mode.h"
#include "flashvm/input.h"
#include "flashvm/mouse.h"
#include "flashvm/touch.h"
#include "input_evdev_fixture.h"
#include "drivers/posix/fd.h"
#include "client.h"
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); std::exit(1); } } while (0)

struct Oracle
{
    unsigned next; /* Next expected AVM1 callback. */
};


/* EN: Verify callback ID, pointer, held key and polling ASCII from Linux.
 * Secondary/middle have no AVM1 Key/Mouse listener route.
 * RU: Проверить ID вызова, указатель, удержание и ASCII из Linux.
 * У правой/средней кнопки нет маршрута слушателя Key/Mouse AVM1. */
static FVM_Result mark(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *argv,
    FVM_Value *out, void *state)
{
    static const unsigned expected[] = {1,1,1,2,2,4,3,4,5,6,1}; /* Listener sequence. */
    Oracle &oracle = *static_cast<Oracle *>(state);
    CHECK(oracle.next < sizeof(expected) / sizeof(expected[0]));
    unsigned index = oracle.next++;
    unsigned id = expected[index];
    CHECK(argc == 1 && argv[0].type == FVM_VALUE_NUMBER && argv[0].number == id);
    double x, y;
    CHECK(fvm_input_get_pointer(context, &x, &y) == FVM_OK);
    CHECK(x == (index < 5 ? 50 : index < 7 ? 57 : 60) &&
        y == (index < 5 ? 40 : index < 7 ? 35 : 39));
    FVM_KeyboardState keys = {};
    keys.struct_size = sizeof(keys);
    CHECK(fvm_input_get_keyboard(context, &keys) == FVM_OK);
    CHECK(keys.down[16] == (index < 4) && keys.down[65] == (index >= 1 && index <= 2));
    CHECK(keys.down[66] == (index == 10));
    CHECK(!keys.caps_lock && !keys.num_lock);
    if (index >= 1 && index <= 3)
    {
        CHECK(keys.last_ascii == 'A');
    }
    if (index == 10)
    {
        CHECK(keys.last_ascii == 'b' && keys.last_code == 66);
    }
    fvm_value_undefined(out);
    return FVM_OK;
}


/* EN: Make an authored AVM1 listener function calling markInput(id).
 * RU: Создать исходную AVM1-функцию слушателя с вызовом markInput(id). */
static void handler(FVM_Context *context, FVM_Object *listener, const char *name, unsigned id)
{
    unsigned char body[] = {
        0x96,5,0,7,0,0,0,0, 0x96,5,0,7,1,0,0,0,
        0x96,11,0,0,'m','a','r','k','I','n','p','u','t',0, 0x3d,0x17,0
    };
    body[4] = (unsigned char)id;
    FVM_Object *fn;
    FVM_Value value;
    CHECK(fvm_function_create_avm1(context, body, sizeof(body), 0, 0, listener, &fn) == FVM_OK);
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_OBJECT;
    value.object = fn;
    CHECK(fvm_object_set(context, listener, name, &value) == FVM_OK);
}


/* EN: Construct a one-frame SWF in memory, install AVM1 listeners.
 * RU: Собрать однокадровый SWF в памяти, установить слушателей AVM1. */
static void prepare(FVM_Runtime *runtime, FVM_ExecutionMode mode, FVM_StyxRpcPlayback &p, Oracle &oracle)
{
    Bytes tags, empty;
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes swf = movie(tags, 1);
    CHECK(fvm_context_create(runtime, &p.context) == FVM_OK);
    CHECK(fvm_execution_set_mode(p.context, mode, 0) == FVM_OK);
    CHECK(fvm_load_memory(p.context, swf.begin(), swf.size()) == FVM_OK);
    CHECK(fvm_standard_install(p.context) == FVM_OK);
    CHECK(fvm_swf_root(p.context, &p.root) == FVM_OK);
    CHECK(fvm_movieclip_advance(p.context, p.root, 1) == FVM_OK);
    CHECK(fvm_register_function(p.context, "markInput", mark, &oracle) == FVM_OK);
    FVM_Object *listener;
    CHECK(fvm_object_create(p.context, &listener) == FVM_OK);
    CHECK(fvm_input_add_key_listener(p.context, listener) == FVM_OK);
    CHECK(fvm_input_add_mouse_listener(p.context, listener) == FVM_OK);
    handler(p.context, listener, "onKeyDown", 1);
    handler(p.context, listener, "onKeyUp", 2);
    handler(p.context, listener, "onMouseDown", 3);
    handler(p.context, listener, "onMouseMove", 4);
    handler(p.context, listener, "onMouseUp", 5);
    handler(p.context, listener, "onMouseWheel", 6);
    p.scene_epoch = 1;
    p.state = PLAYBACK_RUNNING;
}


/* EN: Child owns the connection, serves the pipe-fed native fixture with a
 * final held B; initial state is borrowed until server teardown.
 * RU: Потомок владеет соединением; обслуживает нативный fixture из pipe
 * с последней удержанной B. Состояние заимствовано до завершения сервера. */
static void serve(int fd)
{
    int hold = 1;
    DvmInputTree *tree = dvm_input_tree_create(&test_evdev_driver, &hold, 0);
    CHECK(tree);
    StyxRpcServer *server = dvm_input_tree_serve(tree, phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    CHECK(server);
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    dvm_input_tree_destroy(tree);
}


/* EN: One owner poll; wait outside VM for asynchronous provider.
 * RU: Один опрос владельца; ожидание провайдера вне VM. */
static void poll_input(FVM_PairedInput &input, FVM_StyxRpcPlayback &p)
{
    int wait = -1, changed = 0;
    CHECK(fvm_paired_input_poll(&input, &p, &wait, &changed) == FVM_OK);
    struct timespec time = {0, 1000000L};
    nanosleep(&time, 0);
}


/* EN: Exercise AVM1 in the requested mode over a real Styx connection,
 * disconnect after the final held key, require owner reset without callbacks.
 * RU: Проверить AVM1 в заданном режиме через настоящее соединение Styx,
 * отключиться после удержания клавиши, потребовать сброс без callbacks. */
static void run(FVM_ExecutionMode mode)
{
    int fd[2], code;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        serve(fd[1]);
        _exit(0);
    }
    close(fd[1]);
    StyxClient *session = styxclientmountfd(fd[0], 1024, "paired-evdev-test", "", 2000, 8);
    CHECK(session);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_StyxRpcPlayback p = {};
    FVM_PairedInput input = {};
    Oracle oracle = {};
    input.session = session;
    input.source.data = "input";
    input.source.control = "inputctl";
    input.source.contacts = 0;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    prepare(runtime, mode, p, oracle);
    for (unsigned i = 0; i < 4000 && oracle.next < 11; ++i)
    {
        poll_input(input, p);
    }
    CHECK(oracle.next == 11 && input.admitted && !input.unavailable && !input.delivery.primary && !input.delivery.middle);
    CHECK(fvm_styxrpc_playback_worker_revision(&p) >= 12);
    int idle = -1;
    int changed = 0;
    CHECK(fvm_paired_input_poll(&input, &p, &idle, &changed) == FVM_OK && idle == -1 && !changed);

    unsigned long contacts = 16;
    CHECK(fvm_input_get_max_touch_points(p.context, &contacts) == FVM_OK && !contacts);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(p.context, &stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    styxclientshutdown(session);
    for (unsigned i = 0; i < 4000 && (input.worker || !input.unavailable || input.reset_pending); ++i)
    {
        poll_input(input, p);
    }
    CHECK(input.unavailable && !input.worker && !input.admitted && !input.reset_pending);
    for (unsigned i = 0; i < 15; ++i)
    {
        poll_input(input, p);
    }
    FVM_KeyboardState keys = {};
    keys.struct_size = sizeof(keys);
    CHECK(fvm_input_get_keyboard(p.context, &keys) == FVM_OK && !keys.down[66] && !keys.last_code);
    CHECK(oracle.next == 11 && !input.worker);
    fvm_context_destroy(p.context);
    fvm_runtime_destroy(runtime);
    styxclientfree(session);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
}


/* EN: Run interpreter and available JIT without physical input devices.
 * RU: Запустить интерпретатор и доступный JIT без физических устройств. */
int main()
{
    run(FVM_EXECUTION_INTERPRETER);
    if (fvm_jit_available())
    {
        run(FVM_EXECUTION_JIT);
    }
    std::puts("PASS evdev -> DVI1 VFS -> AVM1 and withdrawal");
    return 0;
}
