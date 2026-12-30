/* Copyright (c) 2026 bhgv
 * EN: Validate evdev normalization, loss and cancellation; real Styx service.
 * RU: Проверить нормализацию evdev, потерю и отмену; реальная служба Styx.
 */
#define _POSIX_C_SOURCE 200809L
#include "input_evdev_fixture.h"
#include "drivers/posix/fd.h"
#include "styxrpc/vfs_client.h"
#include "client.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #test); exit(1); } } while (0)


/* EN: Translate an authored evdev record on an explicitly selected source.
 * RU: Преобразовать исходную запись evdev на явно выбранном источнике. */
static int event(DvmEvdevMapper *mapper, unsigned source, unsigned short type,
    unsigned short code, int value, StyxRpcInputEvent *out)
{
    struct input_event native;
    memset(&native, 0, sizeof(native));
    native.type = type;
    native.code = code;
    native.value = value;
    return dvm_evdev_translate(mapper, source, &native, out);
}


/* EN: Check configuration validation, including path refusal before open.
 * RU: Проверить параметры, в том числе отказ пути до открытия. */
static void config(void)
{
    DvmEvdevConfig c = {{"/dev/input/event1", "/dev/input/event2"}, 2, 1, DVM_EVDEV_MAX_EXTENT};
    CHECK(dvm_evdev_config_valid(&c));
    c.paths[1] = c.paths[0];
    CHECK(!dvm_evdev_config_valid(&c));
    c.paths[1] = "/tmp/event2";
    CHECK(!dvm_evdev_config_valid(&c));
    c.paths[1] = "/dev/input/event2/../event3";
    CHECK(!dvm_evdev_config_valid(&c));
    c.paths[1] = "/dev/input/event2";
    c.height++;
    CHECK(!dvm_evdev_config_valid(&c));
    c.height = 1;
    c.count = 0;
    CHECK(!dvm_evdev_config_valid(&c));
    c.count = DVM_EVDEV_MAX_DEVICES + 1U;
    CHECK(!dvm_evdev_config_valid(&c));
    c.count = 1;
    c.paths[0] = "/dev/input/event4294967295";
    void *handle = NULL;
    CHECK(!dvm_input_evdev.open(&c, &handle) && !handle);
}


/* EN: Verify aggregate held slots, repeat and lock/ASCII state; exact bounds,
 * high-resolution wheel deduplication and terminal synchronization loss.
 * RU: Проверить общие удержания, повторы/регистры/ASCII, границы,
 * отсутствие удвоения точного колеса и потерю синхронизации. */
static void map(void)
{
    DvmEvdevMapper mapper;
    StyxRpcInputEvent out[DVM_EVDEV_BATCH];
    dvm_evdev_mapper_init(&mapper, 2, DVM_EVDEV_MAX_EXTENT, 1);
    CHECK(event(&mapper, 0, EV_KEY, KEY_A, 0, out) == 0);
    CHECK(event(&mapper, 0, EV_KEY, KEY_LEFTSHIFT, 1, out) == 1 && out[0].code == 16);
    CHECK(event(&mapper, 0, EV_KEY, KEY_RIGHTSHIFT, 1, out) == 0);
    CHECK(event(&mapper, 1, EV_KEY, KEY_LEFTSHIFT, 1, out) == 0);
    CHECK(event(&mapper, 0, EV_KEY, KEY_LEFTSHIFT, 0, out) == 0);
    CHECK(event(&mapper, 0, EV_KEY, KEY_RIGHTSHIFT, 0, out) == 0);
    CHECK(event(&mapper, 0, EV_KEY, KEY_A, 1, out) == 1 && out[0].value == 'A');
    CHECK(event(&mapper, 0, EV_KEY, KEY_A, 1, out) == 0);
    CHECK(event(&mapper, 0, EV_KEY, KEY_A, 2, out) == 1 && out[0].value == 'A');
    CHECK(event(&mapper, 1, EV_KEY, KEY_LEFTSHIFT, 0, out) == 1 && !out[0].phase);
    CHECK(event(&mapper, 0, EV_KEY, KEY_A, 0, out) == 1 && out[0].value == 'a');
    CHECK(event(&mapper, 0, EV_KEY, KEY_CAPSLOCK, 1, out) == 1 && out[0].flags == STYXRPC_INPUT_CAPS);
    CHECK(event(&mapper, 0, EV_KEY, KEY_CAPSLOCK, 2, out) == 1 && out[0].flags == STYXRPC_INPUT_CAPS);
    CHECK(event(&mapper, 0, EV_KEY, KEY_NUMLOCK, 1, out) == 1 &&
        out[0].flags == (STYXRPC_INPUT_CAPS | STYXRPC_INPUT_NUM));
    CHECK(event(&mapper, 0, EV_KEY, KEY_KP3, 1, out) == 1 && out[0].value == '3');
    CHECK(event(&mapper, 0, EV_KEY, BTN_LEFT, 1, out) == 1 && out[0].phase == 2);
    CHECK(event(&mapper, 1, EV_KEY, BTN_LEFT, 1, out) == 0);
    CHECK(event(&mapper, 0, EV_KEY, BTN_LEFT, 0, out) == 0);
    CHECK(event(&mapper, 1, EV_KEY, BTN_LEFT, 0, out) == 1 && out[0].phase == 3);
    CHECK(event(&mapper, 0, EV_REL, REL_X, INT32_MAX, out) == 0);
    CHECK(event(&mapper, 0, EV_REL, REL_Y, INT32_MIN, out) == 0);
    CHECK(event(&mapper, 0, EV_KEY, BTN_MIDDLE, 1, out) == 2 &&
        out[0].x == INT32_MAX - 255 && !out[0].y && out[1].code == 2 && out[1].phase == 2);
    CHECK(event(&mapper, 0, EV_REL, REL_X, INT32_MIN, out) == 0);
    CHECK(event(&mapper, 0, EV_SYN, SYN_REPORT, 0, out) == 1 && !out[0].x);
#ifdef REL_WHEEL_HI_RES
    mapper.sources[0].highres = 1;
    CHECK(event(&mapper, 0, EV_REL, REL_WHEEL, 1, out) == 0);
    int sum = 0;
    for (unsigned i = 0; i < 120; ++i)
    {
        CHECK(event(&mapper, 0, EV_REL, REL_WHEEL_HI_RES, 1, out) == 1);
        sum += out[0].value;
    }
    CHECK(sum == 256 && !mapper.sources[0].wheel_fraction);
    for (unsigned i = 0; i < 120; ++i)
    {
        CHECK(event(&mapper, 0, EV_REL, REL_WHEEL_HI_RES, -1, out) == 1);
        sum += out[0].value;
    }
    CHECK(!sum && !mapper.sources[0].wheel_fraction);
#endif
    CHECK(event(&mapper, 1, EV_REL, REL_WHEEL, INT32_MAX, out) == -1);
    CHECK(event(&mapper, 0, EV_SYN, SYN_DROPPED, 0, out) == -1);
}


/* EN: Cancel an idle capture after a few poll checks.
 * RU: Отменить ожидание пустого захвата после нескольких проверок. */
static int cancel(void *state)
{
    unsigned *checks = state;
    return ++*checks >= 4;
}


/* EN: Exercise production poll loop cancellation and sticky terminal state.
 * RU: Проверить отмену настоящего poll и фиксированную терминальную ошибку. */
static void idle(void)
{
    DvmEvdevCapture *capture = calloc(1, sizeof(*capture));
    int fds[2];
    CHECK(capture && !pipe(fds));
    dvm_evdev_mapper_init(&capture->mapper, 1, 1, 1);
    capture->fd[0] = fds[0];
    CHECK(!fcntl(fds[0], F_SETFL, O_NONBLOCK));
    unsigned checks = 0;
    StyxRpcInputEvent e;
    CHECK(!dvm_evdev_capture_recv(capture, &e, cancel, &checks) && capture->failed);
    checks = 0;
    CHECK(!dvm_evdev_capture_recv(capture, &e, cancel, &checks) && !checks);
    dvm_evdev_capture_close(capture);
    close(fds[1]);
}


/* EN: Serve the test-only evdev pipe tree on the owned connected descriptor.
 * RU: Обслужить дерево тестового evdev на переданном дескрипторе. */
static int serve(int fd)
{
    DvmInputTree *tree = dvm_input_tree_create(&test_evdev_driver, NULL, 0);
    CHECK(tree);
    StyxRpcServer *server = dvm_input_tree_serve(tree, phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    CHECK(server);
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    dvm_input_tree_destroy(tree);
    return 0;
}


/* EN: Read exact records from real Styx VFS, compare independent oracle, then
 * require sticky error on SYN_DROPPED, not later native bytes.
 * RU: Прочитать записи Styx VFS, сверить независимый эталон, проверить
 * фиксированную ошибку SYN_DROPPED вместо последующих нативных байтов. */
static void consume(StyxClient *session)
{
    StyxRpcVfsFile *ctl = NULL, *data = NULL;
    char meta[128];
    size_t used;
    CHECK(styxrpc_vfs_open(session, "inputctl", STYXRPC_FILE_READ, &ctl) == STYXRPC_IO_OK);
    CHECK(styxrpc_vfs_file_read(ctl, 0, meta, sizeof(meta), &used) == STYXRPC_IO_OK &&
        used == strlen("enc dvi1\ncontacts 0\n") && !memcmp(meta, "enc dvi1\ncontacts 0\n", used));
    styxrpc_vfs_close(ctl, 0);
    CHECK(styxrpc_vfs_open(session, "input", STYXRPC_FILE_READ, &data) == STYXRPC_IO_OK);
    unsigned char actual[STYXRPC_INPUT_BYTES], expected[STYXRPC_INPUT_BYTES];
    uint64_t offset = 0;
    for (unsigned i = 0; i < TEST_EVDEV_EVENTS; ++i)
    {
        StyxRpcInputEvent e;
        test_evdev_expected(i, &e);
        CHECK(styxrpc_input_encode(&e, expected, sizeof(expected)));
        for (size_t pos = 0; pos < sizeof(actual);)
        {
            size_t n = sizeof(actual) - pos;
            if (n > 9)
            {
                n = 9;
            }
            CHECK(styxrpc_vfs_file_read(data, offset, actual + pos, n, &used) == STYXRPC_IO_OK && used == n);
            pos += used;
            offset += used;
        }
        CHECK(!memcmp(actual, expected, sizeof(actual)));
    }
    CHECK(styxrpc_vfs_file_read(data, offset, actual, sizeof(actual), &used) != STYXRPC_IO_OK && !used);
    CHECK(styxrpc_vfs_file_read(data, offset, actual, sizeof(actual), &used) != STYXRPC_IO_OK && !used);
    styxrpc_vfs_close(data, 0);
}


/* EN: Standalone tests or mounted Limbo fixture, selected by inherited FD.
 * RU: Автономные тесты либо fixture маунта Limbo по переданному FD. */
int main(int argc, char **argv)
{
    if (argc == 2)
    {
        return serve(atoi(argv[1]));
    }
    CHECK(argc == 1);
    config();
    map();
    idle();
    int fd[2], code = 0;
    CHECK(!socketpair(AF_UNIX, SOCK_STREAM, 0, fd));
    pid_t pid = fork();
    CHECK(pid >= 0);
    if (!pid)
    {
        close(fd[0]);
        _exit(serve(fd[1]));
    }
    close(fd[1]);
    StyxClient *session = styxclientmountfd(fd[0], 1024, "evdev-fixture", "", 2000, 8);
    CHECK(session);
    consume(session);
    consume(session); /* Explicit reopening starts a fresh kernel sequence. */
    styxclientshutdown(session);
    styxclientfree(session);
    CHECK(waitpid(pid, &code, 0) == pid && WIFEXITED(code) && !WEXITSTATUS(code));
    puts("PASS evdev mapper and mounted wire");
    return 0;
}
