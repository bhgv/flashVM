/* Copyright (c) 2026 bhgv
 * EN: Publish and resolve FlashVM through an explicitly selected VFS device.
 * RU: Публикация и разрешение FlashVM через явно выбранное устройство VFS.
 */
#include "flashvm_device.h"
#include "flashvm_port_file.h"
#include "named_channels.h"
#include "vfs/export.h"
#include "vfs/resource.h"
#include "mount_grant.h"
#include "styxrpc/exchange.h"
#include "styxrpc/control_events.h"
#include "styxrpc/named_channel.h"
#include <stdlib.h>
#include <string.h>


/* EN: The read-only connect file authorizes one job for one movie session.
 * RU: Файл connect на чтение выдаёт одну сессию фильма одной задаче. */
typedef struct FlashvmConnect
{
    StyxClient *player; /* Owned player session checked when acquiring the device. */
    size_t position; /* Read cursor used only by the current holder. */
    int busy; /* Atomic claim covering upload, playback and terminal use. */
} FlashvmConnect;


/* EN: Describe connect without claiming the borrowed live device.
 * RU: Описать connect без захвата заимствованного устройства. */
static FVM_Result connect_info(void *state, const char *path, FVM_FileInfo *info)
{
    FlashvmConnect *device = state;
    if (strcmp(path, ".") || !styxclientalive(device->player))
    {
        return FVM_NOT_FOUND;
    }
    memset(info, 0, sizeof(*info));
    strcpy(info->name, DVM_FLASHVM_CONNECT);
    info->mode = 0444;
    info->length.low = sizeof(DVM_FLASHVM_PROFILE) - 1;
    return FVM_OK;
}


/* EN: Report held connect metadata for consumers that stat the opened fid.
 * RU: Вернуть метаданные удержанного connect при stat открытого fid. */
static FVM_Result connect_cursor_info(void *state, FVM_FileInfo *info)
{
    return connect_info(state, ".", info);
}


/* EN: Copy the device declaration through the exclusive cursor and report its confirmed length.
 * RU: Скопировать объявление устройства через единственный курсор и вернуть подтверждённую длину. */
static FVM_Result connect_read(void *state, void *bytes, size_t count, size_t *received)
{
    FlashvmConnect *device = state;
    size_t size = sizeof(DVM_FLASHVM_PROFILE) - 1;
    size_t left = device->position < size ? size - device->position : 0;
    *received = count < left ? count : left;
    if (*received)
    {
        memcpy(bytes, DVM_FLASHVM_PROFILE + device->position, *received);
        device->position += *received;
    }
    return FVM_OK;
}


/* EN: Set the ordinary absolute byte offset on the sole open connect cursor.
 * RU: Установить обычное абсолютное смещение единственного открытого connect. */
static FVM_Result connect_seek(void *state, long offset, int origin, long *position)
{
    if (origin != FVM_FILE_SEEK_START || offset < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    ((FlashvmConnect *)state)->position = (size_t)offset;
    *position = offset;
    return FVM_OK;
}


/* EN: Return the borrowed device's cursor to the next job without disconnecting the player.
 * RU: Освободить курсор устройства для следующей задачи, сохранив соединение плеера. */
static void connect_close(void *state)
{
    FlashvmConnect *device = state;
    __atomic_store_n(&device->busy, 0, __ATOMIC_RELEASE);
}


/* EN: Open the acquisition file once in read mode. Output owns the claim until close.
 * RU: Открыть файл выдачи один раз на чтение. Результат держит захват до закрытия. */
static FVM_Result connect_open(void *state, const char *path, const char *mode, DVM_VfsHandle *out)
{
    static const DVM_VfsOps operations = {.info = connect_cursor_info, .read = connect_read,
        .seek = connect_seek, .close = connect_close};
    FlashvmConnect *device = state;
    if (strcmp(path, ".") || strcmp(mode, "r") || !styxclientalive(device->player) ||
        __atomic_exchange_n(&device->busy, 1, __ATOMIC_ACQ_REL))
    {
        return FVM_ERROR;
    }
    device->position = 0;
    *out = (DVM_VfsHandle){.ops = &operations, .state = device, .native_flags = DVM_VFS_CANCEL_CLOSE};
    return FVM_OK;
}


/* EN: Release the device state and its player pin after all acquisition fids retire.
 * RU: Освободить устройство и ссылку на плеер после закрытия всех fid выдачи. */
static void connect_destroy(void *state)
{
    FlashvmConnect *device = state;
    styxclientfree(device->player);
    free(device);
}


/* EN: Retain the session in a new owned acquisition-file provider, or return NULL.
 * RU: Удержать сессию в новом собственном провайдере файла выдачи либо вернуть NULL. */
static DVM_Provider *connect_file(StyxClient *player)
{
    static const DVM_ProviderOps operations = {.info = connect_info, .open = connect_open,
        .destroy = connect_destroy, .flags = DVM_PROVIDER_STABLE_BIND};
    FlashvmConnect *device = calloc(1, sizeof(*device));
    if (!device || !styxclientretain(player))
    {
        free(device);
        return NULL;
    }
    device->player = player;
    DVM_Provider *profile = dvm_provider_create_routed(&operations, device, NULL, 0, DVM_PROVIDER_CANCEL_PATH, NULL);
    if (!profile)
    {
        connect_destroy(device);
    }
    return profile;
}


/* EN: Bind the documented files while transferring no ownership from caller. Return an owned view.
 * RU: Связать документированные файлы без передачи ссылок вызывающего. Вернуть собственное дерево. */
static DVM_Provider *device_view(DVM_Provider *player, DVM_Provider *profile, DVM_Provider *terminal,
    DVM_Provider *exchange, DVM_Provider *named)
{
    DVM_View *view = dvm_view_create(NULL, NULL, NULL);
    unsigned io = FVM_ACCESS_READ | FVM_ACCESS_WRITE;
    if (!view || !player || !profile || !terminal || !exchange || !named ||
        !dvm_view_map(view, "/" DVM_FLASHVM_CONNECT, profile, ".", FVM_ACCESS_READ, 0) ||
        !dvm_view_map(view, "/" STYXRPC_NAMED_SERVICE, named, ".", io, 0) ||
        !dvm_view_map(view, "/" DVM_FLASHVM_NAMED_POLL, named, DVM_NAMED_POLL, io, 0) ||
        !dvm_view_map(view, "/.upload", player, ".upload", FVM_ACCESS_WRITE, 0) ||
        !dvm_view_map(view, "/.state", player, ".state", io, 0) ||
        !dvm_view_map(view, "/.debug-sources", player, ".debug-sources", FVM_ACCESS_READ, 0) ||
        !dvm_view_map(view, "/.debug-movie", player, ".debug-movie", io, 0) ||
        !dvm_view_map(view, "/" STYXRPC_CONTROL_EVENTS_NAME, player, STYXRPC_CONTROL_EVENTS_NAME, FVM_ACCESS_READ, 0) ||
        !dvm_view_map(view, "/" STYXRPC_CONTROL_MOVIE_EVENTS_NAME, player, STYXRPC_CONTROL_MOVIE_EVENTS_NAME, FVM_ACCESS_READ, 0) ||
        !dvm_view_map(view, "/" DVM_FLASHVM_PORTS STYXRPC_UNIBUS_FILE, terminal, ".", io, 0) ||
        !dvm_view_map(view, "/" DVM_FLASHVM_PORTS STYXRPC_EXCHANGE_DEFAULT, exchange, ".", io, 0))
    {
        dvm_view_discard(view);
        return NULL;
    }
    return dvm_view_freeze(view);
}


/* EN/RU: See flashvm_device.h. / См. flashvm_device.h. */
DVM_Provider *dvm_flashvm_export(StyxClient *client, DVM_Provider *named)
{
    DVM_Provider *player = styxclientretain(client) ? styxmountprovider(client, FVM_ACCESS_MASK) : NULL;
    DVM_Provider *profile = player ? connect_file(client) : NULL;
    DVM_Provider *terminal = player ? dvm_flashvm_port_file(client, STYXRPC_UNIBUS_FILE, 1) : NULL;
    DVM_Provider *exchange = terminal ? dvm_flashvm_port_file(client, STYXRPC_EXCHANGE_DEFAULT, 0) : NULL;
    DVM_Provider *view = device_view(player, profile, terminal, exchange, named);
    dvm_provider_release(exchange);
    dvm_provider_release(terminal);
    dvm_provider_release(profile);
    dvm_provider_release(player);
    return view;
}


/* EN: Read the exact finite device declaration, including EOF, through the borrowed root.
 * RU: Прочитать точное конечное объявление, включая конец файла, через заимствованный корень. */
static int declares_device(DVM_Provider *root, DVM_VfsHandle *input)
{
    if (!root || dvm_provider_open(root, DVM_FLASHVM_CONNECT, "r", input) != FVM_OK)
    {
        return 0;
    }
    char bytes[sizeof(DVM_FLASHVM_PROFILE)];
    size_t used = 0;
    int valid = 0;
    while (used < sizeof(bytes))
    {
        DVM_IoResult read = dvm_vfs_read_chunk(input, bytes + used, sizeof(bytes) - used);
        if (read.status != FVM_OK || !(read.flags & DVM_IO_PREFIX) || (read.flags & DVM_IO_UNCERTAIN))
        {
            break;
        }
        used += read.count;
        if (!read.count || read.stop == DVM_IO_EOF)
        {
            valid = used == sizeof(DVM_FLASHVM_PROFILE) - 1 && !memcmp(bytes, DVM_FLASHVM_PROFILE, used);
            break;
        }
    }
    return valid;
}


/* EN/RU: See flashvm_device.h. / См. flashvm_device.h. */
DVM_Provider *dvm_flashvm_select(DVM_Namespace *group, const char *path, DVM_VfsHandle *claim)
{
    DVM_ResourcePlan selected;
    if (!dvm_resource_plan(group, path, 0, &selected))
    {
        return NULL;
    }
    DVM_Provider *root = dvm_union_select(&selected, 0) == FVM_OK && selected.provider && selected.directory ?
        dvm_provider_capture(selected.provider, selected.relative) : NULL;
    dvm_resource_close(&selected);
    if (declares_device(root, claim))
    {
        return root;
    }
    dvm_vfs_close(claim);
    dvm_provider_release(root);
    return NULL;
}


/* EN/RU: See flashvm_device.h. Walk only from the held directory.
 * См. flashvm_device.h. Пройти путь только от удерживаемого каталога. */
StyxRpcStatus dvm_flashvm_messages(DVM_Provider *root, StyxClient *client, const char *name,
    const StyxRpcMessageSpec *spec, StyxRpcMessagePort **out)
{
    if (!root)
    {
        return styxrpc_messages_open_at(client, name, spec, out);
    }
    name = name ? name : STYXRPC_UNIBUS_FILE;
    if (strcmp(name, STYXRPC_UNIBUS_FILE) && strcmp(name, STYXRPC_EXCHANGE_DEFAULT))
    {
        return STYXRPC_INVALID;
    }
    char path[sizeof(DVM_FLASHVM_PORTS) + sizeof(STYXRPC_UNIBUS_FILE) + sizeof(STYXRPC_EXCHANGE_DEFAULT)];
    strcpy(path, DVM_FLASHVM_PORTS);
    strcat(path, name);
    StyxFid *base = styxmountgrantfid(root, client, FVM_ACCESS_READ | FVM_ACCESS_WRITE);
    StyxFid *file = base ? styxclientwalkfrom(base, path) : NULL;
    styxclientclunk(base);
    return dvm_flashvm_message_fid(client, file, spec, out);
}
