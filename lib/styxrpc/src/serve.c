/* Copyright (c) 2026 bhgv
 * EN: Dynamic name resolution and directory/file dispatch over original Styx.
 * RU: Динамический поиск имён и обслуживание каталогов и файлов через Styx.
 */
#include <lib9.h>
#include <styx.h>
#include <styxserver.h>
#include "server.h"
#include "serve_wire.h"
#include "control_internal.h"
#include "message_internal.h"
#include "module_slot_internal.h"
#include "styxrpc/channel_ref.h"
#include "call_record.h"
#include "nodes_internal.h"
#include "variable_ref_internal.h"
#include "styxrpc/diagnostics.h"
#include "styxrpc/exchange.h"
#include "styxrpc/program.h"
#include "styxrpc/vfs_client.h"
#include "styxrpc/exchange_qid.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

typedef struct ChannelRefGrant ChannelRefGrant; /* Owned native live field services. */

typedef struct MessageRoot
{
    MessageService *service;                /* Owned registration while published. */
    char name[STYXRPC_TREE_NAME + 1];       /* Exact name under the connection root. */
    uint64_t claim;                        /* Optional reservation in an active module slot. */
    uint32_t generation;                   /* Increased before each reuse of the wire Qid. */
} MessageRoot;


struct StyxRpcServer
{
    Styxserver wire;                /* Native single-owner transport dispatcher. */
    const StyxRpcTree *tree;        /* Borrowed callback table. */
    void *context;                  /* Borrowed application state. */
    const StyxRpcMutations *mutations; /* Optional borrowed mutation table. */
    StyxRpcAttachNotice attach;      /* Optional owner callback for attachment metadata. */
    void *attach_state;             /* Borrowed by attach until cleared. */
    char name[STYXRPC_TREE_NAME + 1]; /* Own stat name through its response encoding. */
    MessageRoot messages[STYXRPC_MESSAGE_ROOTS_MAX]; /* Live exchange roots and retired generations. */
    StyxRpcDeferFile defer_file;    /* Optional native transfer selector. */
    StyxPhyWake *io_wake;            /* Owned wake capability through all worker joins. */
    struct TreeIo *pending_io;      /* Owner list of deferred byte operations. */
    size_t io_count;                 /* Bounded number of active and retiring callbacks. */
    int started;                    /* Legacy message enable is only allowed before dispatch. */
    int diagnostics_enabled;        /* Set at bootstrap by the server owner. */
    StyxRpcServerDiagnostics diagnostics; /* Owner-only accumulated native timings. */
    int program_only;                /* Restrict routes during a synchronous reverse wait. */
    int owner_wait;                  /* Include staged callback files in that restricted turn. */
    unsigned owner_depth;            /* Active owner-file callbacks on this native thread. */
    struct TreeFid *deferred;        /* Unrelated clunks whose callbacks must wait for ordinary dispatch. */
    int control_only;               /* Serve debugger files while a host activation is stopped. */
    StyxRpcPrograms *programs;       /* Exclusive borrowed registry for a program server. */
    ChannelRefGrant *channel_refs; /* Owned grants in the program tree. */
    pthread_mutex_t program_lock;   /* Serializes requests and changes to that registry. */
};

/* EN: Fid-owned file cookie or directory cursor, held through any deferred transfer.
 * RU: Состояние файла или курсор каталога, удерживаемые до завершения передачи. */
typedef struct TreeFid
{
    struct TreeFid *next; /* Deferred clunk linkage, used at most once. */
    int program;      /* Open belongs to the native reverse program tree. */
    int owner_file;   /* Callback file whose byte operations run outside styxprocess. */
    StyxRpcFile file; /* Owned state of an opened byte file, empty on directories. */
    struct TreeIo *io; /* Current deferred operation, including worker retirement. */
    unsigned deferred_access; /* Read and write modes explicitly chosen by the provider. */
    int retired;      /* Clunk arrived while a worker still owns the cookie. */
    uint64_t offset;  /* Expected next directory byte position. */
    size_t index;     /* Next directory entry index. */
    uint32_t revision; /* Revision captured when at offset zero. */
} TreeFid;

static __thread StyxRpcServer *active; /* Current host dispatcher on this native thread. */


/* EN/RU: See serve_wire.h. / См. serve_wire.h. */
Styxserver *styxrpc_server_wire(StyxRpcServer *server)
{
    return server ? &server->wire : NULL;
}


#include "serve_program_wait.inc"


/* EN: Test whether an ordinary tree permits owner-installed file policies.
 * RU: Проверить, допускает ли обычное дерево настройки файлов владельцем. */
static int ordinary_tree(const StyxRpcServer *server)
{
    return server->tree != &styxrpc_control_tree && server->tree != &styxrpc_module_slot_tree &&
        server->tree != &styxrpc_program_tree;
}


#include "serve_deferred_io.inc"


/* EN: Map id to an exchange slot, or return an out-of-range index.
 * RU: Найти индекс корня обмена по id либо вернуть индекс вне диапазона. */
static uint64_t message_slot(uint64_t id)
{
    return STYXRPC_MESSAGE_NODE - id;
}


/* EN: Obtain current metadata for an exact ID, within the exported contract.
 * RU: Получить текущие метаданные точного ID в рамках контракта экспорта. */
static int lookup(StyxRpcServer *server, uint64_t id, StyxRpcNode *node)
{
    uint64_t slot = message_slot(id);
    if (slot < STYXRPC_MESSAGE_ROOTS_MAX)
    {
        MessageRoot *root = &server->messages[slot];
        if (!root->service)
        {
            return 0;
        }
        *node = (StyxRpcNode){.entry = {id, root->name, 0666, 0}, .revision = root->generation};
        return 1;
    }
    return server->tree->stat(server->context, id, node) == 1 &&
        node->entry.id == id && node->entry.name && strlen(node->entry.name) <= STYXRPC_TREE_NAME &&
        !(node->entry.mode & ~0777U) &&
        (id ? *node->entry.name && !strchr(node->entry.name, '/') &&
            strcmp(node->entry.name, ".") && strcmp(node->entry.name, "..") && node->parent != id :
            node->entry.directory && !node->parent);
}


/* EN: Convert a stable node to a wire identity and copy the declared access mode.
 * RU: Преобразовать устойчивый узел в сетевой идентификатор с его режимом доступа. */
static Qid identity(const StyxRpcNode *node)
{
    return (Qid){.path = node->entry.id, .vers = node->revision,
        .type = node->entry.directory ? QTDIR : 0};
}


/* EN: Populate Dir now with an owned name, valid until the next encoding.
 * RU: Заполнить Dir своим именем, действительным до следующего кодирования. */
static void describe(StyxRpcServer *server, const StyxRpcNode *node, Dir *out)
{
    strcpy(server->name, node->entry.name);
    *out = (Dir){.qid = identity(node), .name = server->name,
        .uid = "rpc", .gid = "rpc", .muid = "rpc",
        .mode = node->entry.mode | (node->entry.directory ? DMDIR : 0),
        .length = node->entry.directory ? 0 : node->length};
}


/* EN: Resolve an immediate component of one traversable directory.
 * RU: Разрешить один компонент имени в каталоге с правом прохода. */
static char *walk_node(Qid *qid, char *name)
{
    StyxRpcNode parent, child;
    if (active->program_only && qid->path && !wait_route(active, qid->path))
    {
        return Eperm;
    }
    if (!lookup(active, qid->path, &parent) || !parent.entry.directory)
    {
        return Enonexist;
    }
    if (!(parent.entry.mode & 1))
    {
        return Eperm;
    }
    if (!strcmp(name, ".."))
    {
        if (!lookup(active, parent.parent, &child) || !child.entry.directory)
        {
            return Enonexist;
        }
        *qid = identity(&child);
        return nil;
    }
    if (!qid->path)
    {
        uint64_t service = !strcmp(name, ".prog") ? STYXRPC_SLOT_PROGRAM_ROOT :
            !strcmp(name, STYXRPC_NODE_EXEC_SERVICE) ? STYXRPC_NODE_EXEC_QID : 0;
        if (active->tree == &styxrpc_module_slot_tree && service && lookup(active, service, &child) &&
            wait_route(active, child.entry.id))
        {
            *qid = identity(&child);
            return nil;
        }
        for (size_t slot = 0; slot < STYXRPC_MESSAGE_ROOTS_MAX; ++slot)
        {
            const MessageRoot *root = &active->messages[slot];
            if (!active->program_only && root->service && !strcmp(name, root->name))
            {
                *qid = (Qid){.path = STYXRPC_MESSAGE_NODE - slot, .vers = root->generation};
                return nil;
            }
        }
    }
    for (size_t index = 0; index < STYXRPC_TREE_CHILDREN; ++index)
    {
        StyxRpcEntry entry;
        StyxRpcStatus status = styxrpc_dir_entry(&active->tree->files, active->context, qid->path, index, &entry);
        if (status != STYXRPC_OK)
        {
            return status == STYXRPC_MORE ? Enonexist : Ebadarg;
        }
        if (!strcmp(name, entry.name))
        {
            if (!entry.id || !lookup(active, entry.id, &child) ||
                child.parent != qid->path || strcmp(child.entry.name, name))
            {
                return Enonexist;
            }
            if (!wait_route(active, child.entry.id))
            {
                return Eperm;
            }
            *qid = identity(&child);
            return nil;
        }
    }
    return Enonexist;
}


/* EN: Release only the cookie owned by this exact fid.
 * RU: Освободить состояние, принадлежащее только этому fid. */
static void release_fid(void *state)
{
    TreeFid *fid = state;
    if (fid->io)
    {
        fid->retired = 1;
    }
    else if (active->program_only && !fid->program)
    {
        fid->next = active->deferred;
        active->deferred = fid;
    }
    else
    {
        close_tree_fid(fid);
    }
}


/* EN: Admit only known debugger files and their root during a stopped turn.
 * RU: Допускать только файлы отладчика и их корень на остановке. */
static int debugger_file(uint64_t id)
{
    return id == CONTROL_STATE || id == CONTROL_SOURCES || id == CONTROL_MOVIE;
}


/* EN: Enforce peer mode and attach a fresh file cookie or directory cursor.
 * RU: Проверить права клиента и закрепить новое состояние файла или каталог. */
static char *open_node(Qid *qid, int mode)
{
    StyxRpcNode node;
    if ((active->control_only && !debugger_file(qid->path) && (qid->path != CONTROL_ROOT || mode != OREAD)) ||
        (active->program_only && (!qid->path || !wait_route(active, qid->path))))
    {
        return Eperm;
    }
    uint64_t slot = message_slot(qid->path);
    int messages = slot < STYXRPC_MESSAGE_ROOTS_MAX;
    if (!lookup(active, qid->path, &node) || (messages && qid->vers != node.revision))
    {
        return Enonexist;
    }
    unsigned access = mode == OREAD ? STYXRPC_READ : mode == OWRITE ? STYXRPC_WRITE :
        mode == ORDWR ? STYXRPC_READ | STYXRPC_WRITE : 0;
    unsigned required = ((access & STYXRPC_READ) ? 4U : 0U) | ((access & STYXRPC_WRITE) ? 2U : 0U);
    if (!access || (node.entry.mode & required) != required ||
        (node.entry.directory && access != STYXRPC_READ))
    {
        return Eperm;
    }
    TreeFid *fid = calloc(1, sizeof(*fid));
    if (!fid)
    {
        return Enomem;
    }
    fid->program = styxrpc_slot_program_id(qid->path);
    fid->owner_file = !node.entry.directory && callback_route(active, qid->path);
    const StyxRpcVfs *files = messages ? &styxrpc_message_files : &active->tree->files;
    void *context = messages ? active->messages[slot].service : active->context;
    if ((!node.entry.directory && styxrpc_file_open(&fid->file, files, context,
        qid->path, access) != STYXRPC_OK) || styxsetauxowned(&active->wire, fid, release_fid) < 0)
    {
        release_fid(fid);
        return Eperm;
    }
    select_deferred(active, fid, qid->path);
    *qid = identity(&node);
    return nil;
}


#include "serve_mutations.inc"
#include "serve_listing.inc"


#include "serve_transfer.inc"


/* EN: Resolve stat by ID, independent of the lookup path.
 * RU: Выдать stat по ID независимо от пути обхода. */
static char *stat_node(Qid qid, Dir *dir)
{
    StyxRpcNode node;
    if (!wait_route(active, qid.path))
    {
        return Eperm;
    }
    if (!lookup(active, qid.path, &node) || (STYXRPC_EXCHANGE_QID(qid.path) && qid.vers != node.revision))
    {
        return Enonexist;
    }
    describe(active, &node, dir);
    return nil;
}


#include "serve_attach.inc"


/* EN/RU: See serve.h. / См. serve.h. */
StyxRpcServer *styxrpc_server_create(RemotePhy *phy, const StyxRpcTree *tree, void *context)
{
    static Styxops ops = {.walk = walk_node, .open = open_node, .read = read_node,
        .write = write_node, .stat = stat_node, .attach = attach_peer,
        .create = create_node, .remove = remove_node};
    if (!phy || !tree || !tree->stat || !tree->files.enumerate)
    {
        phyfree(phy);
        return NULL;
    }
    StyxRpcServer *server = calloc(1, sizeof(*server));
    if (!server)
    {
        phyfree(phy);
        return NULL;
    }
    server->tree = tree;
    server->context = context;
    StyxRpcNode root;
    if (!lookup(server, 0, &root))
    {
        phyfree(phy);
        free(server);
        return NULL;
    }
    if (styxphyinit(&server->wire, &ops, phy, root.entry.mode, 0, 8))
    {
        free(server);
        return NULL;
    }
    StyxRpcPrograms *programs = tree == &styxrpc_program_tree ? context :
        tree == &styxrpc_module_slot_tree ? ((StyxRpcModuleSlot *)context)->programs : NULL;
    if (programs && pthread_mutex_init(&server->program_lock, NULL))
    {
        styxrpc_server_destroy(server);
        return NULL;
    }
    server->programs = programs;
    return server;
}


/* EN/RU: See program.h. / См. program.h. */
StyxRpcServer *styxrpc_program_server_create(RemotePhy *phy, StyxRpcPrograms *programs)
{
    if (!programs || !programs->nodes || programs->used < 2)
    {
        phyfree(phy);
        return NULL;
    }
    return styxrpc_server_create(phy, &styxrpc_program_tree, programs);
}


#include "serve_channel_refs.inc"
#include "serve_grants.inc"


#include "serve_messages.inc"
#include "diagnostic_timing.inc"
#include "serve_diagnostics.inc"


/* EN/RU: See serve.h. / См. serve.h. */
int styxrpc_server_step_for(StyxRpcServer *server, int timeout_ms)
{
    if (!server || active == server || timeout_ms < -1)
    {
        return 0;
    }
    server->started = 1;
    StyxRpcServer *previous = active;
    active = server;
    if (!server->program_only)
    {
        drain_clunks(server);
        for (size_t i = 0; i < STYXRPC_MESSAGE_ROOTS_MAX; ++i)
        {
            styxrpc_message_resume(server->messages[i].service);
        }
    }
    if (owner_ready(server))
    {
        timeout_ms = 0;
    }
    StyxRpcServerDiagnostics *profile = server->diagnostics_enabled ? &server->diagnostics : NULL;
    uint64_t started = profile ? diagnostic_now() : 0;
    int ready = !styxphywait(&server->wire, timeout_ms);
    if (profile)
    {
        diagnostic_add(&profile->turns, 1);
        diagnostic_finish(&profile->waiting, started);
    }
    if (ready)
    {
        if (server->programs)
        {
            pthread_mutex_lock(&server->program_lock);
        }
        started = profile ? diagnostic_now() : 0;
        ready = !styxprocess(&server->wire);
        if (profile)
        {
            diagnostic_finish(&profile->dispatch, started);
        }
        if (server->programs)
        {
            pthread_mutex_unlock(&server->program_lock);
        }
    }
    active = previous;
    if (ready)
    {
        started = profile ? diagnostic_now() : 0;
        run_owner_io(server);
        active = server;
        finish_io(server, 0);
        active = previous;
        if (styxphypending(&server->wire))
        {
            styxphyflush(&server->wire, 0);
        }
        if (profile)
        {
            diagnostic_finish(&profile->owner_io, started);
        }
    }
    return ready;
}


/* EN/RU: See serve.h. / См. serve.h. */
int styxrpc_server_step(StyxRpcServer *server)
{
    return styxrpc_server_step_for(server, -1);
}

#include "serve_control.inc"
/* EN/RU: See serve.h. / См. serve.h. */
void styxrpc_server_destroy(StyxRpcServer *server)
{
    if (server)
    {
        StyxRpcServer *previous = active;
        active = server;
        styxend(&server->wire);
        finish_io(server, 1);
        styxphywakefree(server->io_wake);
        drain_clunks(server);
        active = previous;
        if (server->programs)
        {
            while (server->channel_refs)
            {
                uint32_t pid = server->channel_refs->pid;
                styxrpc_program_unibus_revoke(server->programs, pid);
                retire_channel_ref(server, pid);
            }
            pthread_mutex_destroy(&server->program_lock);
        }
        for (size_t i = 0; i < STYXRPC_MESSAGE_ROOTS_MAX; ++i)
        {
            retire_root(server, &server->messages[i]);
        }
        free(server);
    }
}
