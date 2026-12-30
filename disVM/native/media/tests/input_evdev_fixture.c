/* Copyright (c) 2026 bhgv
 * EN: Test-only kernel-record pipes; real receiver and canonical oracle.
 * RU: Тестовые каналы записей ядра; реальный приёмник и эталон.
 */
#define _POSIX_C_SOURCE 200809L
#include "input_evdev_fixture.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


typedef struct Fixture
{
    DvmEvdevCapture *capture; /* Receiver owns read fd. */
    int writer; /* Keep pipe alive until explicit stream retirement. */
} Fixture;


typedef struct NativeRecord
{
    unsigned short type; /* evdev event type. */
    unsigned short code; /* evdev event code. */
    int value; /* evdev payload. */
} NativeRecord;


static const NativeRecord records[] = { /* Authored native transitions, not a binary fixture. */
    {EV_KEY, KEY_LEFTSHIFT, 1}, {EV_KEY, KEY_A, 1}, {EV_KEY, KEY_A, 2},
    {EV_KEY, KEY_A, 0}, {EV_KEY, KEY_LEFTSHIFT, 0},
    {EV_REL, REL_X, 7}, {EV_REL, REL_Y, -5}, {EV_KEY, BTN_LEFT, 1},
    {EV_REL, REL_X, 3}, {EV_REL, REL_Y, 4}, {EV_SYN, SYN_REPORT, 0},
    {EV_KEY, BTN_LEFT, 0}, {EV_KEY, BTN_MIDDLE, 1}, {EV_KEY, BTN_MIDDLE, 0},
    {EV_KEY, BTN_RIGHT, 1}, {EV_KEY, BTN_RIGHT, 0}, {EV_REL, REL_WHEEL, -2},
    {EV_SYN, SYN_DROPPED, 0}, {EV_KEY, KEY_B, 1}
};


/* EN/RU: Contract in input_evdev_fixture.h. / Контракт в input_evdev_fixture.h. */
void test_evdev_expected(unsigned index, StyxRpcInputEvent *event)
{
    static const unsigned kind[] = {1,1,1,1,1,2,2,2,2,2,2,2,3};
    static const unsigned phase[] = {1,1,1,0,0,1,2,1,3,2,3,3,0};
    static const unsigned code[] = {16,65,65,65,16,1,1,1,1,2,2,3,0};
    memset(event, 0, sizeof(*event));
    event->kind = kind[index];
    event->phase = phase[index];
    event->code = code[index];
    event->x = (index < 5 ? 50 : index < 7 ? 57 : 60) * 256;
    event->y = (index < 5 ? 40 : index < 7 ? 35 : 39) * 256;
    event->value = index >= 1 && index <= 3 ? 65 : index == 12 ? -512 : 0;
}


/* EN: Open a fresh synthetic kernel stream. No native device is opened.
 * State nonnull selects final held key without immediate sync loss; write
 * fixed native records before admission, retaining the writer.
 * RU: Открыть новый синтетический поток ядра; физическое устройство не
 * открывать. При ненулевом state оставить удержанную клавишу вместо
 * немедленной потери синхронизации; записать всё до допуска. */
static int open_fixture(void *state, void **handle)
{
    int hold = state != NULL; /* Owner fixture waits at the final held key. */
    Fixture *fixture = calloc(1, sizeof(*fixture));
    DvmEvdevCapture *capture = calloc(1, sizeof(*capture));
    int fds[2];
    if (!fixture || !capture || pipe(fds))
    {
        free(fixture);
        free(capture);
        return 0;
    }
    dvm_evdev_mapper_init(&capture->mapper, 1, 101, 81);
    capture->fd[0] = fds[0];
    fixture->writer = fds[1];
    fixture->capture = capture;
    if (fcntl(fds[0], F_SETFL, O_NONBLOCK) < 0)
    {
        close(fds[1]);
        dvm_evdev_capture_close(capture);
        free(fixture);
        return 0;
    }
    for (unsigned i = 0; i < sizeof(records) / sizeof(records[0]); ++i)
    {
        if (hold && records[i].type == EV_SYN && records[i].code == SYN_DROPPED)
        {
            continue;
        }
        struct input_event native;
        memset(&native, 0, sizeof(native));
        native.type = records[i].type;
        native.code = records[i].code;
        native.value = records[i].value;
        if (write(fds[1], &native, sizeof(native)) != (ssize_t)sizeof(native))
        {
            close(fds[1]);
            dvm_evdev_capture_close(capture);
            free(fixture);
            return 0;
        }
    }
    *handle = fixture;
    return 1;
}


/* EN: Exercise the exact production receiver with synthetic descriptors.
 * RU: Использовать настоящий приёмник с синтетическими дескрипторами. */
static int recv_fixture(void *handle, StyxRpcInputEvent *event, DvmInputCancel cancel, void *state)
{
    Fixture *fixture = handle;
    return dvm_evdev_capture_recv(fixture->capture, event, cancel, state);
}


/* EN: Release fixture after all deferred use of its reader.
 * RU: Освободить тестовый источник после завершения отложенного чтения. */
static void close_fixture(void *handle)
{
    Fixture *fixture = handle;
    close(fixture->writer);
    dvm_evdev_capture_close(fixture->capture);
    free(fixture);
}


const DvmInputDriver test_evdev_driver = {open_fixture, recv_fixture, close_fixture}; /* Test publication. */
