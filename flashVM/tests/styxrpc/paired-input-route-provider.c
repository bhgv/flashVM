/* Copyright (c) 2026 bhgv
 * EN: Two terminal generations with held keys/buttons at retirement.
 * RU: Два поколения терминала с удержанными клавишами/кнопками при отзыве.
 */
#define _POSIX_C_SOURCE 200809L
#include "input_tree.h"
#include "drivers/posix/fd.h"
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>

#define KEY(d,k) {.kind=STYXRPC_INPUT_KEY,.phase=d,.code=k,.value=k}
#define PTR(d,k) {.kind=STYXRPC_INPUT_POINTER,.phase=d,.code=k,.x=150*256,.y=80*256}

static const StyxRpcInputEvent first[] = {
    KEY(0,65), KEY(1,65), KEY(0,65), PTR(2,2), KEY(1,66)
}; /* The middle button and B remain held. */
static const StyxRpcInputEvent second[] = {
    KEY(0,66), PTR(3,2), KEY(1,67), KEY(0,67), PTR(2,1), KEY(1,68)
}; /* Orphan B/middle releases, then new primary/D remain held. */

typedef struct Terminal
{
    unsigned opens; /* Actual captures admitted. */
    unsigned closes; /* Captures retired after deferred reads. */
    unsigned index; /* Next event in current capture. */
    int bad; /* Overlap or premature close. */
} Terminal;


/* EN: Admit exactly two nonoverlapping streams, each with a fresh sequence.
 * RU: Допустить два неперекрывающихся потока, каждый с новой последовательностью. */
static int open_terminal(void *data, void **handle)
{
    Terminal *terminal = data;
    if (terminal->opens != terminal->closes || terminal->opens >= 2)
    {
        terminal->bad = 1;
        return 0;
    }
    terminal->opens++;
    terminal->index = 0;
    *handle = terminal;
    return 1;
}


/* EN: Deliver deterministic records then wait cancellably without EOF.
 * RU: Передать детерминированные записи и отменяемо ждать без EOF. */
static int recv_terminal(void *handle, StyxRpcInputEvent *event, DvmInputCancel cancel, void *data)
{
    Terminal *terminal = handle;
    unsigned count = terminal->opens == 1 ? sizeof(first)/sizeof(first[0]) : sizeof(second)/sizeof(second[0]);
    if (terminal->index < count && !cancel(data))
    {
        const StyxRpcInputEvent *sequence = terminal->opens == 1 ? first : second;
        *event = sequence[terminal->index++];
        return 1;
    }
    while (!cancel(data))
    {
        poll(NULL, 0, 10);
    }
    /* EN: Make retirement observably asynchronous.
     * RU: Сделать завершение наблюдаемо асинхронным. */
    poll(NULL, 0, 50);
    return 0;
}


/* EN: Check complete delivery before releasing the capture.
 * RU: Проверить полноту выдачи до освобождения захвата. */
static void close_terminal(void *handle)
{
    Terminal *terminal = handle;
    unsigned count = terminal->opens == 1 ? sizeof(first)/sizeof(first[0]) : sizeof(second)/sizeof(second[0]);
    if (terminal->index != count)
    {
        terminal->bad = 1;
    }
    terminal->closes++;
}


/* EN: Serve the independent input namespace on the inherited FD.
 * RU: Обслужить независимое пространство ввода на наследованном FD. */
int main(int argc, char **argv)
{
    static const DvmInputDriver driver = {open_terminal, recv_terminal, close_terminal};
    Terminal terminal = {0};
    DvmInputTree *tree;
    StyxRpcServer *server;
    if (argc != 2)
    {
        return 2;
    }
    tree = dvm_input_tree_create(&driver, &terminal, 0);
    if (!tree)
    {
        return 1;
    }
    server = dvm_input_tree_serve(tree, phyposixfd(atoi(argv[1]), PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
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
    if (terminal.bad || terminal.opens != 2 || terminal.closes != 2)
    {
        fprintf(stderr, "route fixture opens=%u closes=%u bad=%d\n", terminal.opens, terminal.closes, terminal.bad);
        return 1;
    }
    puts("PASS two exclusive DVI1 captures retired");
    return 0;
}
