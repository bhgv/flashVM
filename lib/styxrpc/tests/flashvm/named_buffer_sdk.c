/* Copyright (c) 2026 bhgv
 * EN: Transfer live cell leases across real DisVM FIFOs with the independent C SDK.
 * RU: Передача живых аренд через FIFO DisVM самостоятельным SDK C.
 */
#define _POSIX_C_SOURCE 200809L
#include "styxrpc/named_cell.h"
#include "styxrpc/named_srecord.h"
#include "styxrpc/program.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include "mux/bidir.h"
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define QUEUE_SLOTS 2U /* Capacity used by both fixtures. */
#define START_POLLS 600U /* Readiness probes up to about three seconds of idle time. */
#define START_POLL_NS 5000000L /* Five milliseconds between readiness probes. */


/* EN: Run and consume the reverse Styx server on a dedicated native thread.
 * RU: Обслуживать и освободить встречный сервер Styx в отдельном потоке. */
static void *serve(void *state)
{
    StyxRpcServer *server = state;
    while (styxrpc_server_step(server))
    {
    }
    styxrpc_server_destroy(server);
    return NULL;
}


/* EN: Wait for DisVM to open both data ports before the C SDK enrolls.
 * RU: Дождаться открытия обоих портов данных в DisVM до подключения SDK C. */
static int ready(StyxClient *client)
{
    const struct timespec pause = {0, START_POLL_NS};
    for (unsigned i = 0; i < START_POLLS; ++i)
    {
        size_t used;
        char marker;
        if (styxrpc_vfs_read_at(client, "sdk-ready", 0, &marker, 1, &used) == STYXRPC_IO_OK &&
            used == 1 && marker == '1')
        {
            return 1;
        }
        nanosleep(&pause, NULL);
    }
    return 0;
}


/* EN: Send a cell whose source fid can close before Dis consumes the frame.
 * The caller owns the open writer and closes it after this returns.
 * RU: Отправить ячейку и закрыть исходный fid до чтения кадра в Dis.
 * Переданный порт принадлежит вызывающему, который закроет его после возврата. */
static int send_cell(StyxClient *client, StyxRpcVfsFile *writer)
{
    const unsigned char initial[] = {STYXRPC_NAMED_BOOLEAN, 1};
    unsigned char frame[1 + STYXRPC_CELL_TOKEN] = {STYXRPC_NAMED_CELL_REF};
    StyxRpcVfsFile *source = styxrpc_cell_create(client, initial, sizeof(initial), frame + 1);
    int sent = source && styxrpc_named_send(writer, frame, sizeof(frame)) == STYXRPC_IO_OK;
    styxrpc_vfs_close(source, 0);
    return sent;
}


/* EN: Consume reader. Attach the returned cell before closing that port,
 * then confirm it still supplies data and can commit a new value.
 * RU: Поглотить reader. Удержать принятую ячейку до закрытия порта, затем
 * проверить чтение данных и запись нового значения. */
static int recv_cell(StyxClient *client, StyxRpcVfsFile *reader)
{
    const unsigned char original[] = {STYXRPC_NAMED_TEXT, 'D', 'i', 's'};
    const unsigned char altered[] = {STYXRPC_NAMED_TEXT, 'C'};
    unsigned char *frame = NULL;
    size_t size;
    StyxRpcVfsFile *lease = NULL;
    if (styxrpc_named_recv(reader, &frame, &size) == STYXRPC_IO_OK && size == 1 + STYXRPC_CELL_TOKEN &&
        frame[0] == STYXRPC_NAMED_CELL_REF)
    {
        lease = styxrpc_cell_attach(client, frame + 1);
    }
    free(frame);
    styxrpc_vfs_close(reader, 0);
    frame = NULL;
    int valid = lease && styxrpc_cell_get(lease, &frame, &size) == STYXRPC_IO_OK &&
        size == sizeof(original) && !memcmp(frame, original, size) &&
        styxrpc_cell_set(lease, altered, sizeof(altered)) == STYXRPC_IO_OK;
    free(frame);
    styxrpc_vfs_close(lease, 0);
    return valid;
}


/* EN: Cross the independent SDK boundary with one borrowed body, preserving
 * the exact wire on echo, then decode the value produced by Limbo.
 * RU: Передать тело через самостоятельный SDK, проверить точный кадр эха
 * и декодировать значение Limbo. */
static int probe_records(StyxClient *client)
{
    StyxRpcVfsFile *writer = NULL, *reader = NULL;
    const unsigned char body[] = {0, 255};
    unsigned char wire[FVM_SUNIFIED_OVERHEAD + sizeof(body)];
    size_t size, extent;
    unsigned char *echo = NULL, *reply = NULL;
    FVM_SUnified view;
    int valid = styxrpc_named_open_nested_srecord_until(client, "/sdk-srecord-in", QUEUE_SLOTS,
        &writer, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_nested_srecord_until(client, "/sdk-srecord-out", QUEUE_SLOTS,
            &reader, NULL, NULL) == STYXRPC_IO_OK &&
        fvm_sunified_write(STYXRPC_SRECORD_BYTES, body, sizeof(body), wire, sizeof(wire), &size) == FVM_S_OK &&
        styxrpc_named_send(writer, wire, size) == STYXRPC_IO_OK &&
        styxrpc_named_recv(reader, &echo, &extent) == STYXRPC_IO_OK &&
        extent == size && !memcmp(echo, wire, size) &&
        styxrpc_named_recv(reader, &reply, &extent) == STYXRPC_IO_OK &&
        styxrpc_named_srecord_read(reply, extent, &view) && view.tag == STYXRPC_NAMED_TEXT &&
        view.body_size == 3 && !memcmp(view.body, "Dis", 3);
    free(echo);
    free(reply);
    styxrpc_vfs_close(writer, 0);
    styxrpc_vfs_close(reader, 0);
    return valid;
}


/* EN: Run both directions on the same attached session. All new fids retire
 * on every path, including an unexpected successful mismatched enrollment.
 * RU: Проверить обе стороны одной сессии. Закрыть все новые fid, включая
 * неожиданно успешное подключение с другой ёмкостью. */
static int probe(StyxClient *client)
{
    StyxRpcVfsFile *reader = NULL, *writer = NULL, *mismatch = NULL;
    StyxRpcVfsFile *sync = styxrpc_named_open(client, "/sdk-fifo-sync");
    const unsigned char ready_frame[] = {STYXRPC_NAMED_BOOLEAN, 1};
    int valid = sync &&
        styxrpc_named_open_buffered_until(client, "/sdk-fifo-to-c", QUEUE_SLOTS, &reader, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_buffered_until(client, "/sdk-fifo-to-dis", QUEUE_SLOTS, &writer, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_buffered_until(client, "/sdk-fifo-to-dis", 1, &mismatch, NULL, NULL) != STYXRPC_IO_OK &&
        !mismatch && send_cell(client, writer);
    styxrpc_vfs_close(mismatch, 0);
    styxrpc_vfs_close(writer, 0);
    unsigned char *confirmed = NULL;
    size_t confirmed_size;
    if (valid && styxrpc_named_send(sync, ready_frame, sizeof(ready_frame)) == STYXRPC_IO_OK &&
        styxrpc_named_recv(sync, &confirmed, &confirmed_size) == STYXRPC_IO_OK &&
        confirmed_size == sizeof(ready_frame) && !memcmp(confirmed, ready_frame, confirmed_size))
    {
        valid = recv_cell(client, reader);
        reader = NULL;
    }
    else
    {
        valid = 0;
    }
    if (valid)
    {
        valid = styxrpc_named_send(sync, ready_frame, sizeof(ready_frame)) == STYXRPC_IO_OK;
    }
    free(confirmed);
    styxrpc_vfs_close(reader, 0);
    styxrpc_vfs_close(sync, 0);
    return valid && probe_records(client);
}


/* EN: Borrow argv's delegated connection identifier, run and retire both Styx lanes.
 * RU: Принять номер выданного соединения из argv, запустить и закрыть оба потока Styx. */
int main(int argc, char **argv)
{
    char *end;
    long fd = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    if (fd < 3 || fd > INT_MAX || *end)
    {
        return 2;
    }
    PhyBidir *mux = phybidircreate(phyposixfd((int)fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), 65536);
    if (!mux)
    {
        return 1;
    }
    StyxRpcRegistration storage[4];
    StyxRpcPrograms programs;
    StyxRpcServer *server = styxrpc_programs_init(&programs, storage, 4) ?
        styxrpc_program_server_create(phybidirchannel(mux, 0), &programs) : NULL;
    pthread_t dispatcher;
    if (!server || pthread_create(&dispatcher, NULL, serve, server))
    {
        styxrpc_server_destroy(server);
        phybidirfree(mux);
        return 1;
    }
    StyxClient *client = styxclientmountphy(phybidirchannel(mux, 1), 4096, "fifo-sdk", "", 3000, 8);
    int valid = client && ready(client) && probe(client);
    styxclientshutdown(client);
    phybidirfree(mux);
    pthread_join(dispatcher, NULL);
    styxclientfree(client);
    puts(valid ? "PASS C SDK named FIFO lease transfer" : "FAIL C SDK named FIFO lease transfer");
    return valid ? 0 : 1;
}
