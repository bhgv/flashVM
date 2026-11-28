/* Copyright (c) 2026 bhgv
 * EN: Fetch a checked public declaration through the ordinary hosted Styx paths.
 * RU: Получение проверенной открытой декларации по штатным путям Styx.
 */
#define _POSIX_C_SOURCE 200809L
#include "styxrpc/live_module.h"
#include "styxrpc/module_client.h"
#include "styxrpc/program.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include "drivers/posix/tcp.h"
#include "mux/bidir.h"
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define ATTACH_WAIT 5000  /* Milliseconds for dial and initial Styx I/O. */
#define MESSAGE_SIZE 4096 /* Requested Styx message size in bytes. */
#define MUX_SIZE 65536U   /* Capacity in each direction of a native lane. */
#define LIVE_START_WAIT 2000L  /* Milliseconds to wait for startup publication. */
#define LIVE_START_PAUSE_NS 10000000L /* 10 milliseconds between readiness checks. */


/* EN: Choose how to acquire the source while keeping its exact open fid.
 * RU: Выбрать способ получения источника с удержанием его точного fid. */
typedef enum Source
{
    FROM_FILE,   /* Read a compiled image or standalone description. */
    FROM_MODULE, /* Read the metadata node of one mounted module. */
    FROM_LIVE    /* Ask the Dis owner to retain a new live generation. */
} Source;


/* EN: Parse a borrowed decimal descriptor, or return -1 on failure.
 * RU: Разобрать заимствованный номер дескриптора либо вернуть -1. */
static int inherited(const char *text)
{
    char *end;
    errno = 0;
    long number = strtol(text, &end, 10);
    return !errno && end != text && !*end && number >= 3 && number <= INT_MAX ? (int)number : -1;
}


/* EN: Take one connection as a server and announce the address before accepting.
 * RU: Принять одно соединение, объявив порт перед ожиданием. */
static int accept_one(const char *host, const char *port)
{
    unsigned bound;
    int listener = phytcplisten(host, port, &bound);
    if (listener < 0)
    {
        return -1;
    }
    int socket = -1;
    if (fprintf(stderr, "styx listening %u\n", bound) >= 0 && !fflush(stderr))
    {
        socket = phytcpaccept(listener);
    }
    close(listener);
    return socket;
}


/* EN: Serve an empty reverse namespace until the mux closes; consume state.
 * RU: Обслуживать пустое встречное пространство до закрытия, затем освободить state. */
static void *dispatch(void *state)
{
    StyxRpcServer *server = state;
    while (styxrpc_server_step(server))
    {
        /* The peer can attach and finish its mount while we read metadata. */
    }
    styxrpc_server_destroy(server);
    return NULL;
}


/* EN: Wait briefly for the peer to publish the loader after attaching.
 * RU: Недолго ждать публикации загрузчика узлом после монтирования. */
static int await_live(StyxClient *client)
{
    struct timespec start, now;
    if (clock_gettime(CLOCK_MONOTONIC, &start))
    {
        return 0;
    }
    const struct timespec pause = {0, LIVE_START_PAUSE_NS};
    do
    {
        StyxFid *control = styxclientwalk(client, STYXRPC_LIVE_MODULE_PATH);
        if (control)
        {
            styxrpc_vfs_close(control, 0);
            return 1;
        }
        if (!styxclientalive(client))
        {
            return 0;
        }
        nanosleep(&pause, NULL);
    } while (!clock_gettime(CLOCK_MONOTONIC, &now) &&
        (now.tv_sec - start.tv_sec) * 1000L + (now.tv_nsec - start.tv_nsec) / 1000000L < LIVE_START_WAIT);
    return 0;
}


/* EN: Read an owned description. Close any opened file, directory and request.
 * RU: Прочитать собственное описание. Закрыть файл, каталог и запрос. */
static StyxRpcStatus read_info(StyxClient *client, Source source, const char *path, StyxRpcDisBytes *info)
{
    if (source == FROM_FILE)
    {
        StyxRpcVfsFile *file = NULL;
        if (styxrpc_vfs_open(client, path, STYXRPC_FILE_READ, &file) != STYXRPC_IO_OK)
        {
            return STYXRPC_INVALID;
        }
        StyxRpcStatus result = styxrpc_module_info_file_until(file, info, NULL, NULL);
        styxrpc_vfs_close(file, 0);
        return result;
    }
    if (source == FROM_LIVE && !await_live(client))
    {
        fputs("live Dis load service is unavailable\n", stderr);
        return STYXRPC_INVALID;
    }
    StyxFid *request = NULL;
    StyxFid *directory = source == FROM_LIVE ? styxrpc_module_live_open(client, path, &request) :
        styxrpc_module_open(client, path);
    StyxRpcStatus result = directory ? styxrpc_module_info_at_until(directory, info, NULL, NULL) : STYXRPC_INVALID;
    if (!directory)
    {
        fputs("module directory is unavailable\n", stderr);
    }
    styxrpc_vfs_close(directory, 0);
    styxrpc_vfs_close(request, 0);
    return result;
}


/* EN: Mount lane reverse and serve the other lane. Transfer owned bytes on success.
 * RU: Смонтировать поток reverse и обслужить второй. При успехе выдать свои байты. */
static int fetch(int socket, int reverse, Source source, const char *path, StyxRpcDisBytes *bytes)
{
    StyxRpcPrograms programs;
    StyxRpcRegistration empty_tree[2];
    PhyBidir *mux = phybidircreate(phyposixfd(socket, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), MUX_SIZE);
    if (!mux)
    {
        return 0;
    }
    StyxRpcServer *server = styxrpc_programs_init(&programs, empty_tree,
        sizeof(empty_tree) / sizeof(*empty_tree)) ?
        styxrpc_program_server_create(phybidirchannel(mux, !reverse), &programs) : NULL;
    pthread_t owner;
    if (!server || pthread_create(&owner, NULL, dispatch, server))
    {
        styxrpc_server_destroy(server);
        phybidirfree(mux);
        return 0;
    }
    StyxClient *client = styxclientmountphy(phybidirchannel(mux, reverse), MESSAGE_SIZE,
        "interface", "", ATTACH_WAIT, 8);
    if (!client)
    {
        fputs("could not attach the requested Styx lane\n", stderr);
    }
    int valid = client && read_info(client, source, path, bytes) == STYXRPC_OK && bytes->size;
    styxclientshutdown(client);
    styxclientfree(client);
    phybidirfree(mux);
    pthread_join(owner, NULL);
    return valid;
}


/* EN: Write a checked binary block or its exact retained Limbo source.
 * RU: Записать проверенный блок или точный сохранённый исходник Limbo. */
static int output(StyxRpcDisBytes bytes, int binary)
{
    StyxRpcDisInfo info;
    if (!styxrpc_dis_info_parse(bytes.data, bytes.size, &info))
    {
        return 0;
    }
    StyxRpcDisBytes selected = binary ? bytes : info.source;
    return fwrite(selected.data, 1, selected.size, stdout) == selected.size && !fflush(stdout);
}


/* EN: Accept one carrier, optional binary output, and one exact source path.
 * RU: Принять один носитель, необязательный двоичный вывод и один путь источника. */
int main(int argc, char **argv)
{
    int endpoint = 0, next = 0;
    if (argc >= 5 && !strcmp(argv[1], "--fd"))
    {
        next = 3;
    }
    else if (argc >= 6 && (!strcmp(argv[1], "--tcp") || !strcmp(argv[1], "--listen")))
    {
        endpoint = !strcmp(argv[1], "--listen") ? 2 : 1;
        next = 4;
    }
    int reverse = endpoint == 2;
    int binary = 0;
    if (next && next < argc && !strcmp(argv[next], "--reverse"))
    {
        reverse = 1;
        ++next;
    }
    if (next && next < argc && !strcmp(argv[next], "--binary"))
    {
        binary = 1;
        ++next;
    }
    if (!next || argc - next != 2 ||
        (strcmp(argv[next], "--file") && strcmp(argv[next], "--module") && strcmp(argv[next], "--live")))
    {
        fputs("usage: styxrpc-fetch-interface (--tcp HOST PORT | --listen HOST PORT | --fd FD)"
            " [--reverse] [--binary] (--file PATH | --module DIR | --live IMAGE)\n", stderr);
        return 2;
    }
    Source source = !strcmp(argv[next], "--file") ? FROM_FILE :
        !strcmp(argv[next], "--module") ? FROM_MODULE : FROM_LIVE;
    int socket = endpoint == 2 ? accept_one(argv[2], argv[3]) :
        endpoint == 1 ? phytcpdial(argv[2], argv[3], ATTACH_WAIT) : inherited(argv[2]);
    StyxRpcDisBytes bytes = {0};
    int valid = socket >= 0 && fetch(socket, reverse, source, argv[next + 1], &bytes) && output(bytes, binary);
    free((void *)bytes.data);
    if (!valid)
    {
        fputs("could not read or write a checked public module interface\n", stderr);
    }
    return valid ? 0 : 1;
}
