/* Copyright (c) 2026 bhgv
 * EN: Patterned ordered input with idle cancellation and exclusive re-admission.
 * RU: Упорядоченный тестовый ввод с отменой ожидания и исключительным допуском.
 */
#define _POSIX_C_SOURCE 200809L
#include "input_fixture.h"
#include "drivers/posix/fd.h"
#include <stdio.h>
#include <string.h>
#include <time.h>


typedef struct Fixture
{
    unsigned opens; /* Successful data opens. */
    unsigned closes; /* Actual closes. */
    unsigned index; /* Next event in current generation. */
    int bad; /* Overlap detected. */
} Fixture;


/* EN: Short bounded test wait, not a VM owner wait.
 * RU: Короткое ожидание теста, не ожидание владельца VM. */
static void delay(void)
{
    struct timespec time = {0, 1000000L};
    nanosleep(&time, NULL);
}


/* EN/RU: Contract in input_fixture.h. / Контракт в input_fixture.h. */
void test_input_event(unsigned generation, unsigned index, StyxRpcInputEvent *event)
{
    memset(event, 0, sizeof(*event));
    event->x = (int32_t)(generation * 100U + index) * 256;
    event->y = -320;
    if (index == 0 || index == 1 || index == 10 || index == TEST_INPUT_COUNT - 1U)
    {
        event->kind = STYXRPC_INPUT_KEY;
        event->phase = index != 1;
        event->code = index == 10 ? 67U : index == TEST_INPUT_COUNT - 1U ? 66U : 65U;
        event->value = (int32_t)event->code;
        event->flags = STYXRPC_INPUT_CAPS;
    }
    else if (index == 2 || index == 3 || index == 5)
    {
        event->kind = STYXRPC_INPUT_POINTER;
        event->code = STYXRPC_INPUT_PRIMARY;
        event->phase = index == 2 ? 2 : index == 3 ? 1 : 3;
    }
    else if (index == 4)
    {
        event->kind = STYXRPC_INPUT_WHEEL;
        event->value = -384; /* -1.5 lines. */
    }
    else if (index >= 6 && index <= 8)
    {
        event->kind = STYXRPC_INPUT_TOUCH;
        event->code = 9;
        event->phase = index - 5U;
        event->flags = STYXRPC_INPUT_PRIMARY;
        event->value = STYXRPC_INPUT_PRESSURE_UNKNOWN;
    }
    else if (index == 9)
    {
        event->kind = STYXRPC_INPUT_TEXT;
        event->x = event->y = 0;
        event->length = 2;
        event->text[0] = 0xd0;
        event->text[1] = 0xb0;
    }
    else if (index == 11)
    {
        event->kind = STYXRPC_INPUT_RESET;
        event->x = event->y = 0;
    }
    else
    {
        event->kind = STYXRPC_INPUT_POINTER;
        event->code = STYXRPC_INPUT_PRIMARY;
        event->phase = 1;
    }
}


/* EN: Fresh event sequence on each admitted reader, no overlap.
 * RU: Новый поток при каждом допуске, без перекрывающихся открытий. */
static int open_input(void *state, void **handle)
{
    Fixture *fixture = state;
    if (fixture->opens != fixture->closes)
    {
        fixture->bad = 1;
        return 0;
    }
    ++fixture->opens;
    fixture->index = 0;
    *handle = fixture;
    return 1;
}


/* EN: Deliver ordered events, then block until exact cancellation. Delay
 * return to reproduce clunk retirement race.
 * RU: Выдать события по порядку, затем ждать точную отмену; задержать возврат
 * для воспроизведения гонки clunk. */
static int recv_input(void *handle, StyxRpcInputEvent *event, DvmInputCancel cancel, void *state)
{
    Fixture *fixture = handle;
    if (fixture->index == TEST_INPUT_COUNT)
    {
        while (!cancel(state))
        {
            delay();
        }
        for (unsigned i = 0; i < 50; ++i)
        {
            delay();
        }
        return 0;
    }
    test_input_event(fixture->opens, fixture->index++, event);
    return 1;
}


/* EN: Count actual device release after any deferred callback returns.
 * RU: Учесть фактическое закрытие после возврата отложенного callback. */
static void close_input(void *handle)
{
    Fixture *fixture = handle;
    ++fixture->closes;
}


/* EN/RU: Contract in input_fixture.h. / Контракт в input_fixture.h. */
int test_input_serve(int fd, unsigned opens)
{
    static const DvmInputDriver driver = {open_input, recv_input, close_input};
    Fixture fixture = {0};
    DvmInputTree *tree = dvm_input_tree_create(&driver, &fixture, TEST_INPUT_CONTACTS);
    if (!tree)
    {
        return 1;
    }
    StyxRpcServer *server = dvm_input_tree_serve(tree, phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (!server)
    {
        dvm_input_tree_destroy(tree);
        return 1;
    }
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    dvm_input_tree_destroy(tree);
    if (fixture.bad || fixture.opens != opens || fixture.closes != opens)
    {
        fprintf(stderr, "input provider opened=%u closed=%u expected=%u bad=%d\n",
            fixture.opens, fixture.closes, opens, fixture.bad);
        return 1;
    }
    return 0;
}
