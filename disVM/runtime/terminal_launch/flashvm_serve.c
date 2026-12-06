/* Copyright (c) 2026 bhgv
 * EN: Export one configured FlashVM connection to a namespace that mounts it.
 * RU: Выдать одно настроенное подключение FlashVM рабочему пространству, которое его монтирует.
 */
#include "flashvm_device.h"
#include "config.h"
#include "../../native/client/msize_config.h"
#include "entropy.h"
#include "mount_assets.h"
#include "named_channels.h"
#include "vfs/export.h"
#include "vfs/module_adapter.h"
#include "vfs/resource.h"
#include "styxrpc/named_peer.h"
#include "caller_styx.h"
#include "drivers/posix/fd.h"
#include "mux/bidir.h"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#define DVM_FLASHVM_PHY (PHY_STREAM | PHY_ORDERED | PHY_RELIABLE) /* Ordered connected byte stream. */


/* EN: Return an owned reverse view for the optional absolute asset package.
 * RU: Вернуть собственное встречное дерево для пакета ресурсов с абсолютным путём. */
static DVM_Provider *flashvm_assets(const char *package)
{
    DVM_Namespace *group = dvm_namespace_create("/", "/", NULL);
    DVM_Provider *assets = NULL;
    DVM_ResourcePlan plan;
    if (group && dvm_terminal_mount_assets(group, package) && dvm_resource_plan(group, "/ide-assets", 0, &plan))
    {
        if (dvm_union_select(&plan, 0) == FVM_OK)
        {
            assets = dvm_provider_capture(plan.provider, plan.relative);
        }
        dvm_resource_close(&plan);
    }
    dvm_namespace_release(group);
    return assets;
}


/* EN: Offer the same named service to the player. The read-only scope opts in to its named lane.
 * RU: Выдать плееру ту же службу имён. Область чтения включает его именованные каналы. */
static DVM_Provider *player_view(DVM_Provider *assets, DVM_Provider *named)
{
    unsigned char scope[STYXRPC_MODULE_REF_SCOPE_SIZE];
    DVM_Provider *nonce = dvm_terminal_entropy(scope, sizeof(scope)) ? dvm_module_adapter(scope, sizeof(scope)) : NULL;
    DVM_View *view = nonce ? dvm_view_create(NULL, NULL, NULL) : NULL;
    unsigned reads = FVM_ACCESS_READ | FVM_ACCESS_EXEC;
    int mapped = view && (!assets || (dvm_view_map(view, "/", assets, ".", reads, DVM_VIEW_TREE) &&
        dvm_view_map(view, "/ide-assets", assets, ".", reads, DVM_VIEW_TREE))) &&
        dvm_view_map(view, "/" STYXRPC_NAMED_SERVICE, named, ".", FVM_ACCESS_READ | FVM_ACCESS_WRITE, 0) &&
        dvm_view_map(view, "/" STYXRPC_MODULE_REF_SCOPE_FILE, nonce, ".", FVM_ACCESS_READ, 0);
    dvm_provider_release(nonce);
    if (!mapped)
    {
        dvm_view_discard(view);
        return NULL;
    }
    return dvm_view_freeze(view);
}


/* EN: Consume the two sockets. Keep one player client until the device export disconnects.
 * RU: Принять два сокета. Удерживать одного клиента плеера до отключения экспорта. */
static int serve_flashvm(int export_fd, int player_fd, DVM_Provider *assets)
{
    int breaker = dup(player_fd);
    if (breaker < 0)
    {
        close(export_fd);
        close(player_fd);
        return 0;
    }
    DVM_Provider *named = dvm_named_channels_provider(NULL);
    DVM_Provider *shared = named ? player_view(assets, named) : NULL;
    PhyBidir *mux = phybidircreate(phyposixfd(player_fd, DVM_FLASHVM_PHY), 65536);
    StyxCallerServer *reverse = mux && shared ? styxcallerserver_view(phybidirchannel(mux, 1), shared) : NULL;
    dvm_provider_release(shared);
    StyxClient *player = reverse ? styxclientmountphy(phybidirchannel(mux, 0), styxconfiguredmsize(STYX_HOST_MSIZE),
        "flashvm-device", "", 5000, 8) : NULL;
    DVM_Provider *device = player ? dvm_flashvm_export(player, named) : NULL;
    dvm_provider_release(named);
    StyxCallerServer *service = NULL;
    if (device)
    {
        service = styxcallerserver_view(phyposixfd(export_fd, DVM_FLASHVM_PHY), device);
    }
    else
    {
        close(export_fd);
    }
    int served = service != NULL;
    styxcallerjoin(service);
    shutdown(breaker, SHUT_RDWR);
    close(breaker);
    styxcallerjoin(reverse);
    dvm_provider_release(device);
    styxclientfree(player);
    phybidirfree(mux);
    return served;
}


/* EN/RU: See flashvm_device.h. / См. flashvm_device.h. */
int dvm_styx_flashvm_cli(int argc, char **argv)
{
    int local = argc >= 5 && !strcmp(argv[3], "--player-unix");
    if ((argc != 5 && argc != 7) || (!local && strcmp(argv[3], "--player-fd")) ||
        (local && argv[4][0] != '/') ||
        (argc == 7 && (strcmp(argv[5], "--assets") || argv[6][0] != '/')))
    {
        fprintf(stderr, "usage: disvm --styx-flashvm-serve-fd EXPORT_FD (--player-fd PLAYER_FD | --player-unix SOCKET) [--assets ABSOLUTE_PACKAGE]\n");
        return 2;
    }
    int export_fd = dvm_terminal_connected(argv[2]);
    int player_fd = -1;
    if (export_fd >= 0)
    {
        player_fd = local ? dvm_terminal_unix(argv[4]) : dvm_terminal_connected(argv[4]);
    }
    struct stat export_socket, player_socket;
    if (export_fd < 0 || player_fd < 0 || fstat(export_fd, &export_socket) || fstat(player_fd, &player_socket) ||
        (export_socket.st_dev == player_socket.st_dev && export_socket.st_ino == player_socket.st_ino))
    {
        if (export_fd >= 0)
        {
            close(export_fd);
        }
        if (player_fd >= 0)
        {
            close(player_fd);
        }
        fprintf(stderr, "disvm: cannot acquire distinct FlashVM player and export streams\n");
        return 2;
    }
    DVM_Provider *assets = argc == 7 ? flashvm_assets(argv[6]) : NULL;
    if (argc == 7 && !assets)
    {
        close(export_fd);
        close(player_fd);
        fprintf(stderr, "disvm: cannot open FlashVM device assets\n");
        return 1;
    }
    int served = serve_flashvm(export_fd, player_fd, assets);
    dvm_provider_release(assets);
    if (!served)
    {
        fprintf(stderr, "disvm: cannot export the selected FlashVM session\n");
    }
    return served ? 0 : 1;
}
