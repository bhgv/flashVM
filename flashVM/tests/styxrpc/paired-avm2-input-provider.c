/* Copyright (c) 2026 bhgv
 * EN: Deterministic independent DVI1 terminal, released after AVM2 readiness.
 * RU: Детерминированный независимый терминал DVI1, запуск после готовности AVM2.
 */
#define _POSIX_C_SOURCE 200809L
#include "input_tree.h"
#include "drivers/posix/fd.h"
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define KEY(d,k,c) {.kind=STYXRPC_INPUT_KEY,.phase=d,.code=k,.value=c}
#define PTR(d,k) {.kind=STYXRPC_INPUT_POINTER,.phase=d,.code=k,.x=150*256,.y=80*256}
#define RESET {.kind=STYXRPC_INPUT_RESET}
#define TOUCH(d,k,f,p) {.kind=STYXRPC_INPUT_TOUCH,.phase=d,.code=k,.flags=f, \
    .x=150*256,.y=80*256,.size_x=4*256,.size_y=6*256,.value=p}

static StyxRpcInputEvent sequence[] = {
    KEY(1,16,0), KEY(1,65,65), KEY(0,65,65), RESET, KEY(0,16,0),
    KEY(1,66,98), KEY(0,66,98),
    {.kind=STYXRPC_INPUT_TEXT,.length=4,.text={0xd0,0x96,0xc3,0xa9}},
    {.kind=STYXRPC_INPUT_TEXT,.length=4,.text={'s','k','i','p'}},
    PTR(2,2), RESET, PTR(3,2), PTR(2,2), PTR(3,2),
    PTR(2,1), RESET, PTR(3,1), PTR(2,1), PTR(3,1),
    {.kind=STYXRPC_INPUT_WHEEL,.x=150*256,.y=80*256,.value=-384},
    TOUCH(1,11,1,32768), TOUCH(1,11,1,32768), TOUCH(1,22,0,32768),
    TOUCH(1,33,0,32768), TOUCH(2,11,1,32768), TOUCH(3,22,0,32768),
    TOUCH(3,11,1,32768), TOUCH(1,11,1,32768), RESET,
    TOUCH(2,11,1,32768), TOUCH(3,11,1,32768),
    TOUCH(1,11,1,-1), TOUCH(3,11,1,-1), TOUCH(4,11,1,-1)
};

typedef struct Terminal
{
    int gate; /* Read end, released by the supervisor. */
    unsigned index; /* Next complete record. */
    unsigned opened, closed; /* Actual source lifetime. */
    int bad; /* Invalid overlap or gate. */
} Terminal;


/* EN: Admit exactly one capture; no stale second open.
 * RU: Допустить ровно один захват, без повторного старого открытия. */
static int open_terminal(void *state, void **handle)
{
    Terminal *terminal = state;
    if (terminal->opened++)
    {
        terminal->bad = 1;
        return 0;
    }
    *handle = terminal;
    return 1;
}


/* EN: Wait without blocking cancellation, deliver records and remain idle.
 * RU: Ждать с возможностью отмены, передать записи и остаться в ожидании. */
static int recv_terminal(void *handle, StyxRpcInputEvent *event, DvmInputCancel cancel, void *state)
{
    Terminal *terminal = handle;
    if (terminal->gate >= 0)
    {
        struct pollfd gate = {terminal->gate, POLLIN, 0};
        unsigned char byte;
        while (!cancel(state))
        {
            int ready = poll(&gate, 1, 10);
            if (ready > 0)
            {
                if (read(terminal->gate, &byte, 1) != 1 || byte != 1)
                {
                    terminal->bad = 1;
                    return 0;
                }
                close(terminal->gate);
                terminal->gate = -1;
                break;
            }
        }
    }
    if (terminal->index < sizeof(sequence)/sizeof(sequence[0]) && !cancel(state))
    {
        *event = sequence[terminal->index++];
        return 1;
    }
    while (!cancel(state))
    {
        poll(NULL, 0, 10);
    }
    return 0;
}


/* EN: Observe actual closure once the deferred read has retired.
 * RU: Наблюдать физическое закрытие после завершения отложенного чтения. */
static void close_terminal(void *handle)
{
    Terminal *terminal = handle;
    ++terminal->closed;
}


/* EN: Serve the independent connected namespace, verify exact lifetime.
 * RU: Обслужить независимое пространство имён, сверить время жизни. */
int main(int argc, char **argv)
{
    static const DvmInputDriver driver = {open_terminal, recv_terminal, close_terminal};
    Terminal terminal = {0};
    DvmInputTree *tree;
    StyxRpcServer *server;
    /* EN: End with a visible record even when the player filters touch.
     * RU: Завершить видимой записью даже при запрете касаний в плеере. */
    unsigned last = sizeof(sequence)/sizeof(sequence[0]) - 1;
    if (argc == 4 && !strcmp(argv[3], "keyboard"))
    {
        const StyxRpcInputEvent key = KEY(1,67,99);
        sequence[last] = key;
    }
    else if (argc == 4 && !strcmp(argv[3], "mouse"))
    {
        const StyxRpcInputEvent wheel = {.kind=STYXRPC_INPUT_WHEEL,.x=150*256,.y=80*256,.value=512};
        sequence[last] = wheel;
    }
    else if (argc != 3)
    {
        return 2;
    }
    terminal.gate = atoi(argv[2]);
    tree = dvm_input_tree_create(&driver, &terminal, 2);
    if (!tree)
    {
        return 1;
    }
    server = dvm_input_tree_serve(tree, phyposixfd(atoi(argv[1]), PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (!server)
    {
        dvm_input_tree_destroy(tree);
        close(terminal.gate);
        return 1;
    }
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    dvm_input_tree_destroy(tree);
    if (terminal.gate >= 0)
    {
        close(terminal.gate);
    }
    if (terminal.bad || terminal.opened != 1 || terminal.closed != 1 ||
        terminal.index != sizeof(sequence)/sizeof(sequence[0]))
    {
        fprintf(stderr, "DVI1 terminal opens=%u closes=%u records=%u bad=%d\n",
            terminal.opened, terminal.closed, terminal.index, terminal.bad);
        return 1;
    }
    puts("PASS DVI1 terminal retired");
    return 0;
}
