/* Copyright (c) 2026 bhgv
 * EN: Exercise both named-service mounts and exact VFS name retirement.
 * RU: Проверка двух подключений службы имён и точного освобождения имён VFS.
 */
#include "styxrpc/module_slot.h"
#include "styxrpc/diagnostics.h"
#include "styxrpc/named_cell.h"
#include "styxrpc/named_peer.h"
#include "styxrpc/named_srecord.h"
#include "styxrpc/nodes.h"
#include "client.h"
#include "drivers/posix/fd.h"
#include <lib9.h>
#include <styx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define TEST_MSIZE 4096U /* Requested wire message size in bytes. */
#define TEST_WAIT_MS 2000U /* Per-request timeout in milliseconds. */
#define TEST_TAGS 4U /* Outstanding requests on each test client. */
#define TEST_NODE_READ 4U /* Permission argument for a read-only callback. */
#define TEST_STREAM (PHY_STREAM | PHY_ORDERED | PHY_RELIABLE) /* Connected socket pair. */


/* EN: Refuse all SWF uploads in this metadata-only slot.
 * RU: Отклонить загрузки SWF в слоте проверки метаданных. */
static int upload(void *state, const void *bytes, size_t size)
{
    (void)state;
    (void)bytes;
    (void)size;
    return 0;
}


/* EN: Refuse commands; this check only tests publication metadata.
 * RU: Отклонить команды, поскольку проверяется только публикация. */
static int command(void *state, StyxRpcControlCommand request)
{
    (void)state;
    (void)request;
    return 0;
}


/* EN: Return no status text for this metadata-only slot.
 * RU: Не выдавать текст состояния для слота проверки метаданных. */
static int status(void *state, char *bytes, size_t capacity, size_t *used)
{
    (void)state;
    (void)bytes;
    (void)capacity;
    *used = 0;
    return 1;
}


/* EN: Supply an empty read when an ordinary test member is opened.
 * RU: Вернуть EOF при чтении обычного проверочного узла. */
static int transfer(void *state, unsigned operation, void *bytes, size_t capacity, size_t *used)
{
    (void)state;
    (void)operation;
    (void)bytes;
    (void)capacity;
    *used = 0;
    return 1;
}


/* EN: Require that a path refuses channel enrollment and retire any unexpected fid.
 * RU: Проверить отказ в подключении по пути и закрыть неожиданный fid. */
static int refused(StyxClient *client, const char *path)
{
    StyxRpcVfsFile *file = styxrpc_named_open(client, path);
    if (file)
    {
        styxrpc_vfs_close(file, 0);
        fprintf(stderr, "reserved or occupied path accepted: %s\n", path);
        return 0;
    }
    return 1;
}


/* EN: A live channel reserves its exact name until both mounts close their fids.
 * RU: Живой канал резервирует точное имя до закрытия fid обоих подключений. */
static int lifetime(StyxRpcModuleSlot *slot, StyxClient *local, StyxClient *remote)
{
    const StyxRpcNodeCallbacks node = {.transfer = transfer};
    StyxRpcVfsFile *first = styxrpc_named_open(local, "/work");
    StyxRpcVfsFile *second = styxrpc_named_open(remote, "/work");
    int ok = first && second &&
        styxrpc_module_slot_new_node(slot, "/work", TEST_NODE_READ, &node) == STYXRPC_INVALID &&
        styxrpc_module_slot_new_node(slot, "/work/child", TEST_NODE_READ, &node) == STYXRPC_INVALID;
    styxrpc_vfs_close(first, 0);
    ok = ok && styxrpc_module_slot_new_node(slot, "/work", TEST_NODE_READ, &node) == STYXRPC_INVALID;
    styxrpc_vfs_close(second, 0);
    return ok && styxrpc_module_slot_new_node(slot, "/work", TEST_NODE_READ, &node) == STYXRPC_OK &&
        refused(remote, "/work") && refused(local, "/work") && refused(local, "/.channels");
}


/* EN: Confirm /scope enumerates only its ordinary callback while the channel is live.
 * RU: Проверить, что /scope показывает только обычный колбэк при живом канале. */
static int hidden_from_directory(StyxRpcModuleSlot *slot)
{
    const StyxRpcVfs *tree = &styxrpc_module_slot_tree.files;
    StyxRpcEntry directory, member;
    for (size_t index = 0; styxrpc_dir_entry(tree, slot, 0, index, &directory) == STYXRPC_OK; ++index)
    {
        if (!strcmp(directory.name, "scope"))
        {
            return directory.directory && styxrpc_dir_entry(tree, slot, directory.id, 0, &member) == STYXRPC_OK &&
                !strcmp(member.name, "member") && styxrpc_dir_entry(tree, slot, directory.id, 1, &member) == STYXRPC_MORE;
        }
    }
    return 0;
}


/* EN: Recreating a parent invalidates joins to the old reservation, preserving its fid.
 * RU: Замена каталога отклоняет новые подключения к старому резерву и сохраняет его fid. */
static int replaced_parent(StyxRpcModuleSlot *slot, StyxClient *local, StyxClient *remote)
{
    const StyxRpcNodeCallbacks node = {.transfer = transfer};
    if (!refused(local, "/absent/queue") ||
        styxrpc_module_slot_new_node(slot, "/scope/member", TEST_NODE_READ, &node) != STYXRPC_OK)
    {
        return 0;
    }
    StyxRpcVfsFile *old = styxrpc_named_open(remote, "/scope/queue");
    int ok = old && hidden_from_directory(slot) &&
        styxrpc_module_slot_remove_node(slot, "/scope/member") == STYXRPC_OK &&
        styxrpc_module_slot_new_node(slot, "/scope/member", TEST_NODE_READ, &node) == STYXRPC_OK &&
        refused(local, "/scope/queue");
    styxrpc_vfs_close(old, 0);
    StyxRpcVfsFile *fresh = styxrpc_named_open(local, "/scope/queue");
    ok = ok && fresh != NULL;
    styxrpc_vfs_close(fresh, 0);
    return ok;
}


/* EN: Stop after admission and the start of acknowledgement waiting.
 * RU: Запросить отмену после отправки операции и начала ожидания ответа. */
static int stop_during_reply(void *state)
{
    unsigned int *checks = state;
    return ++*checks == 3U;
}


/* EN: Cancel both operation directions and verify enrollment retirement.
 * RU: Отменить обе операции и проверить снятие участия в канале. */
static int stop_waits(StyxRpcModuleSlot *slot, StyxClient *local, StyxClient *remote)
{
    const StyxRpcNodeCallbacks node = {.transfer = transfer};
    StyxRpcVfsFile *reader = styxrpc_named_open(local, "/stop-read");
    StyxRpcVfsFile *writer = styxrpc_named_open(remote, "/stop-write");
    unsigned int reads = 0, writes = 0;
    const unsigned char enabled = 1;
    unsigned char value[FVM_SUNIFIED_OVERHEAD + 1U];
    unsigned char *frame = NULL;
    size_t value_size, size = 0;
    int ok = reader && writer &&
        fvm_sunified_write(STYXRPC_NAMED_BOOLEAN, &enabled, 1, value, sizeof(value), &value_size) == FVM_S_OK &&
        styxrpc_named_recv_until(reader, &frame, &size, stop_during_reply, &reads) == STYXRPC_IO_CANCELLED &&
        !frame && !size &&
        styxrpc_named_send_until(writer, value, value_size, stop_during_reply, &writes) == STYXRPC_IO_CANCELLED;
    free(frame);
    styxrpc_vfs_close(reader, 0);
    styxrpc_vfs_close(writer, 0);
    return ok && styxrpc_module_slot_new_node(slot, "/stop-read", TEST_NODE_READ, &node) == STYXRPC_OK &&
        styxrpc_module_slot_new_node(slot, "/stop-write", TEST_NODE_READ, &node) == STYXRPC_OK;
}


/* EN: Supply size constant test bytes; use only on this disposable registry.
 * RU: Выдать size постоянных байт для одноразового тестового реестра. */
static int cell_entropy(void *state, unsigned char *bytes, size_t size)
{
    (void)state;
    memset(bytes, 0x5a, size);
    return 1;
}


/* EN: Exercise both SDK client directions and the maximum sized versioned frame.
 * local and remote are borrowed. Retire the cell even on a failed exchange.
 * RU: Проверить оба направления клиента SDK и максимальный кадр с ревизией.
 * local и remote заимствуются. Закрыть ячейку и при ошибке. */
static int versioned_cell(StyxClient *local, StyxClient *remote)
{
    unsigned char token[STYXRPC_CELL_TOKEN];
    unsigned char *large = malloc(STYXRPC_NAMED_MAX);
    if (!large)
    {
        return 0;
    }
    memset(large, 'x', STYXRPC_NAMED_MAX);
    large[0] = STYXRPC_NAMED_TEXT;
    StyxRpcVfsFile *owner = styxrpc_cell_create(local, large, STYXRPC_NAMED_MAX, token);
    uint64_t version = 0;
    unsigned char *frame = NULL;
    size_t size = 0;
    const unsigned char flag[] = {STYXRPC_NAMED_BOOLEAN, 1};
    int applied = -1;
    int ok = owner && styxrpc_cell_sample_until(remote, token, &version, &frame, &size, NULL, NULL) == STYXRPC_IO_OK &&
        size == STYXRPC_NAMED_MAX && !memcmp(large, frame, size) &&
        styxrpc_cell_commit_until(remote, token, version, flag, sizeof(flag), &applied, NULL, NULL) == STYXRPC_IO_OK &&
        applied == 1 &&
        styxrpc_cell_commit_until(local, token, version, large, STYXRPC_NAMED_MAX, &applied, NULL, NULL) == STYXRPC_IO_OK &&
        applied == 0;
    free(frame);
    frame = NULL;
    ok = ok && styxrpc_cell_sample_until(local, token, &version, &frame, &size, NULL, NULL) == STYXRPC_IO_OK &&
        size == sizeof(flag) && !memcmp(frame, flag, size) &&
        styxrpc_cell_commit_until(local, token, version, large, STYXRPC_NAMED_MAX, &applied, NULL, NULL) == STYXRPC_IO_OK &&
        applied == 1;
    free(frame);
    frame = NULL;
    ok = ok && styxrpc_cell_sample_until(remote, token, &version, &frame, &size, NULL, NULL) == STYXRPC_IO_OK &&
        size == STYXRPC_NAMED_MAX && !memcmp(large, frame, size);
    free(frame);
    free(large);
    styxrpc_vfs_close(owner, 0);
    return ok;
}


/* EN: Transfer one mixed typed path across two mounted SDK clients and attach
 * after the writer's root fid closes. All acquired fids are retired here.
 * RU: Передать смешанный пакет с путём между подключениями SDK и открыть
 * аренду после закрытия корневого fid отправителя. Закрыть полученные fid. */
static int typed_path(StyxClient *sender, StyxClient *recipient)
{
    const unsigned char value[] = {STYXRPC_NAMED_BOOLEAN, 1};
    const StyxRpcCellPathKey path[] = {
        {STYXRPC_CELL_PATH_NAME, 0, {(const unsigned char *)"items", 5}},
        {STYXRPC_CELL_PATH_INDEX, 2, {NULL, 0}}
    };
    unsigned char token[STYXRPC_CELL_TOKEN], descriptor[64], body[96];
    size_t depth, size, used, wire_size;
    unsigned char *wire = NULL;
    StyxRpcVfsFile *owner = styxrpc_cell_create(sender, value, sizeof(value), token);
    StyxRpcVfsFile *writer = styxrpc_named_open(sender, "/typed");
    StyxRpcVfsFile *reader = styxrpc_named_open(recipient, "/typed");
    StyxRpcNamedField fields[] = {{value, sizeof(value)}, {descriptor, 0}};
    int ok = owner && writer && reader &&
        styxrpc_named_cell_path_write(token, path, 2, descriptor, sizeof(descriptor), &fields[1].size) &&
        styxrpc_named_vector_write(fields, 2, body, sizeof(body), &size) &&
        styxrpc_named_srecord_pack_container(body, size, &wire, &wire_size);
    if (ok)
    {
        /* EN: Submit the offer before waiting on the other mount.
         * RU: Передать предложение до ожидания на другом подключении. */
        unsigned char header[STYXRPC_NAMED_HEADER] = {STYXRPC_NAMED_WRITE, 0, 0, 0, (unsigned char)wire_size};
        ok = styxrpc_vfs_file_write(writer, 0, header, sizeof(header), &used) == STYXRPC_IO_OK &&
            used == sizeof(header) &&
            styxrpc_vfs_file_write(writer, sizeof(header), wire, wire_size, &used) == STYXRPC_IO_OK &&
            used == wire_size;
    }
    styxrpc_vfs_close(owner, 0);
    unsigned char *received = NULL, *counted = NULL;
    size_t length, counted_size;
    ok = ok && styxrpc_named_recv(reader, &received, &length) == STYXRPC_IO_OK && length == wire_size &&
        !memcmp(wire, received, length) &&
        styxrpc_named_srecord_unpack_container(received, length, &counted, &counted_size) &&
        counted_size == size && !memcmp(body, counted, size) &&
        styxrpc_named_vector_read(counted, size, fields, 2, &used) && used == 2;
    free(wire);
    free(received);
    styxrpc_vfs_close(writer, 0);
    StyxRpcCellPathKey decoded[2];
    ok = ok && styxrpc_named_cell_path_read(fields[1].bytes, fields[1].size, decoded, 2, &depth) && depth == 2 &&
        decoded[0].kind == STYXRPC_CELL_PATH_NAME &&
        decoded[1].kind == STYXRPC_CELL_PATH_INDEX && decoded[1].index == 2;
    StyxRpcVfsFile *lease = ok ? styxrpc_cell_attach(recipient, fields[1].bytes + 1) : NULL;
    free(counted);
    styxrpc_vfs_close(reader, 0);
    received = NULL;
    ok = ok && lease && styxrpc_cell_get(lease, &received, &length) == STYXRPC_IO_OK &&
        length == sizeof(value) && !memcmp(received, value, sizeof(value));
    free(received);
    styxrpc_vfs_close(lease, 0);
    return ok;
}


/* EN: Hold a cell in the hosted FIFO while its writer and issuer close.
 * Run with both mounts in each role. Close every allocated fid on return.
 * RU: Удерживать ячейку в хостовом FIFO после закрытия писателя и владельца.
 * Проверить обе роли обоих подключений и закрыть все созданные fid. */
static int buffered(StyxClient *sender, StyxClient *recipient)
{
    const char path[] = "/buffered-cell";
    const unsigned char value[] = {STYXRPC_NAMED_TEXT, 'q'};
    unsigned char token[STYXRPC_CELL_TOKEN], wire[FVM_SUNIFIED_OVERHEAD + STYXRPC_CELL_TOKEN];
    StyxRpcVfsFile *owner = styxrpc_cell_create(sender, value, sizeof(value), token);
    StyxRpcVfsFile *writer = NULL, *reader = NULL;
    size_t extent;
    int valid = owner &&
        fvm_sunified_write(STYXRPC_NAMED_CELL_REF, token, sizeof(token), wire, sizeof(wire), &extent) == FVM_S_OK &&
        styxrpc_named_open_buffered_until(sender, path, 2, &writer, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_open_buffered_until(recipient, path, 2, &reader, NULL, NULL) == STYXRPC_IO_OK &&
        styxrpc_named_send(writer, wire, extent) == STYXRPC_IO_OK;
    styxrpc_vfs_close(writer, 0);
    styxrpc_vfs_close(owner, 0);
    unsigned char *frame = NULL;
    size_t size;
    valid = valid && styxrpc_named_recv(reader, &frame, &size) == STYXRPC_IO_OK &&
        size == extent && !memcmp(frame, wire, size);
    StyxRpcVfsFile *lease = valid ? styxrpc_cell_attach(recipient, token) : NULL;
    free(frame);
    styxrpc_vfs_close(reader, 0);
    frame = NULL;
    valid = lease && styxrpc_cell_get(lease, &frame, &size) == STYXRPC_IO_OK &&
        size == sizeof(value) && !memcmp(frame, value, size);
    free(frame);
    styxrpc_vfs_close(lease, 0);
    return valid;
}


#include "named_peer_records.inc"


/* EN: Disconnect the shared peer and require a local unanswered read to return.
 * RU: Разорвать связь и проверить возврат локального чтения без пары. */
static int cancellation(StyxClient *local, StyxClient *remote)
{
    unsigned char token[STYXRPC_CHANNEL_TOKEN];
    StyxRpcVfsFile *waiting = NULL;
    if (styxrpc_channel_private_until(local, 1, NULL, token, &waiting, NULL, NULL) != STYXRPC_IO_OK)
    {
        return 0;
    }
    styxclientshutdown(remote);
    unsigned char *frame = NULL;
    size_t size;
    int canceled = styxrpc_named_recv(waiting, &frame, &size) != STYXRPC_IO_OK;
    free(frame);
    styxrpc_vfs_close(waiting, 1);
    return canceled;
}


#include "named_peer_carrier.inc"
#include "named_peer_private.inc"
#include "named_peer_wait_wire.inc"
#include "named_peer_typed_cells.inc"

/* EN: Use the library's real remote and local service fids on a connected stream.
 * RU: Использовать настоящие удалённые и локальные fid библиотеки на соединённом потоке. */
static int check(StyxRpcModuleSlot *slot, StyxRpcNamedRegistry *registry)
{
    int fds[2];
    if (!registry || socketpair(AF_UNIX, SOCK_STREAM, 0, fds))
    {
        return 0;
    }
    StyxRpcNamedPeer *peer = styxrpc_named_peer_host(phyposixfd(fds[0], TEST_STREAM), registry,
        TEST_MSIZE, TEST_WAIT_MS, TEST_TAGS);
    StyxClient *remote = styxclientmountphy(phyposixfd(fds[1], TEST_STREAM),
        TEST_MSIZE, "test", "", TEST_WAIT_MS, TEST_TAGS);
    StyxClient *local = styxrpc_named_peer_client(peer);
    int ok = local && remote && lifetime(slot, local, remote) &&
        replaced_parent(slot, local, remote) && stop_waits(slot, local, remote) &&
        versioned_cell(local, remote) && typed_path(local, remote) && typed_path(remote, local) &&
        primitive_cells(local, remote) && primitive_cells(remote, local) &&
        authored_cell(local, remote) && authored_cell(remote, local) &&
        authored_graph(local, remote) && authored_graph(remote, local) &&
        buffered(local, remote) && buffered(remote, local) &&
        srecord_port(local, remote) && srecord_port(remote, local) &&
        container_port(local, remote) && container_port(remote, local) &&
        carrier_handoff(local, remote) && carrier_handoff(remote, local) &&
        private_fifo(local, remote) && private_fifo(remote, local) && private_large(remote, local) &&
        cancellation(local, remote);
    styxclientshutdown(remote);
    styxclientfree(remote);
    styxrpc_named_peer_destroy(peer);
    return ok;
}


/* EN: Exercise two fids on the local-only service without a delegated lane.
 * RU: Проверить два fid локальной службы без выданного внешнего потока. */
static int check_local(StyxRpcNamedRegistry *registry)
{
    StyxRpcNamedPeer *peer = styxrpc_named_peer_local(registry, TEST_MSIZE, TEST_WAIT_MS, TEST_TAGS);
    StyxClient *client = styxrpc_named_peer_client(peer);
    int ok = client && private_fifo(client, client);
    styxrpc_named_peer_destroy(peer);
    return ok;
}


/* EN: Construct the namespace, run the hosted checks and release in owner order.
 * RU: Создать пространство имён, выполнить проверки и освободить владельцев по порядку. */
int main(void)
{
    const StyxRpcControlSpec spec = {.upload_limit = 1, .upload = upload, .command = command, .status = status};
    StyxRpcControl *control = NULL;
    if (styxrpc_control_create(&spec, &control) != STYXRPC_OK)
    {
        return 1;
    }
    StyxRpcModuleSlot *slot = styxrpc_module_slot_create(control);
    StyxRpcNamedRegistry *registry = styxrpc_module_slot_named_registry(slot);
    int ok = styxrpc_named_cells_enable(registry, cell_entropy, NULL) &&
        styxrpc_named_diagnostics_enable(registry) && wire_wait(registry) &&
        check_local(registry) && check(slot, registry);
    styxrpc_named_destroy(registry);
    styxrpc_module_slot_destroy(slot);
    styxrpc_control_destroy(control);
    if (!ok)
    {
        fputs("paired named service lifetime check failed\n", stderr);
    }
    return ok ? 0 : 1;
}
