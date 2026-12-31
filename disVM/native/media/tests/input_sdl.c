/* Copyright (c) 2026 bhgv
 * EN: SDL focused source validation, concurrency and real mounted DVI1.
 * RU: Проверка источника SDL, синхронизации и настоящего маунта DVI1.
 */
#define SDL_MAIN_HANDLED
#include "input_sdl_fixture.h"
#include "drivers/posix/fd.h"
#include "styxrpc/vfs_client.h"
#include "client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); exit(1); } } while (0)


/* EN: Never cancel immediate known queue reads.
 * RU: Не отменять чтение заведомо заполненной очереди. */
static int never(void *state)
{
    (void)state;
    return 0;
}


/* EN: Force cancellation while source is idle, after three polls.
 * RU: Отменить ожидание пустого источника после трёх опросов. */
static int idle_cancel(void *state)
{
    unsigned *count = state;
    return ++*count >= 3;
}


/* EN: Check complete fixture against separate canonical oracle.
 * RU: Сверить fixture с отдельным каноническим эталоном. */
static void fixture(DvmSdlInput *source, Uint32 window, void *handle)
{
    CHECK(test_sdl_input_feed(source, window));
    for (unsigned i = 0; i < TEST_SDL_INPUT_EVENTS; ++i)
    {
        StyxRpcInputEvent event, expected;
        unsigned char actual_bytes[64], expected_bytes[64];
        CHECK(dvm_input_sdl.recv(handle, &event, never, NULL));
        test_sdl_input_expected(i, &expected);
        CHECK(styxrpc_input_encode(&event, actual_bytes, sizeof(actual_bytes)) &&
            styxrpc_input_encode(&expected, expected_bytes, sizeof(expected_bytes)));
        CHECK(!memcmp(actual_bytes, expected_bytes, sizeof(actual_bytes)));
    }
}


/* EN: Test refusal, fresh admission, cancellation, full FIFO and malformed
 * packets. No physical input or background hooks.
 * RU: Проверить отказ, новый допуск, отмену, FIFO и ошибочные пакеты.
 * Без физических устройств и фонового захвата. */
static void local(Uint32 window)
{
    CHECK(!dvm_sdl_input_create(0, 320, 160, 2, 1));
    CHECK(!dvm_sdl_input_create(window, DVM_SDL_INPUT_MAX_EXTENT+1U, 160, 2, 1));
    CHECK(!dvm_sdl_input_create(window, 320, 160, 17, 1));
    CHECK(!dvm_sdl_input_create(window, 320, 160, 2, 2));
    DvmSdlInput *source = dvm_sdl_input_create(window, 320, 160, 2, 1);
    CHECK(source && !dvm_sdl_input_admitted(source));
    void *handle = NULL, *other = NULL;
    SDL_Event move = {0};
    move.type = SDL_MOUSEMOTION;
    move.motion.windowID = window;
    DvmSdlInputView view = {200,100,20,10,160,80};
    CHECK(dvm_sdl_input_feed(source, &move, &view) == 0);
    CHECK(dvm_input_sdl.open(source, &handle) && dvm_sdl_input_admitted(source));
    CHECK(!dvm_input_sdl.open(source, &other) && !other);
    fixture(source, window, handle);
    unsigned polls = 0;
    StyxRpcInputEvent event;
    CHECK(!dvm_input_sdl.recv(handle, &event, idle_cancel, &polls) && polls == 3);
    dvm_input_sdl.close(handle);
    CHECK(!dvm_sdl_input_admitted(source) && dvm_input_sdl.open(source, &handle));
    fixture(source, window, handle);
    for (unsigned i = 0; i < DVM_SDL_INPUT_QUEUE; ++i)
    {
        move.motion.x = (int)i;
        CHECK(dvm_sdl_input_feed(source, &move, &view) == 1);
    }
    CHECK(dvm_sdl_input_feed(source, &move, &view) == -1);
    CHECK(!dvm_sdl_input_admitted(source) && !dvm_input_sdl.recv(handle, &event, never, NULL));
    CHECK(dvm_sdl_input_feed(source, &move, &view) == -1);
    dvm_input_sdl.close(handle);
    CHECK(dvm_input_sdl.open(source, &handle));
    polls = 0;
    CHECK(!dvm_input_sdl.recv(handle, &event, idle_cancel, &polls));
    SDL_Event text = {0};
    text.type = SDL_TEXTINPUT;
    text.text.windowID = window;
    memcpy(text.text.text, "\xC0\x80", 3);
    CHECK(dvm_sdl_input_feed(source, &text, NULL) == -1);
    CHECK(!dvm_input_sdl.recv(handle, &event, never, NULL));
    dvm_input_sdl.close(handle);
    CHECK(dvm_input_sdl.open(source, &handle));
    dvm_sdl_input_retire(source);
    CHECK(!dvm_sdl_input_admitted(source) && !dvm_input_sdl.recv(handle, &event, never, NULL));
    dvm_input_sdl.close(handle);
    CHECK(!dvm_input_sdl.open(source, &other));
    dvm_sdl_input_destroy(source);
}


/* EN: Two native contact IDs with equal low words must remain distinct.
 * Additional checks cover capacity, slot reuse, fractional wheel and reset.
 * RU: Два ID с одинаковыми младшими словами различаются. Проверяем лимит,
 * повторное использование слота, дробное колесо и reset. */
static void boundaries(Uint32 window)
{
    DvmSdlInput *source = dvm_sdl_input_create(window, 320, 160, 2, 1);
    void *handle = NULL;
    StyxRpcInputEvent record;
    SDL_Event event = {0};
    DvmSdlInputView view = {200,100,20,10,160,80};
    CHECK(source && dvm_input_sdl.open(source, &handle));
    event.type = SDL_FINGERUP;
    event.tfinger.windowID = window;
    event.tfinger.touchId = 0x100000001LL;
    event.tfinger.fingerId = 0x200000001LL;
    event.tfinger.x = event.tfinger.y = 0.5f;
    event.tfinger.pressure = -1.0f;
    CHECK(!dvm_sdl_input_feed(source, &event, &view));
    event.type = SDL_FINGERDOWN;
    CHECK(dvm_sdl_input_feed(source, &event, &view) == 1);
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.code == 1 &&
        record.flags == STYXRPC_INPUT_PRIMARY && record.value == STYXRPC_INPUT_PRESSURE_UNKNOWN);
    CHECK(!dvm_sdl_input_feed(source, &event, &view)); /* duplicate begin */
    event.tfinger.touchId = 0x200000001LL;
    event.tfinger.fingerId = 0x300000001LL;
    CHECK(dvm_sdl_input_feed(source, &event, &view) == 1);
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.code == 2 && !record.flags);
    event.type = SDL_FINGERUP;
    event.tfinger.touchId = 0x100000001LL;
    event.tfinger.fingerId = 0x200000001LL;
    CHECK(dvm_sdl_input_feed(source, &event, &view) == 1);
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.code == 1 && record.phase == 3);
    event.type = SDL_FINGERDOWN;
    event.tfinger.fingerId = 0x400000001LL;
    CHECK(dvm_sdl_input_feed(source, &event, &view) == 1);
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.code == 1 && !record.flags);
    event.tfinger.fingerId = 0x500000001LL;
    CHECK(dvm_sdl_input_feed(source, &event, &view) == -1);
    CHECK(!dvm_input_sdl.recv(handle, &record, never, NULL));
    dvm_input_sdl.close(handle);
    CHECK(dvm_input_sdl.open(source, &handle));
    memset(&event, 0, sizeof(event));
    event.type = SDL_MOUSEWHEEL;
    event.wheel.windowID = window;
    event.wheel.preciseY = 1.0f / 1024.0f;
    event.wheel.mouseX = 100;
    event.wheel.mouseY = 50;
    for (unsigned sign = 0; sign < 2; ++sign)
    {
        event.wheel.direction = sign ? SDL_MOUSEWHEEL_FLIPPED : SDL_MOUSEWHEEL_NORMAL;
        for (unsigned i = 0; i < 4; ++i)
        {
            CHECK(dvm_sdl_input_feed(source, &event, &view) == (i == 3));
        }
        CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.value == (sign ? -1 : 1));
    }
    memset(&event, 0, sizeof(event));
    event.type = SDL_WINDOWEVENT;
    event.window.windowID = window;
    event.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    CHECK(dvm_sdl_input_feed(source, &event, NULL) == 1);
    CHECK(!dvm_sdl_input_feed(source, &event, NULL));
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.kind == STYXRPC_INPUT_RESET);
    unsigned polls = 0;
    CHECK(!dvm_input_sdl.recv(handle, &record, idle_cancel, &polls));
    event.window.event = SDL_WINDOWEVENT_CLOSE;
    CHECK(dvm_sdl_input_feed(source, &event, NULL) == -1 && !dvm_sdl_input_admitted(source));
    dvm_input_sdl.close(handle);
    CHECK(!dvm_input_sdl.open(source, &handle));
    dvm_sdl_input_destroy(source);
}


/* EN: Open before a window exists, bind/rebind and discard old events.
 * RU: Открыть до появления окна, менять привязку и отбрасывать старый ввод. */
static void late_binding(Uint32 window)
{
    DvmSdlInput *source = dvm_sdl_input_create_unbound(2);
    void *handle = NULL;
    StyxRpcInputEvent record;
    SDL_Event event = {0};
    DvmSdlInputTransform map = {200, 100, 0.5, 2.0, 10.25, -3.75};
    unsigned polls = 0;
    CHECK(!dvm_sdl_input_create_unbound(17));
    CHECK(source && dvm_input_sdl.open(source, &handle));
    event.type = SDL_MOUSEMOTION;
    event.motion.x = 41;
    event.motion.y = 23;
    CHECK(!dvm_sdl_input_feed_transformed(source, &event, &map));
    CHECK(!dvm_sdl_input_bind(source, 0, 100, 0, 0));
    CHECK(dvm_sdl_input_bind(source, window, 160, 100, 1));
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.kind == STYXRPC_INPUT_RESET);
    event.motion.windowID = window;
    CHECK(dvm_sdl_input_feed_transformed(source, &event, &map) == 1);
    /* Unchanged binding retains the pending event and original focus. */
    CHECK(dvm_sdl_input_bind(source, window, 160, 100, 0));
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) &&
        record.kind == STYXRPC_INPUT_POINTER && record.x == 7872 && record.y == 10816);
    CHECK(dvm_sdl_input_feed_transformed(source, &event, &map) == 1);
    CHECK(dvm_sdl_input_bind(source, 0, 0, 0, 0));
    CHECK(!dvm_sdl_input_feed_transformed(source, &event, &map));
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.kind == STYXRPC_INPUT_RESET);
    CHECK(!dvm_input_sdl.recv(handle, &record, idle_cancel, &polls));
    CHECK(dvm_sdl_input_bind(source, window + 1, 200, 100, 1));
    CHECK(!dvm_sdl_input_feed_transformed(source, &event, &map));
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.kind == STYXRPC_INPUT_RESET);
    event.motion.windowID = window + 1;
    CHECK(dvm_sdl_input_feed_transformed(source, &event, &map) == 1);
    CHECK(dvm_input_sdl.recv(handle, &record, never, NULL) && record.x == 7872 && record.y == 10816);
    dvm_sdl_input_retire(source);
    CHECK(!dvm_sdl_input_bind(source, window, 160, 100, 1));
    dvm_input_sdl.close(handle);
    dvm_sdl_input_destroy(source);
}


/* EN: Server thread uses an owned transport and borrowed tree until joined.
 * RU: Поток сервера владеет транспортом и заимствует дерево до join. */
typedef struct Service
{
    DvmInputTree *tree; /* Borrowed between start and join. */
    int fd;            /* Transferred connected descriptor. */
    SDL_atomic_t done; /* Published after tree has no live server. */
} Service;


/* EN: Run real Styx server, never call SDL video/event APIs in this thread.
 * RU: Обслужить настоящий Styx без SDL video/event API в этом потоке. */
static int serve_thread(void *state)
{
    Service *service = state;
    StyxRpcServer *server = dvm_input_tree_serve(service->tree,
        phyposixfd(service->fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (!server)
    {
        SDL_AtomicSet(&service->done, 1);
        return 1;
    }
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    SDL_AtomicSet(&service->done, 1);
    return 0;
}


/* EN: Run a window-thread fixture while a real data fid is mounted. Dummy
 * backend exercises SDL lifetime and thread primitives, not physical focus.
 * RU: Fixture потока окна при настоящем маунте. Dummy проверяет жизненный
 * цикл и синхронизацию SDL, не физический фокус. */
static int serve(Uint32 window, int fd)
{
    DvmSdlInput *source = dvm_sdl_input_create(window, 320, 160, 2, 1);
    CHECK(source);
    Service service = {0};
    service.tree = dvm_sdl_input_tree_create(source);
    service.fd = fd;
    CHECK(service.tree);
    SDL_Thread *thread = SDL_CreateThread(serve_thread, "dvi1-server", &service);
    CHECK(thread);
    for (unsigned i = 0; i < 5000 && !SDL_AtomicGet(&service.done) && !dvm_sdl_input_admitted(source); ++i)
    {
        SDL_Delay(1);
    }
    CHECK(dvm_sdl_input_admitted(source) && test_sdl_input_feed(source, window));
    for (unsigned i = 0; i < 12000 && !SDL_AtomicGet(&service.done); ++i)
    {
        SDL_Delay(1);
    }
    CHECK(SDL_AtomicGet(&service.done));
    int status;
    SDL_WaitThread(thread, &status);
    dvm_input_tree_destroy(service.tree);
    dvm_sdl_input_destroy(source);
    return status;
}


/* EN: Read actual fragmented VFS stream and compare exact DVI1 bytes.
 * RU: Читать настоящий раздробленный VFS-поток и сверить байты DVI1. */
static void consume(int fd)
{
    StyxClient *session = styxclientmountfd(fd, 1024, "sdl-input", "", 3000, 8);
    StyxRpcVfsFile *ctl = NULL, *data = NULL;
    size_t used;
    char meta[128];
    CHECK(session && styxrpc_vfs_open(session, "inputctl", STYXRPC_FILE_READ, &ctl) == STYXRPC_IO_OK);
    CHECK(styxrpc_vfs_file_read(ctl, 0, meta, sizeof(meta), &used) == STYXRPC_IO_OK &&
        used == 20 && !memcmp(meta, "enc dvi1\ncontacts 2\n", used));
    styxrpc_vfs_close(ctl, 0);
    CHECK(styxrpc_vfs_open(session, "input", STYXRPC_FILE_READ, &data) == STYXRPC_IO_OK);
    uint64_t offset = 0;
    for (unsigned i = 0; i < TEST_SDL_INPUT_EVENTS; ++i)
    {
        StyxRpcInputEvent expected;
        unsigned char actual[64], bytes[64];
        test_sdl_input_expected(i, &expected);
        CHECK(styxrpc_input_encode(&expected, bytes, sizeof(bytes)));
        for (size_t pos = 0; pos < sizeof(actual);)
        {
            size_t count = sizeof(actual)-pos;
            if (count > 7)
            {
                count = 7;
            }
            CHECK(styxrpc_vfs_file_read(data, offset, actual+pos, count, &used) == STYXRPC_IO_OK && used == count);
            pos += used;
            offset += used;
        }
        CHECK(!memcmp(actual, bytes, sizeof(actual)));
    }
    styxrpc_vfs_close(data, 0);
    styxclientshutdown(session);
    styxclientfree(session);
}


/* EN: Only child uses SDL dummy video. Real callers delegate their own window.
 * RU: Только потомок использует dummy video. Реальный хост выдаёт своё окно. */
static int window_service(int fd)
{
    SDL_SetMainReady();
    CHECK(!SDL_setenv("SDL_VIDEODRIVER", "dummy", 1) && !SDL_Init(SDL_INIT_VIDEO));
    SDL_Window *window = SDL_CreateWindow("test DVI1", 0, 0, 200, 100, SDL_WINDOW_HIDDEN);
    CHECK(window);
    Uint32 id = SDL_GetWindowID(window);
    int status = 0;
    if (fd < 0)
    {
        local(id);
        boundaries(id);
        late_binding(id);
    }
    else
    {
        status = serve(id, fd);
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}


/* EN: FD form is a mounted fixture; no args tests direct and SDK wire paths.
 * RU: FD-форма для маунта; без аргументов проверяются direct и SDK wire. */
int main(int argc, char **argv)
{
    if (argc == 2)
    {
        return window_service(atoi(argv[1]));
    }
    CHECK(argc == 1 && !window_service(-1));
    int fd[2], code;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(window_service(fd[1]));
    }
    close(fd[1]);
    consume(fd[0]);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
    puts("PASS SDL focused DVI1 and mounted wire");
    return 0;
}
