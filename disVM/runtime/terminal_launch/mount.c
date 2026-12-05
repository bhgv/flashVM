/* Copyright (c) 2026 bhgv
 * EN: Boot a local Dis program with a bidirectional Styx mount at /peer.
 * RU: Запуск локальной программы Dis с двусторонним маунтом Styx в /peer.
 */
#include "config.h"
#include "offer.h"
#include "unibus_server.h"
#include "peer_mount.h"
#include "serve_libraries.h"
#include "launch_send.h"
#include "mount.h"
#include "paired_ui.h"
#include "migration/mounted.h"
#include "mount_assets.h"
#include "named_channels.h"
#include "module_refs.h"
#include "executable_nodes.h"
#include "live_modules.h"
#include "disvm/unibus_binding.h"
#include "vfs/cancel.h"
#include "vfs/boot.h"
#include "vfs/launch/runtime.h"
#include "vfs/export.h"
#include "drivers/posix/fd.h"
#include "mux/bidir.h"
#include "styxrpc/nodes.h"
#include "styxrpc/named_peer.h"
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>
#include <sys/stat.h>
#include "vfs/program_view.h"
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>


#include "mount_runtime.inc"


typedef struct MountedLaunch
{
    DVM_Provider *request; /* Owned exact remote request file. */
    unsigned long tag; /* Record type selected at mount setup. */
    StyxClient *client; /* Borrowed while the routed mount is retained. */
    int wait; /* Use the read/write launch fid when advertised. */
    int scoped; /* Keep the callback tree alive through owner shutdown. */
} MountedLaunch;


/* EN: Drop an owned launch configuration after its last captured mount retires.
 * RU: Освободить конфигурацию запуска после последнего захвата маунта. */
static void release_launch(void *state)
{
    MountedLaunch *launch = state;
    dvm_provider_release(launch->request);
    free(launch);
}


typedef struct ScopedAddress
{
    StyxClient *client; /* Owned connection pin. */
    DVM_LaunchAddress *request; /* Owned process-framed sender. */
    DVM_Provider *completion; /* Optional one-shot status file. */
} ScopedAddress;


/* EN: Retire the sender and the carrier pin.
 * RU: Освободить отправителя и ссылку на транспорт. */
static void release_scoped(void *state)
{
    ScopedAddress *scope = state;
    dvm_provider_release(scope->completion);
    dvm_launch_address_free(scope->request);
    styxclientfree(scope->client);
    free(scope);
}


/* EN: Send once and keep the caller scope available until the one-shot peer exits.
 * RU: Отправить один раз и удерживать контекст до выхода одноразового провайдера. */
static DVM_LaunchDelivery send_scoped(void *state, uint32_t pid, const void *bytes, size_t size)
{
    ScopedAddress *scope = state;
    DVM_LaunchDelivery result = dvm_launch_address_send_process(scope->request, pid, bytes, size);
    if (result != DVM_LAUNCH_NOT_SENT)
    {
        DVM_VfsHandle reader = {0};
        int opened = scope->completion && dvm_provider_open(scope->completion, ".", "r", &reader) == FVM_OK;
        const struct timespec pause = {0, 10000000};
        while (styxclientalive(scope->client) && !dvm_cancel_requested(dvm_cancel_current()))
        {
            if (opened)
            {
                char bytes[8];
                DVM_IoResult status = dvm_vfs_read_chunk(&reader, bytes, sizeof(bytes));
                if (status.status != FVM_OK || status.count)
                {
                    break;
                }
            }
            nanosleep(&pause, NULL);
        }
        dvm_vfs_close(&reader);
    }
    return result;
}


/* EN: Return a fresh address for the same pinned request file.
 * RU: Выдать адрес для того же закреплённого файла запросов. */
static DVM_LaunchAddress *resolve_launch(void *state)
{
    MountedLaunch *launch = state;
    if (launch->wait)
    {
        return styxterminallaunchwaitaddress(launch->request, launch->tag);
    }
    if (!launch->scoped)
    {
        return styxterminallaunchaddress(launch->request, launch->tag);
    }
    ScopedAddress *scope = calloc(1, sizeof(*scope));
    if (!scope || !styxclientretain(launch->client))
    {
        free(scope);
        return NULL;
    }
    scope->client = launch->client;
    if (styxclientretain(launch->client))
    {
        scope->completion = styxmountproviderat(launch->client, ".exit", FVM_ACCESS_READ);
    }
    scope->request = styxterminallaunchcalleraddress(launch->request, launch->tag);
    DVM_LaunchAddress *address = scope->request ?
        dvm_launch_address_process_transport(send_scoped, scope, release_scoped) : NULL;
    if (!address)
    {
        release_scoped(scope);
    }
    return address;
}


/* EN: Read a bounded exact declaration without interpreting untrusted paths or tags.
 * RU: Прочитать точное объявление без разбора недоверенных путей и тегов. */
static const char *discover_launch(StyxClient *client)
{
    if (!styxclientretain(client))
    {
        return NULL;
    }
    DVM_Provider *offer = styxmountproviderat(client, ".interface", FVM_ACCESS_READ);
    DVM_VfsHandle reader = {0};
    if (!offer || dvm_provider_open(offer, ".", "r", &reader) != FVM_OK)
    {
        dvm_provider_release(offer);
        return NULL;
    }
    unsigned char bytes[sizeof(DVM_STYX_LAUNCH_CONTEXT)];
    size_t size = 0;
    const char *profile = NULL;
    while (size < sizeof(bytes))
    {
        DVM_IoResult read = dvm_vfs_read_chunk(&reader, bytes + size, sizeof(bytes) - size);
        if (read.status != FVM_OK || !(read.flags & DVM_IO_PREFIX) || (read.flags & DVM_IO_UNCERTAIN))
        {
            break;
        }
        size += read.count;
        if (!read.count || read.stop == DVM_IO_EOF)
        {
            if (size == sizeof(DVM_STYX_LAUNCH_CONTEXT) - 1 &&
                !memcmp(bytes, DVM_STYX_LAUNCH_CONTEXT, size))
            {
                profile = DVM_STYX_LAUNCH_CONTEXT;
            }
            else if (size == sizeof(DVM_STYX_LAUNCH_RAW) - 1 &&
                !memcmp(bytes, DVM_STYX_LAUNCH_RAW, size))
            {
                profile = DVM_STYX_LAUNCH_RAW;
            }
            break;
        }
    }
    dvm_vfs_close(&reader);
    dvm_provider_release(offer);
    return profile;
}


/* EN: Pin the server's exact request file and determine its completion mode.
 * RU: Закрепить точный файл запроса и определить режим завершения. */
static MountedLaunch *open_launch_route(StyxClient *client, const char *request, unsigned long tag, int scoped)
{
    MountedLaunch *launch = calloc(1, sizeof(*launch));
    if (!launch || !styxclientretain(client))
    {
        free(launch);
        return NULL;
    }
    launch->tag = tag;
    launch->client = client;
    launch->scoped = scoped;
    unsigned access = FVM_ACCESS_WRITE | (scoped ? FVM_ACCESS_READ : 0);
    launch->request = styxmountproviderat(client, request, access);
    if (!launch->request)
    {
        release_launch(launch);
        return NULL;
    }
    FVM_FileInfo info;
    launch->wait = scoped && dvm_provider_info(launch->request, ".", &info) == FVM_OK &&
        !info.directory && (info.mode & 0444);
    return launch;
}


#include "mount_programs.inc"
#include "mount_upload.inc"


/* EN: Consume an attached client and configure an exact optional launch route.
 * RU: Принять подключённый клиент и настроить точный маршрут запуска. */
DVM_Provider *dvm_terminal_mount_peer(StyxCallerServer *reverse, StyxClient *client,
    const char *entry, const char *request, unsigned long tag, int scoped)
{
    int automatic = !entry;
    if (automatic)
    {
        const char *profile = discover_launch(client);
        if (!profile)
        {
            return styxcallermount(reverse, client, FVM_ACCESS_MASK);
        }
        entry = DVM_STYX_LAUNCH_ENTRY;
        request = DVM_STYX_LAUNCH_REQUEST;
        tag = DVM_STYX_LAUNCH_TAG;
        scoped = !strcmp(profile, DVM_STYX_LAUNCH_CONTEXT);
    }
    DVM_Provider *mount = mount_launch_programs(client, entry, request, tag, scoped, automatic && scoped);
    if (!mount || !styxcallerbind(reverse, mount))
    {
        dvm_provider_release(mount);
        return NULL;
    }
    return mount;
}


#include "live_namespace.inc"


/* EN: Dial the explicitly selected local stream. Return an owned descriptor.
 * RU: Подключиться к выбранному локальному потоку. Вернуть свой дескриптор. */
static int dial_unix(const char *path)
{
    struct sockaddr_un address;
    int fd;
    if (path[0] != '/' || strlen(path) >= sizeof(address.sun_path))
    {
        errno = EINVAL;
        return -1;
    }
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    memcpy(address.sun_path, path, strlen(path) + 1);
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
    {
        return -1;
    }
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) || connect(fd, (struct sockaddr *)&address, sizeof(address)))
    {
        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}


/* EN: Adopt the configured stream and mount with forward lane 0 and reverse lane 1.
 * RU: Принять настроенный поток и монтировать с прямым каналом 0 и встречным 1. */
int dvm_styx_mount_cli(int argc, char **argv)
{
    int tcp = !strcmp(argv[1], "--styx-mount-tcp");
    int local = !strcmp(argv[1], "--styx-mount-unix");
    int separator = tcp ? 4 : 3;
    const char *entry = NULL;
    const char *request = NULL;
    unsigned long tag = 0;
    int scoped = argc > separator && !strcmp(argv[separator], "--launch-context");
    if (argc >= separator + 5 && (scoped || !strcmp(argv[separator], "--launch")))
    {
        entry = argv[separator + 1];
        request = argv[separator + 2];
        const char *tag_text = argv[separator + 3];
        char *end;
        errno = 0;
        tag = strtoul(tag_text, &end, 10);
        if (errno || tag_text[0] < '0' || tag_text[0] > '9' || *end || !tag || tag > UINT32_MAX)
        {
            fprintf(stderr, "disvm: invalid launch record tag\n");
            return 2;
        }
        separator += 4;
    }
    int raw = !entry && argc > separator && !strcmp(argv[separator], "--raw");
    if (raw)
    {
        separator++;
    }
    const char *path = "/peer";
    const char *assets = NULL, *document = NULL;
    int fresh = 0, live_load = 0;
    if (argc > separator + 1 && !strcmp(argv[separator], "--at"))
    {
        path = argv[separator + 1];
        separator += 2;
        if (!dvm_terminal_mount_path_valid(path))
        {
            fprintf(stderr, "disvm: --at requires a canonical absolute Styx mount path\n");
            return 2;
        }
    }
    if (!raw && argc > separator + 1 && !strcmp(argv[separator], "--assets"))
    {
        assets = argv[separator + 1];
        separator += 2;
    }
    if (!raw && argc > separator && !strcmp(argv[separator], "--live-dis-load"))
    {
        live_load = 1;
        separator++;
    }
    const char *upload_path = NULL, *upload_name = NULL;
    if (argc > separator && !strcmp(argv[separator], "--upload"))
    {
        if (raw || argc - separator < 3 || !argv[separator + 1][0] ||
            !styxunibusprogramname(argv[separator + 2]))
        {
            fprintf(stderr, "disvm: --upload requires LOCAL.dis NAME.dis on a bidirectional mount\n");
            return 2;
        }
        upload_path = argv[separator + 1];
        upload_name = argv[separator + 2];
        separator += 3;
    }
    if (!raw && argc > separator + 1 && (!strcmp(argv[separator], "--document") || !strcmp(argv[separator], "--new")))
    {
        fresh = !strcmp(argv[separator], "--new");
        document = argv[separator + 1];
        separator += 2;
    }
    int descriptors[DVM_LAUNCH_FD_COUNT] = {0};
    int granted = 0;
    while (argc > separator + 1 && (!strcmp(argv[separator], "--fd3") || !strcmp(argv[separator], "--fd")))
    {
        int legacy = !strcmp(argv[separator], "--fd3");
        char *end;
        long number = 3;
        if (!legacy)
        {
            const char *number_text = argv[++separator];
            number = strtol(number_text, &end, 10);
            if (!*number_text || *end || number < 3 || number >= DVM_LAUNCH_FD_COUNT || argc <= separator + 1)
            {
                fprintf(stderr, "disvm: --fd requires a guest FD 3 through %u and a host FD\n",
                    DVM_LAUNCH_FD_COUNT - 1);
                return 2;
            }
        }
        const char *descriptor = argv[separator + 1];
        long supplied = strtol(descriptor, &end, 10);
        struct stat metadata;
        if (!*descriptor || *end || supplied < 3 || supplied > INT_MAX || descriptors[number] ||
            fstat((int)supplied, &metadata) || (!S_ISREG(metadata.st_mode) && !S_ISSOCK(metadata.st_mode)))
        {
            fprintf(stderr, "disvm: --fd/--fd3 requires a unique guest number and a delegated file or connected stream FD >= 3\n");
            return 2;
        }
        descriptors[number] = (int)supplied;
        granted = 1;
        separator += 2;
    }
    LibraryMount libraries[LIBRARY_MOUNT_LIMIT];
    size_t library_count = 0;
    int library_options = dvm_terminal_parse_libraries(libraries, &library_count, argc, argv, &separator);
    if (!library_options || (raw && library_count) || argc <= separator + 1 || strcmp(argv[separator], "--"))
    {
        fprintf(stderr, "usage: disvm (--styx-mount-fd FD | --styx-mount-tcp HOST PORT | --styx-mount-unix SOCKET) [--raw | --launch|--launch-context ENTRY REQUEST TAG] [--at PATH] [--assets DIR_OR_ARCHIVE] [--live-dis-load] [--upload LOCAL.dis NAME.dis] [--document PATH | --new PATH] [--fd3 FD] [--fd N FD]... [(--library-fd|--library-bidir-fd) FD [--library-at PATH]]... -- [VM OPTIONS] BOOTSTRAP.dis\n");
        return 2;
    }
    int fd = tcp ? dvm_terminal_tcp(argv[2], argv[3], 0) :
        local ? dial_unix(argv[2]) : dvm_terminal_connected(argv[2]);
    if (fd < 0)
    {
        if (local)
        {
            fprintf(stderr, "disvm: cannot connect Unix Styx endpoint %s: %s\n", argv[2], strerror(errno));
            return 1;
        }
        if (raw && !tcp)
        {
            fprintf(stderr, "disvm: cannot initialize raw Styx mount\n");
            return 1;
        }
        fprintf(stderr, "%s\n", tcp ? "disvm: cannot connect TCP Styx endpoint" :
            "disvm: expected a delegated connected stream FD >= 3");
        return 2;
    }
    if (!dvm_terminal_distinct_carriers(fd, libraries, library_count))
    {
        close(fd);
        fprintf(stderr, "disvm: mount and library carriers must be distinct connected sockets\n");
        return 2;
    }
    if (raw)
    {
        StyxClient *client = styxclientmountphy(
            phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), 4096, "caller", "", 5000, 8);
        DVM_Provider *mount = client ? styxmountprovider(client, FVM_ACCESS_MASK) : NULL;
        if (!mount)
        {
            fprintf(stderr, "disvm: cannot initialize raw Styx mount\n");
            return 1;
        }
        DVM_Namespace *group = mounted_group();
        int result = run_mounted(argc - separator, argv + separator, mount, path,
            granted ? descriptors : NULL, group, NULL, NULL, 0);
        dvm_namespace_release(group);
        dvm_provider_release(mount);
        return result;
    }
    int breaker = dup(fd);
    if (breaker < 0)
    {
        close(fd);
        fprintf(stderr, "disvm: cannot retain Styx shutdown descriptor\n");
        return 2;
    }
    DVM_Namespace *group = mounted_group();
    if (assets && (!group || !dvm_terminal_mount_assets(group, assets)))
    {
        fprintf(stderr, "disvm: cannot mount application assets\n");
        dvm_namespace_release(group);
        close(breaker);
        close(fd);
        return 1;
    }
    if (!group || !dvm_named_channels_install(group))
    {
        fprintf(stderr, "disvm: cannot publish named channel service\n");
        dvm_namespace_release(group);
        close(breaker);
        close(fd);
        return 1;
    }
    DvmModuleRefs *refs = dvm_terminal_module_refs_install(group);
    DVM_Provider *shared = live_namespace(group);
    DvmExecBroker *execute = shared ? dvm_exec_install(group) : NULL;
    DVM_Provider *exec_service = dvm_exec_service(execute);
    if (!exec_service)
    {
        fprintf(stderr, "disvm: cannot publish live VFS namespace\n");
        dvm_exec_stop(execute);
        dvm_provider_release(shared);
        dvm_namespace_release(group);
        close(breaker);
        close(fd);
        return 1;
    }
    PhyBidir *mux = phybidircreate(phyposixfd(fd, PHY_STREAM | PHY_ORDERED | PHY_RELIABLE), 65536);
    StyxCallerServer *reverse = mux ? styxcallerserver_view_service(phybidirchannel(mux, 1), shared,
        live_remove, group, STYXRPC_NODE_EXEC_SERVICE, STYXRPC_NODE_EXEC_QID, exec_service) : NULL;
    dvm_provider_release(exec_service);
    dvm_provider_release(shared);
    const char *attach = dvm_terminal_module_refs_local(refs, reverse) ? STYXRPC_MODULE_REF_BOTH_ATTACH : "";
    StyxClient *client = reverse ? styxclientmountphy(phybidirchannel(mux, 0), 4096,
        "caller", attach, 5000, 8) : NULL;
    if (client && upload_path && upload_program(client, upload_path, upload_name) != 1)
    {
        fprintf(stderr, "disvm: upload was not confirmed for %s\n", upload_name);
        styxclientfree(client);
        client = NULL;
    }
    dvm_terminal_module_refs_attach(refs, client);
    DVM_Provider *mount = client ? dvm_terminal_mount_peer(reverse, client, entry, request, tag, scoped) : NULL;
    int result = 1;
    LibrarySession dependencies[LIBRARY_MOUNT_LIMIT] = {0};
    size_t opened = 0;
    if (mount && dvm_terminal_mount_libraries(group, libraries, library_count, dependencies, &opened) &&
        (!live_load || dvm_live_modules_start(group, client, mount)))
    {
        dvm_migration_mount_begin(client, path);
        result = run_mounted(argc - separator, argv + separator, mount, path,
            granted ? descriptors : NULL, group, client, document, fresh);
    }
    else
    {
        fprintf(stderr, "disvm: cannot initialize bidirectional Styx mount\n");
    }
    dvm_live_modules_stop();
    dvm_exec_stop(execute);
    shutdown(breaker, SHUT_RDWR);
    close(breaker);
    dvm_migration_mount_end();
    styxcallerjoin(reverse);
    dvm_live_modules_finish();
    dvm_namespace_release(group);
    dvm_provider_release(mount);
    phybidirfree(mux);
    dvm_terminal_close_libraries(dependencies, opened);
    return result;
}
