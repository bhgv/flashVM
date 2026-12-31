/* Copyright (c) 2026 bhgv
 * EN: Serve the existing DisVM DVI1 provider on a separate delegated transport.
 * RU: Обслуживать провайдер DVI1 DisVM через отдельный выданный транспорт.
 */
#define _POSIX_C_SOURCE 200809L
#include "player_input_terminal.h"
#include <stddef.h>
#include <unistd.h>
#ifdef FVM_STYXRPC_WINDOW
#include "input_sdl.h"
#include "drivers/posix/fd.h"
#include <pthread.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/socket.h>


struct FVM_PairedTerminalInput
{
    DvmSdlInput *source;   /* Owned source, borrowed by window and tree. */
    DvmInputTree *tree;    /* Owned tree, borrowed by server. */
    int fd;               /* Connected transport, transferred to server thread. */
    int breaker;          /* Duplicate descriptor to interrupt server on shutdown. */
    pthread_t thread;     /* Joined before tree and source destruction. */
    int running;          /* Thread join obligation, not live-state flag. */
};


/* EN: Server owns transport and performs no SDL event or VM work.
 * RU: Сервер владеет транспортом, не обрабатывает события SDL или VM. */
static void *serve_input(void *state)
{
    FVM_PairedTerminalInput *terminal = state;
    StyxRpcServer *server = dvm_input_tree_serve(terminal->tree,
        phyposixfd(terminal->fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE));
    if (server)
    {
        while (styxrpc_server_step(server))
        {
        }
        styxrpc_server_destroy(server);
    }
    dvm_sdl_input_retire(terminal->source);
    return NULL;
}


/* EN/RU: Contract in player_input_terminal.h. / Контракт в player_input_terminal.h. */
FVM_PairedTerminalInput *fvm_paired_terminal_input_start(int fd, unsigned contacts)
{
    FVM_PairedTerminalInput *terminal = calloc(1, sizeof(*terminal));
    if (!terminal)
    {
        close(fd);
        return NULL;
    }
    terminal->fd = fd;
    terminal->breaker = fcntl(fd, F_DUPFD_CLOEXEC, 3);
    terminal->source = dvm_sdl_input_create_unbound(contacts);
    terminal->tree = dvm_sdl_input_tree_create(terminal->source);
    if (terminal->breaker < 0 || !terminal->source || !terminal->tree ||
        pthread_create(&terminal->thread, NULL, serve_input, terminal))
    {
        fvm_paired_terminal_input_destroy(terminal);
        return NULL;
    }
    terminal->running = 1;
    return terminal;
}


/* EN/RU: Contract in player_input_terminal.h. / Контракт в player_input_terminal.h. */
struct DvmSdlInput *fvm_paired_terminal_input_source(FVM_PairedTerminalInput *terminal)
{
    return terminal ? terminal->source : NULL;
}


/* EN/RU: Contract in player_input_terminal.h. / Контракт в player_input_terminal.h. */
void fvm_paired_terminal_input_destroy(FVM_PairedTerminalInput *terminal)
{
    if (!terminal)
    {
        return;
    }
    dvm_sdl_input_retire(terminal->source);
    if (terminal->breaker >= 0)
    {
        shutdown(terminal->breaker, SHUT_RDWR);
    }
    if (terminal->running)
    {
        pthread_join(terminal->thread, NULL);
    }
    else
    {
        close(terminal->fd);
    }
    if (terminal->breaker >= 0)
    {
        close(terminal->breaker);
    }
    dvm_input_tree_destroy(terminal->tree);
    dvm_sdl_input_destroy(terminal->source);
    free(terminal);
}
#else
/* EN/RU: Headless builds refuse the explicit terminal publication. / Отказ без окна. */
FVM_PairedTerminalInput *fvm_paired_terminal_input_start(int fd, unsigned contacts)
{
    (void)contacts;
    close(fd);
    return NULL;
}


/* EN/RU: No source in a headless build. / В сборке без окна источника нет. */
struct DvmSdlInput *fvm_paired_terminal_input_source(FVM_PairedTerminalInput *terminal)
{
    (void)terminal;
    return NULL;
}


/* EN/RU: No allocated publication in this build. / В сборке нет публикации. */
void fvm_paired_terminal_input_destroy(FVM_PairedTerminalInput *terminal)
{
    (void)terminal;
}
#endif
