/* Copyright (c) 2026 bhgv
 * EN: Transfer cell leases and live module references between real DisVM and the C SDK.
 * RU: Передача аренд ячеек и живых ссылок модулей между DisVM и SDK C.
 */
#define _POSIX_C_SOURCE 200809L
#include "styxrpc/diagnostics.h"
#include "styxrpc/module.h"
#include "styxrpc/named_cell.h"
#include "styxrpc/named_peer.h"
#include "styxrpc/named_srecord.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include "mux/bidir.h"
#include <inttypes.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../named_authored_cell.inc"

#define QUEUE_SLOTS 2U /* Capacity used by both fixtures. */
#define START_POLLS 600U /* Readiness probes up to about three seconds of idle time. */
#define START_POLL_NS 5000000L /* Five milliseconds between readiness probes. */

static const char wide_path[] = "mounted/fifo-sdk.dis/.var/wide"; /* C-owned big publication. */
static const char text_path[] = "mounted/fifo-sdk.dis/.var/label"; /* C-owned string publication. */
static const char guest_path[] = "mounted/fifo-dis.dis/.var/value"; /* Replaced DisVM Int32 publication. */


/* EN: Hold one exact C-owned export for the ordinary Styx module tree.
 * RU: Хранить один точный экспорт владельца C для обычного дерева модуля Styx. */
typedef struct Scalar
{
    unsigned char bytes[STYXRPC_MODULE_REF_STRING_SIZE]; /* Mutable exact value, owned by the server thread. */
    size_t size;                                        /* Counted valid bytes in bytes. */
    unsigned kind;                                      /* Declared native type of the published file. */
} Scalar;


/* EN: Keep a received frame intact together with its SDK-verified identity.
 * RU: Удерживать полученную запись целиком вместе с проверенной SDK идентичностью. */
typedef struct Reference
{
    unsigned char *wire;       /* Owned complete S-record, suitable for forwarding. */
    size_t size;               /* Extent of wire in bytes. */
    StyxRpcModuleRef identity; /* Checked publication identity on this pairing. */
} Reference;


/* EN: Copy the owner-thread scalar from state to the bounded output.
 * RU: Скопировать скаляр потока владельца из state в ограниченный выход. */
static int load_scalar(void *state, void *bytes, size_t capacity, size_t *used)
{
    const Scalar *scalar = state;
    if (capacity < scalar->size)
    {
        return 0;
    }
    memcpy(bytes, scalar->bytes, scalar->size);
    *used = scalar->size;
    return 1;
}


/* EN: Replace a fixture scalar only with an entire encoding of its declared type.
 * RU: Заменить скаляр теста только полной записью его объявленного типа. */
static int store_scalar(void *state, const void *bytes, size_t size)
{
    Scalar *scalar = state;
    if (!styxrpc_module_ref_value_valid(scalar->kind, bytes, size))
    {
        return 0;
    }
    memcpy(scalar->bytes, bytes, size);
    scalar->size = size;
    return 1;
}


/* EN: Satisfy the compiled module's export requirement with one scalar echo.
 * RU: Дать скомпилированному модулю обязательный скалярный экспорт. */
static int echo(void *state, int64_t argument, int64_t *result)
{
    (void)state;
    *result = argument;
    return 1;
}


/* EN: Publish the C-owned big and string while borrowing their fixture states.
 * RU: Опубликовать big и string владельца C с заимствованием состояния теста. */
static StyxRpcModule *make_module(Scalar *wide, Scalar *label)
{
    const StyxRpcModuleEntry entry = {STYXRPC_MODULE_INT, {.integer = {"echo", STYXRPC_INT_SIGNATURE, echo, NULL}}};
    const StyxRpcModuleVariable variables[] = {
        {"wide", {0}, {STYXRPC_MODULE_REF_BIG, wide, load_scalar, store_scalar}},
        {"label", {0}, {STYXRPC_MODULE_REF_STRING, label, load_scalar, store_scalar}}
    };
    const StyxRpcModuleSpec spec = {"fifo-sdk.dis", &entry, 1, variables, 2, NULL, NULL};
    StyxRpcModule *module = NULL;
    return styxrpc_module_create(&spec, &module) == STYXRPC_OK ? module : NULL;
}


/* EN: Run and consume the reverse Styx server on a dedicated native thread.
 * RU: Обслуживать и освободить встречный сервер Styx в отдельном потоке. */
static void *serve(void *state)
{
    StyxRpcServer *server = state;
    while (styxrpc_server_step(server))
    {
    }
    StyxRpcServerDiagnostics stats;
    if (styxrpc_server_diagnostics_read(server, &stats))
    {
        fprintf(stderr, "NATIVESTYXRPC_SERVER engine=sdk turns=%" PRIu64
            " wait_samples=%" PRIu64 " wait_ns=%" PRIu64 " wait_max_ns=%" PRIu64
            " dispatch_samples=%" PRIu64 " dispatch_ns=%" PRIu64 " dispatch_max_ns=%" PRIu64
            " owner_io_samples=%" PRIu64 " owner_io_ns=%" PRIu64 " owner_io_max_ns=%" PRIu64 "\n",
            stats.turns, stats.waiting.samples, stats.waiting.total_ns, stats.waiting.max_ns,
            stats.dispatch.samples, stats.dispatch.total_ns, stats.dispatch.max_ns,
            stats.owner_io.samples, stats.owner_io.total_ns, stats.owner_io.max_ns);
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
    unsigned char token[STYXRPC_CELL_TOKEN], wire[FVM_SUNIFIED_OVERHEAD + STYXRPC_CELL_TOKEN];
    size_t size;
    StyxRpcVfsFile *source = styxrpc_cell_create(client, initial, sizeof(initial), token);
    int sent = source &&
        fvm_sunified_write(STYXRPC_NAMED_CELL_REF, token, sizeof(token), wire, sizeof(wire), &size) == FVM_S_OK &&
        styxrpc_named_send(writer, wire, size) == STYXRPC_IO_OK;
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
    StyxRpcVfsFile *held = NULL, *lease = NULL;
    FVM_SUnified record;
    int held_ok = styxrpc_named_recv(reader, &frame, &size) == STYXRPC_IO_OK &&
        styxrpc_named_srecord_read(frame, size, &record) && record.tag == STYXRPC_NAMED_CELL_REF &&
        record.body_size == STYXRPC_CELL_TOKEN &&
        styxrpc_named_hold_record_until(client, frame, size, &held, NULL, NULL) == STYXRPC_IO_OK;
    styxrpc_vfs_close(reader, 0);
    if (held_ok)
    {
        lease = styxrpc_cell_attach(client, record.body);
    }
    styxrpc_vfs_close(held, 0);
    free(frame);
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
    int valid = styxrpc_named_open_srecord_until(client, "/sdk-srecord-in", QUEUE_SLOTS,
        &writer, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_srecord_until(client, "/sdk-srecord-out", QUEUE_SLOTS,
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


/* EN: Read the live registry before unblocking the Limbo FIFO consumer.
 * RU: Прочитать живой реестр до разблокировки потребителя Limbo. */
static int live_queue(StyxClient *client)
{
    const char *profile = getenv(STYXRPC_DIAGNOSTICS_ENV);
    if (!profile || strcmp(profile, "1"))
    {
        return 1;
    }
    unsigned char *report = NULL;
    size_t size;
    char line[1024];
    int ok = styxrpc_named_diagnostics_fetch(client, &report, &size) == STYXRPC_IO_OK &&
        size < sizeof(line);
    if (ok)
    {
        memcpy(line, report, size);
        line[size] = 0;
        ok = strstr(line, " queued_frames=1 ") && strstr(line, " cells=1 ");
    }
    free(report);
    return ok;
}


/* EN: Run both directions on the same attached session. All new fids retire
 * on every path, including an unexpected successful mismatched enrollment.
 * RU: Проверить обе стороны одной сессии. Закрыть все новые fid, включая
 * неожиданно успешное подключение с другой ёмкостью. */
static int probe(StyxClient *client)
{
    StyxRpcVfsFile *reader = NULL, *writer = NULL, *mismatch = NULL;
    StyxRpcVfsFile *sync = styxrpc_named_open(client, "/sdk-fifo-sync");
    const unsigned char yes = 1;
    unsigned char ready_frame[FVM_SUNIFIED_OVERHEAD + 1U];
    size_t ready_size;
    int valid = sync &&
        fvm_sunified_write(STYXRPC_NAMED_BOOLEAN, &yes, 1, ready_frame, sizeof(ready_frame), &ready_size) == FVM_S_OK &&
        styxrpc_named_open_buffered_until(client, "/sdk-fifo-to-c", QUEUE_SLOTS, &reader, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_buffered_until(client, "/sdk-fifo-to-dis", QUEUE_SLOTS, &writer, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_buffered_until(client, "/sdk-fifo-to-dis", 1, &mismatch, NULL, NULL) != STYXRPC_IO_OK &&
        !mismatch && send_cell(client, writer);
    styxrpc_vfs_close(mismatch, 0);
    styxrpc_vfs_close(writer, 0);
    unsigned char *confirmed = NULL;
    size_t confirmed_size;
    if (valid && live_queue(client) && styxrpc_named_send(sync, ready_frame, ready_size) == STYXRPC_IO_OK &&
        styxrpc_named_recv(sync, &confirmed, &confirmed_size) == STYXRPC_IO_OK &&
        confirmed_size == ready_size && !memcmp(confirmed, ready_frame, confirmed_size))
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
        valid = styxrpc_named_send(sync, ready_frame, ready_size) == STYXRPC_IO_OK;
    }
    free(confirmed);
    styxrpc_vfs_close(reader, 0);
    styxrpc_vfs_close(sync, 0);
    return valid && probe_records(client);
}


/* EN: Receive and validate one exact reference, holding its frame until caller frees wire.
 * RU: Принять точную ссылку и проверить её. Кадр остаётся до освобождения wire вызывающим. */
static int recv_reference(StyxRpcVfsFile *reader, const void *scope, unsigned owner,
    unsigned kind, const char *path, int writable, Reference *out)
{
    FVM_SUnified view;
    return styxrpc_named_recv(reader, &out->wire, &out->size) == STYXRPC_IO_OK &&
        styxrpc_named_srecord_read(out->wire, out->size, &view) && view.tag == STYXRPC_NAMED_MODULE_REF &&
        styxrpc_module_ref_decode(view.body, view.body_size, scope, &out->identity) &&
        out->identity.owner == owner && out->identity.kind == kind &&
        out->identity.writable == writable && !strcmp(out->identity.path, path);
}


/* EN: Return a frame validated against the negotiated native scope unchanged.
 * RU: Вернуть неизменным кадр, сверенный с исходной областью пары. */
static int forward_own(StyxRpcVfsFile *reader, StyxRpcVfsFile *writer, const void *scope,
    unsigned kind, const char *path)
{
    Reference member = {0};
    int valid = recv_reference(reader, scope, STYXRPC_MODULE_REF_FORWARD, kind, path, 1, &member) &&
        styxrpc_named_send(writer, member.wire, member.size) == STYXRPC_IO_OK;
    free(member.wire);
    return valid;
}


/* EN: Open both modes of the same DisVM export, mutate and forward them, then reject
 * the stale identity and its already open fid after exact replacement.
 * RU: Открыть экспорт DisVM в обоих режимах, изменить и вернуть ссылки, затем
 * отклонить отозванную публикацию и её открытый fid после замены. */
static int guest_references(StyxClient *client, StyxRpcVfsFile *reader, StyxRpcVfsFile *writer, const void *scope)
{
    Reference original = {0}, observer = {0}, fresh = {0};
    StyxRpcVfsFile *write = NULL, *read = NULL, *next = NULL, *stale = NULL;
    int32_t value;
    int good = recv_reference(reader, scope, STYXRPC_MODULE_REF_REVERSE, STYXRPC_MODULE_REF_INT, guest_path, 1, &original) &&
        recv_reference(reader, scope, STYXRPC_MODULE_REF_REVERSE, STYXRPC_MODULE_REF_INT, guest_path, 0, &observer) &&
        original.identity.node == observer.identity.node &&
        styxrpc_module_ref_open_remote(client, &original.identity, &write) == STYXRPC_IO_OK &&
        styxrpc_module_ref_open_remote(client, &observer.identity, &read) == STYXRPC_IO_OK &&
        styxrpc_vfs_int_read(write, &value) == STYXRPC_IO_OK && value == 41 &&
        styxrpc_vfs_int_write(write, INT32_MIN) == STYXRPC_IO_OK &&
        styxrpc_vfs_int_write(read, 17) != STYXRPC_IO_OK &&
        styxrpc_vfs_int_read(read, &value) == STYXRPC_IO_OK && value == INT32_MIN &&
        styxrpc_named_send(writer, original.wire, original.size) == STYXRPC_IO_OK &&
        styxrpc_named_send(writer, observer.wire, observer.size) == STYXRPC_IO_OK &&
        recv_reference(reader, scope, STYXRPC_MODULE_REF_REVERSE, STYXRPC_MODULE_REF_INT, guest_path, 1, &fresh) &&
        fresh.identity.node != original.identity.node &&
        styxrpc_module_ref_open_remote(client, &original.identity, &stale) != STYXRPC_IO_OK &&
        styxrpc_vfs_int_read(write, &value) != STYXRPC_IO_OK &&
        styxrpc_module_ref_open_remote(client, &fresh.identity, &next) == STYXRPC_IO_OK &&
        styxrpc_vfs_int_read(next, &value) == STYXRPC_IO_OK && value == 99 &&
        styxrpc_named_send(writer, fresh.wire, fresh.size) == STYXRPC_IO_OK;
    styxrpc_vfs_close(stale, 0);
    styxrpc_vfs_close(next, 0);
    styxrpc_vfs_close(read, 0);
    styxrpc_vfs_close(write, 0);
    free(fresh.wire);
    free(observer.wire);
    free(original.wire);
    return good;
}


/* EN: Verify negotiated module references on the same full duplex Styx mount.
 * RU: Проверить согласованные ссылки модулей на том же двунаправленном подключении Styx. */
static int probe_references(StyxClient *client)
{
    unsigned char scope[STYXRPC_MODULE_REF_SCOPE_SIZE];
    StyxRpcVfsFile *reader = NULL, *writer = NULL;
    unsigned char *ack = NULL;
    size_t size;
    FVM_SUnified view;
    int valid = styxrpc_named_peer_read_ref_scope(client, scope) &&
        styxrpc_named_open_srecord_until(client, "/sdk-module-from-dis", QUEUE_SLOTS,
            &reader, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_srecord_until(client, "/sdk-module-to-dis", QUEUE_SLOTS,
            &writer, NULL, NULL) == STYXRPC_IO_OK &&
        forward_own(reader, writer, scope, STYXRPC_MODULE_REF_BIG, wide_path) &&
        forward_own(reader, writer, scope, STYXRPC_MODULE_REF_STRING, text_path) &&
        guest_references(client, reader, writer, scope) &&
        styxrpc_named_recv(reader, &ack, &size) == STYXRPC_IO_OK &&
        styxrpc_named_srecord_read(ack, size, &view) && view.tag == STYXRPC_NAMED_BOOLEAN &&
        view.body_size == 1 && view.body[0] == 1;
    free(ack);
    styxrpc_vfs_close(writer, 0);
    styxrpc_vfs_close(reader, 0);
    return valid;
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
    Scalar wide = {{0x7f, 255, 255, 255, 255, 255, 255, 255}, 8, STYXRPC_MODULE_REF_BIG};
    Scalar label = {{STYXRPC_NAMED_TEXT, 0, 2, 0xc3, 0xa9}, 5, STYXRPC_MODULE_REF_STRING};
    StyxRpcModule *module = make_module(&wide, &label);
    StyxRpcServer *server = module ?
        styxrpc_server_create(phybidirchannel(mux, 0), &styxrpc_module_tree, module) : NULL;
    const char *profile = getenv(STYXRPC_DIAGNOSTICS_ENV);
    if (profile && !strcmp(profile, "1"))
    {
        styxrpc_server_diagnostics_enable(server);
    }
    pthread_t dispatcher;
    if (!server || pthread_create(&dispatcher, NULL, serve, server))
    {
        styxrpc_server_destroy(server);
        styxrpc_module_destroy(module);
        phybidirfree(mux);
        return 1;
    }
    StyxClient *client = styxclientmountphy(phybidirchannel(mux, 1), 4096, "fifo-sdk", "", 3000, 8);
    int valid = client && ready(client) && authored_cell(client, client) && authored_graph(client, client) &&
        probe(client) && probe_references(client);
    styxclientshutdown(client);
    phybidirfree(mux);
    pthread_join(dispatcher, NULL);
    styxclientfree(client);
    styxrpc_module_destroy(module);
    const unsigned char minimum[] = {0x80, 0, 0, 0, 0, 0, 0, 0};
    const unsigned char nil_text[] = {STYXRPC_NAMED_NULL, 0, 0};
    valid = valid && wide.size == sizeof(minimum) && !memcmp(wide.bytes, minimum, sizeof(minimum)) &&
        label.size == sizeof(nil_text) && !memcmp(label.bytes, nil_text, sizeof(nil_text));
    puts(valid ? "PASS C SDK named FIFO lease transfer" : "FAIL C SDK named FIFO lease transfer");
    return valid ? 0 : 1;
}
