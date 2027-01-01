/* Copyright (c) 2026 bhgv
 * EN: DVI1 worker delivery through real AVM1 callbacks and movie retirement.
 * RU: Доставка DVI1 через настоящие AVM1 callbacks и смену фильма.
 */
#define _POSIX_C_SOURCE 200809L
#define FVM_SCENE_FIXTURE_ONLY
#include "../swf_scene.cpp"
#include "../../src/styxrpc/player_input.h"
#include "../../src/styxrpc/playback_internal.h"
#include "flashvm/function.h"
#include "flashvm/execution_mode.h"
#include "flashvm/standard.h"
#include "flashvm/input.h"
#include "flashvm/mouse.h"
#include "flashvm/touch.h"
#include "input_fixture.h"
#include "client.h"
#include <cstdio>
#include <cstdlib>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); std::exit(1); } } while (0)

struct Oracle
{
    unsigned generation; /* Device open generation. */
    unsigned index; /* Next expected wire record. */
};


/* EN: Check actual callback order, coordinates, Key state and mapped contact.
 * RU: Проверить порядок вызовов, координаты, состояние Key и касание. */
static FVM_Result mark(FVM_Context *context, FVM_Object *, unsigned argc, const FVM_Value *argv,
    FVM_Value *out, void *state)
{
    Oracle &oracle = *static_cast<Oracle *>(state);
    if (oracle.index == 9 || oracle.index == 11) /* No focused field; RESET has no callback. */
    {
        ++oracle.index;
    }
    CHECK(oracle.index < TEST_INPUT_COUNT);
    StyxRpcInputEvent event;
    test_input_event(oracle.generation, oracle.index++, &event);
    unsigned id = event.kind == STYXRPC_INPUT_KEY ? (event.phase ? 1 : 2) :
        event.kind == STYXRPC_INPUT_WHEEL ? 6 :
        event.kind == STYXRPC_INPUT_TOUCH ? (event.phase == 1 ? 3 : event.phase == 2 ? 4 : 5) :
        (event.phase == 1 ? 4 : event.phase == 2 ? 3 : 5);
    CHECK(argc == 1 && argv[0].type == FVM_VALUE_NUMBER && argv[0].number == id);
    double x, y;
    CHECK(fvm_input_get_pointer(context, &x, &y) == FVM_OK);
    CHECK(x == event.x / STYXRPC_INPUT_SCALE && y == event.y / STYXRPC_INPUT_SCALE);
    if (event.kind == STYXRPC_INPUT_KEY || oracle.index == 13)
    {
        FVM_KeyboardState keys = {};
        keys.struct_size = sizeof(keys);
        CHECK(fvm_input_get_keyboard(context, &keys) == FVM_OK);
        if (oracle.index == 13)
        {
            CHECK(!keys.down[67] && !keys.last_code && !keys.caps_lock);
        }
        else
        {
            CHECK(keys.down[event.code] == event.phase && keys.last_ascii == (unsigned)event.value && keys.caps_lock);
        }
    }
    fvm_value_undefined(out);
    return FVM_OK;
}


/* EN: Define an actual AVM1 function executing markInput(id).
 * RU: Определить настоящую AVM1 функцию, выполняющую markInput(id). */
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


/* EN: Use Key/Mouse listener routes in an authored one-frame AVM1 movie.
 * RU: Использовать слушателей Key/Mouse в исходном однокадровом фильме AVM1. */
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
    ++p.scene_epoch;
    p.state = PLAYBACK_RUNNING;
}


/* EN: Poll one owner turn; no more than eight events.
 * RU: Один такт владельца; не более восьми событий. */
static void poll_input(FVM_PairedInput &input, FVM_StyxRpcPlayback &p, Oracle &oracle)
{
    unsigned start = oracle.index;
    int wait = -1, changed = 0;
    CHECK(fvm_paired_input_poll(&input, &p, &wait, &changed) == FVM_OK);
    CHECK(oracle.index - start <= FVM_PAIRED_INPUT_TURN + 2U);
    if (oracle.index != start)
    {
        CHECK(changed && wait == 0);
    }
}


/* EN: Wait briefly outside the owner, allowing the provider to fill the FIFO.
 * RU: Коротко ждать вне владельца, давая провайдеру заполнить FIFO. */
static void delay(long ns = 1000000L)
{
    struct timespec time = {0, ns};
    nanosleep(&time, 0);
}


/* EN: Check every callback after queue pressure, then verify held key and JIT.
 * RU: Проверить каждый callback после заполнения FIFO, удержанную клавишу и JIT. */
static void consume(FVM_PairedInput &input, FVM_StyxRpcPlayback &p, Oracle &oracle, FVM_ExecutionMode mode)
{
    poll_input(input, p, oracle);
    delay(150000000L);
    for (unsigned i = 0; i < 4000 && oracle.index < TEST_INPUT_COUNT; ++i)
    {
        poll_input(input, p, oracle);
        delay();
    }
    CHECK(oracle.index == TEST_INPUT_COUNT);
    FVM_KeyboardState keys = {};
    keys.struct_size = sizeof(keys);
    CHECK(fvm_input_get_keyboard(p.context, &keys) == FVM_OK && keys.down[66] && !keys.down[65]);
    unsigned long contacts = 0;
    CHECK(fvm_input_get_max_touch_points(p.context, &contacts) == FVM_OK && contacts == TEST_INPUT_CONTACTS);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(p.context, &stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
}


/* EN: Real connected namespace, three generations and cancellation before reopening.
 * RU: Реальное соединённое пространство имён, три поколения, отмена перед открытием. */
static void run(FVM_ExecutionMode mode, bool refusal)
{
    int fd[2], code;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(test_input_serve(fd[1], refusal ? 0 : 3));
    }
    close(fd[1]);
    StyxClient *session = styxclientmountfd(fd[0], 1024, "paired-input-test", "", 2000, 8);
    CHECK(session);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_StyxRpcPlayback p = {};
    FVM_PairedInput input = {};
    Oracle oracle = {1, 0};
    input.session = session;
    input.source.data = "input";
    input.source.control = "inputctl";
    input.source.contacts = refusal ? 1 : TEST_INPUT_CONTACTS;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    prepare(runtime, mode, p, oracle);
    if (refusal)
    {
        for (unsigned i = 0; i < 4000 && (!input.unavailable || input.worker); ++i)
        {
            poll_input(input, p, oracle);
            delay();
        }
        CHECK(input.unavailable && !input.worker && !oracle.index);
        for (unsigned i = 0; i < 15; ++i)
        {
            poll_input(input, p, oracle);
            CHECK(!input.worker && !oracle.index);
        }
    }
    else
    {
        consume(input, p, oracle, mode);
        p.state = PLAYBACK_PAUSED;
        for (unsigned i = 0; i < 4000 && input.worker; ++i)
        {
            poll_input(input, p, oracle);
            delay();
        }
        CHECK(!input.worker);
        p.state = PLAYBACK_RUNNING;
        poll_input(input, p, oracle);
        FVM_KeyboardState keys = {};
        keys.struct_size = sizeof(keys);
        unsigned long contacts = TEST_INPUT_CONTACTS;
        CHECK(fvm_input_get_keyboard(p.context, &keys) == FVM_OK && !keys.down[66]);
        CHECK(fvm_input_get_max_touch_points(p.context, &contacts) == FVM_OK && !contacts);
        CHECK(!input.worker && oracle.index == TEST_INPUT_COUNT);
        oracle.generation = 2;
        oracle.index = 0;
        consume(input, p, oracle, mode);
        fvm_context_destroy(p.context);
        p.context = 0;
        p.root = 0;
        oracle.generation = 3;
        oracle.index = 0;
        prepare(runtime, mode, p, oracle);
        consume(input, p, oracle, mode);
    }
    fvm_paired_input_stop(input.worker);
    styxclientshutdown(session);
    fvm_paired_input_destroy(input.worker);
    fvm_context_destroy(p.context);
    fvm_runtime_destroy(runtime);
    styxclientfree(session);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
}


/* EN: A misbehaving DVI1 producer must not cross-release the primary
 * mouse lane. No late promotion of a contact rejected at begin.
 * RU: Ошибочный источник DVI1 не должен отпускать чужое основное
 * нажатие. Не повышаем контакт, не получивший мышь при begin. */
static void overlap()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_PairedInputDelivery state = {};
    state.contacts = 2;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_input_set_multitouch_mode(context, FVM_MULTITOUCH_MODE_NONE) == FVM_OK);
    StyxRpcInputEvent mouse = {}, touch = {};
    mouse.kind = STYXRPC_INPUT_POINTER;
    mouse.code = STYXRPC_INPUT_PRIMARY;
    mouse.phase = FVM_MOUSE_EVENT_DOWN;
    touch.kind = STYXRPC_INPUT_TOUCH;
    touch.code = 1;
    touch.flags = STYXRPC_INPUT_PRIMARY;
    touch.phase = FVM_TOUCH_EVENT_BEGIN;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &mouse) == FVM_OK && state.primary);
    CHECK(fvm_paired_input_deliver(context, 0, &state, &touch) == FVM_OK && !state.emulated_primary);
    touch.phase = FVM_TOUCH_EVENT_END;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &touch) == FVM_OK && state.primary);
    mouse.phase = FVM_MOUSE_EVENT_UP;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &mouse) == FVM_OK && !state.primary);
    mouse.phase = FVM_MOUSE_EVENT_DOWN;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &mouse) == FVM_OK && state.primary);
    touch.phase = FVM_TOUCH_EVENT_BEGIN;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &touch) == FVM_OK && !state.emulated_primary);
    mouse.phase = FVM_MOUSE_EVENT_UP;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &mouse) == FVM_OK && !state.primary);
    touch.phase = FVM_TOUCH_EVENT_MOVE;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &touch) == FVM_OK && !state.primary && !state.emulated_primary);
    touch.phase = FVM_TOUCH_EVENT_END;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &touch) == FVM_OK && !state.primary);
    touch.phase = FVM_TOUCH_EVENT_BEGIN;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &touch) == FVM_OK && state.primary && state.emulated_primary);
    mouse.phase = FVM_MOUSE_EVENT_DOWN;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &mouse) == FVM_OK && state.primary);
    mouse.phase = FVM_MOUSE_EVENT_UP;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &mouse) == FVM_OK && state.primary && state.emulated_primary);
    touch.phase = FVM_TOUCH_EVENT_END;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &touch) == FVM_OK && !state.primary && !state.emulated_primary);
    CHECK(fvm_paired_input_reset(context, &state) == FVM_OK);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}


/* EN: Reject malformed lists and keep keyboard snapshots from moving a filtered pointer after RESET.
 * RU: Проверить неверные списки и запрет перемещения мыши клавишей после RESET. */
static void filters()
{
    const char *invalid[] = {0, "", "keyboard,", ",mouse", "touch,,mouse", "touch,touch", "Mouse",
        "touch, mouse", "mousex", "key", "keyboard,mouse,touch,keyboard"};
    for (unsigned i = 0; i < sizeof(invalid)/sizeof(invalid[0]); ++i)
    {
        CHECK(!fvm_paired_input_kinds(invalid[i]));
    }
    CHECK(fvm_paired_input_kinds("touch,keyboard") == (FVM_PAIRED_TOUCH | FVM_PAIRED_KEYBOARD));
    CHECK(fvm_paired_input_kinds("mouse") == FVM_PAIRED_MOUSE);
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_PairedInputDelivery state = {};
    StyxRpcInputEvent event = {};
    double x, y;
    CHECK(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_context_create(runtime, &context) == FVM_OK);
    state.ignore_key_pointer = 1;
    event.kind = STYXRPC_INPUT_RESET;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &event) == FVM_OK);
    CHECK(fvm_input_set_pointer(context, 13, 17) == FVM_OK);
    event.kind = STYXRPC_INPUT_KEY;
    event.code = 65;
    event.phase = 1;
    event.x = 29 * 256;
    event.y = 31 * 256;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &event) == FVM_OK && state.keyboard.down[65]);
    CHECK(fvm_input_get_pointer(context, &x, &y) == FVM_OK && x == 13 && y == 17);
    state.ignore_key_pointer = 0;
    event.phase = 0;
    CHECK(fvm_paired_input_deliver(context, 0, &state, &event) == FVM_OK && !state.keyboard.down[65]);
    CHECK(fvm_input_get_pointer(context, &x, &y) == FVM_OK && x == 29 && y == 31);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
}


/* EN: Exercise both execution modes and refused contact declaration.
 * RU: Проверить оба режима исполнения и отказ при неверном числе касаний. */
int main()
{
    filters();
    overlap();
    run(FVM_EXECUTION_INTERPRETER, false);
    if (fvm_jit_available())
    {
        run(FVM_EXECUTION_JIT, false);
    }
    run(FVM_EXECUTION_INTERPRETER, true);
    std::puts("PASS paired DVI1 -> AVM1");
    return 0;
}
