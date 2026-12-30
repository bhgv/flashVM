/* Copyright (c) 2026 bhgv
 * EN: Exclusive test camera with complete patterned frames and delayed cancellation.
 * RU: Эксклюзивная тестовая камера с полными кадрами и задержанной отменой.
 */
#define _POSIX_C_SOURCE 200809L
#include "camera_fixture.h"
#include "drivers/posix/fd.h"
#include <stdio.h>
#include <time.h>


/* EN: Capture state lives in separate provider process until server destruction.
 * RU: Состояние захвата живёт в отдельном процессе до уничтожения сервера. */
typedef struct Fixture
{
    unsigned opened; /* Successful admissions. */
    unsigned closed; /* Completed actual closes. */
    unsigned frame; /* Frames supplied in current generation. */
    int bad; /* Invalid device operation. */
} Fixture;


/* EN: One short wait while cancellation is pending.
 * RU: Короткое ожидание до отмены. */
static void delay(void)
{
    struct timespec time = {0, 1000000L};
    nanosleep(&time, NULL);
}


/* EN/RU: Contract in camera_fixture.h. / Контракт в camera_fixture.h. */
unsigned char test_camera_byte(unsigned generation, unsigned frame, size_t offset)
{
    return offset % 4 == 3 ? 255 : (unsigned char)((offset + 31U * generation + 13U * frame) % 256U);
}


/* EN: Refuse every overlapping or wrong-format open.
 * RU: Отклонить перекрывающееся открытие или неверный формат. */
static int open_camera(void *state, unsigned width, unsigned height, void **handle)
{
    Fixture *fixture = state;
    if (fixture->opened != fixture->closed || width != TEST_CAMERA_WIDTH || height != TEST_CAMERA_HEIGHT)
    {
        fixture->bad = 1;
        return 0;
    }
    ++fixture->opened;
    fixture->frame = 0;
    *handle = fixture;
    return 1;
}


/* EN: Deliver two patterned frames then wait for cancellation; delay final close.
 * RU: Выдать два кадра с узором, затем ждать отмену; задержать закрытие. */
static int recv_camera(void *handle, unsigned char *rgba, size_t size,
    DvmCameraCancel cancel, void *state)
{
    Fixture *fixture = handle;
    if (size != TEST_CAMERA_BYTES)
    {
        fixture->bad = 1;
        return 0;
    }
    if (fixture->frame >= 2)
    {
        unsigned i;
        while (!cancel(state))
        {
            delay();
        }
        for (i = 0; i < 50; ++i)
        {
            delay();
        }
        return 0;
    }
    size_t i;
    for (i = 0; i < size; ++i)
    {
        rgba[i] = test_camera_byte(fixture->opened, fixture->frame, i);
    }
    ++fixture->frame;
    return 1;
}


/* EN: Record driver close after its deferred callback returns.
 * RU: Учесть закрытие драйвера после возврата отложенного callback. */
static void close_camera(void *handle)
{
    Fixture *fixture = handle;
    ++fixture->closed;
}


/* EN/RU: Contract in camera_fixture.h. / Контракт в camera_fixture.h. */
int test_camera_serve(int fd, unsigned opens)
{
    static const DvmCameraDriver driver = {open_camera, recv_camera, close_camera};
    Fixture fixture = {0};
    DvmCameraTree *tree = dvm_camera_tree_create(&driver, &fixture, TEST_CAMERA_WIDTH, TEST_CAMERA_HEIGHT);
    if (!tree)
    {
        return 1;
    }
    StyxRpcServer *server = dvm_camera_tree_serve(tree, phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (!server)
    {
        dvm_camera_tree_destroy(tree);
        return 1;
    }
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    dvm_camera_tree_destroy(tree);
    if (fixture.bad || fixture.opened != opens || fixture.closed != opens)
    {
        fprintf(stderr, "camera provider opened=%u closed=%u expected=%u bad=%d\n",
            fixture.opened, fixture.closed, opens, fixture.bad);
        return 1;
    }
    return 0;
}
