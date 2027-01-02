/* Copyright (c) 2026 bhgv
 * EN: Route stable control nodes and generation-scoped module fids on one server.
 * RU: Маршрутизация постоянных узлов управления и fid образа по поколениям на одном сервере.
 */
#include "module_slot_internal.h"
#include "control_internal.h"
#include "nodes_internal.h"
#include <stdlib.h>

#define IMAGE_SHIFT 32U /* High Qid bits identify the image generation. */

struct SlotFile
{
    StyxRpcFile file;          /* Owned nested fid state; cleared on image retirement. */
    uint64_t id;              /* Exact opened identity for selective callback withdrawal. */
    SlotFile *next;            /* Next live image open; NULL for a control or retired file. */
    SlotFile **previous;      /* Owning link, or NULL for a control or retired file. */
};

/* EN/RU: See module_slot.h. / См. module_slot.h. */
StyxRpcModuleSlot *styxrpc_module_slot_create(StyxRpcControl *control)
{
    StyxRpcModuleSlot *slot = control ? calloc(1, sizeof(*slot)) : NULL;
    if (slot && pthread_mutex_init(&slot->names, NULL))
    {
        free(slot);
        return NULL;
    }
    if (slot)
    {
        slot->control = control;
        slot->next_node = STYXRPC_NODE_ID_FIRST;
    }
    return slot;
}


/* EN/RU: See module_slot.h. / См. module_slot.h. */
int styxrpc_module_slot_programs(StyxRpcModuleSlot *slot, StyxRpcPrograms *programs)
{
    if (!slot || slot->programs || !programs || !programs->nodes || programs->used < 2)
    {
        return 0;
    }
    slot->programs = programs;
    return 1;
}


/* EN: Resolve a child of the registry and copy its entry with the wire ID.
 * RU: Найти потомка реестра и скопировать запись с сетевым ID. */
static const StyxRpcEntry *program_entry(StyxRpcModuleSlot *slot, uint64_t directory, size_t index)
{
    if (!slot->programs)
    {
        return NULL;
    }
    const StyxRpcEntry *entry = styxrpc_program_tree.files.enumerate(slot->programs,
        directory & ~STYXRPC_SLOT_PROGRAM_ID, index);
    if (!entry)
    {
        return NULL;
    }
    slot->entry = *entry;
    slot->entry.id |= STYXRPC_SLOT_PROGRAM_ID;
    return &slot->entry;
}


/* EN: Resolve registry node and parent, keeping the shared root at zero.
 * RU: Найти узел реестра и родителя, оставив общий корень с ID ноль. */
static int program_stat(StyxRpcModuleSlot *slot, uint64_t id, StyxRpcNode *node)
{
    if (!slot->programs || !styxrpc_program_tree.stat(slot->programs, id & ~STYXRPC_SLOT_PROGRAM_ID, node))
    {
        return 0;
    }
    node->entry.id = id;
    if (node->parent)
    {
        node->parent |= STYXRPC_SLOT_PROGRAM_ID;
    }
    return 1;
}


/* EN: Detach one tracked open while preserving every neighboring list link.
 * RU: Отсоединить одно учтённое открытие, сохранив ссылки соседних записей. */
static void unlink_file(SlotFile *file)
{
    if (file->previous)
    {
        *file->previous = file->next;
        if (file->next)
        {
            file->next->previous = file->previous;
        }
        file->previous = NULL;
        file->next = NULL;
    }
}


/* EN: Close all nested resources or only the target ID. Outer fids stay inert.
 * RU: Закрыть все вложенные ресурсы или только целевой ID. Внешние fid неактивны. */
static void retire_files(SlotFile *head, uint64_t id)
{
    for (SlotFile *file = head; file;)
    {
        SlotFile *next = file->next;
        if (!id || file->id == id)
        {
            unlink_file(file);
            styxrpc_file_close(&file->file);
        }
        file = next;
    }
}


/* EN/RU: See module_slot.h. / См. module_slot.h. */
StyxRpcStatus styxrpc_module_slot_set(StyxRpcModuleSlot *slot, StyxRpcModule *module)
{
    if (!slot || slot->retiring || (module && slot->generation >= UINT32_MAX - 1))
    {
        return STYXRPC_INVALID;
    }
    if (module == slot->module)
    {
        return STYXRPC_OK;
    }
    retire_files(slot->opened, 0);
    ++slot->generation;
    ++slot->revision;
    slot->module = module;
    return STYXRPC_OK;
}


/* EN/RU: See module_slot.h. / См. module_slot.h. */
void styxrpc_module_slot_destroy(StyxRpcModuleSlot *slot)
{
    if (slot && !slot->retiring && !styxrpc_nodes_busy(slot->nodes))
    {
        styxrpc_module_slot_clear_nodes(slot);
        styxrpc_slot_claims_clear(slot);
        pthread_mutex_destroy(&slot->names);
        free(slot);
    }
}


/* EN: Publish through the slot and update only the affected directories.
 * RU: Опубликовать через слот и обновить только затронутые каталоги. */
static StyxRpcStatus register_node(StyxRpcModuleSlot *slot, const char *path,
    unsigned mode, const NodeRegistration *config)
{
    if (!slot || slot->retiring)
    {
        return STYXRPC_INVALID;
    }
    pthread_mutex_lock(&slot->names);
    StyxRpcStatus status = styxrpc_slot_claim_conflict(slot, path) ? STYXRPC_INVALID :
        styxrpc_nodes_insert(&slot->nodes, &slot->next_node, &slot->revision, path, mode, config);
    pthread_mutex_unlock(&slot->names);
    return status;
}


/* EN/RU: See nodes.h. / См. nodes.h. */
StyxRpcStatus styxrpc_module_slot_new_node(StyxRpcModuleSlot *slot, const char *path,
    unsigned mode, const StyxRpcNodeCallbacks *callbacks)
{
    if (!callbacks)
    {
        return STYXRPC_INVALID;
    }
    const NodeRegistration config = {.stream = callbacks->transfer,
        .release = callbacks->release, .context = callbacks->context};
    return register_node(slot, path, mode, &config);
}


/* EN/RU: See nodes.h. / См. nodes.h. */
StyxRpcStatus styxrpc_module_slot_new_node_at(StyxRpcModuleSlot *slot, const char *path,
    unsigned mode, uint64_t length, const StyxRpcPositionedNodeCallbacks *callbacks)
{
    if (!callbacks)
    {
        return STYXRPC_INVALID;
    }
    const NodeRegistration config = {.positioned = callbacks->transfer,
        .release = callbacks->release, .context = callbacks->context, .length = length};
    return register_node(slot, path, mode, &config);
}


/* EN/RU: See nodes.h. / См. nodes.h. */
StyxRpcStatus styxrpc_module_slot_remove_node(StyxRpcModuleSlot *slot, const char *path)
{
    uint64_t id = slot && !slot->retiring ? styxrpc_nodes_removable(slot->nodes, path) : 0;
    if (!id)
    {
        return STYXRPC_INVALID;
    }
    retire_files(slot->node_files, id);
    slot->retiring = 1;
    NodeRegistration retired = {0};
    pthread_mutex_lock(&slot->names);
    styxrpc_nodes_remove(slot->nodes, id, &slot->revision, &retired);
    pthread_mutex_unlock(&slot->names);
    if (retired.release)
    {
        retired.release(retired.context);
    }
    slot->retiring = 0;
    return STYXRPC_OK;
}


/* EN/RU: See nodes.h. / См. nodes.h. */
void styxrpc_module_slot_clear_nodes(StyxRpcModuleSlot *slot)
{
    if (slot && slot->nodes && !slot->retiring && !styxrpc_nodes_busy(slot->nodes))
    {
        StyxRpcNodes *nodes = slot->nodes;
        slot->retiring = 1;
        retire_files(slot->node_files, 0);
        pthread_mutex_lock(&slot->names);
        slot->nodes = NULL;
        if (styxrpc_nodes_tree.files.enumerate(nodes, 0, 0))
        {
            ++slot->revision;
        }
        pthread_mutex_unlock(&slot->names);
        styxrpc_nodes_dispose(nodes);
        slot->retiring = 0;
    }
}


/* EN: Build the full identity for a node in the live image.
 * RU: Собрать полный идентификатор узла действующего образа. */
static uint64_t image_id(const StyxRpcModuleSlot *slot, uint64_t local)
{
    return ((uint64_t)slot->generation << IMAGE_SHIFT) | local;
}


/* EN: Enumerate stable controls followed by the image's mounted directory, if any.
 * RU: Перечислить управление, затем mounted действующего образа при его наличии. */
static const StyxRpcEntry *enumerate(void *context, uint64_t directory, size_t index)
{
    StyxRpcModuleSlot *slot = context;
    uint64_t generation = directory >> IMAGE_SHIFT;
    if (styxrpc_slot_program_id(directory))
    {
        return program_entry(slot, directory, index);
    }
    if (!generation)
    {
        if (directory >= STYXRPC_NODE_ID_FIRST)
        {
            return styxrpc_nodes_tree.files.enumerate(slot->nodes, directory, index);
        }
        const StyxRpcEntry *entry = styxrpc_control_tree.files.enumerate(slot->control, directory, index);
        if (entry || directory)
        {
            return entry;
        }
        index -= styxrpc_control_file_count(slot->control);
        if (slot->module && !index)
        {
            entry = styxrpc_module_tree.files.enumerate(slot->module, 0, 0);
            if (entry)
            {
                slot->entry = *entry;
                slot->entry.id = image_id(slot, entry->id);
                return &slot->entry;
            }
        }
        return styxrpc_nodes_tree.files.enumerate(slot->nodes, 0, index - (slot->module != NULL));
    }
    if (!slot->module || (generation && generation != slot->generation))
    {
        return NULL;
    }
    const StyxRpcEntry *entry = styxrpc_module_tree.files.enumerate(slot->module, (uint32_t)directory, index);
    if (!entry)
    {
        return NULL;
    }
    slot->entry = *entry;
    slot->entry.id = image_id(slot, entry->id);
    return &slot->entry;
}


/* EN: Resolve an exact Qid and remap its parent, preserving the stable root.
 * RU: Разрешить точный Qid и родителя с сохранением постоянного корня. */
static int describe(void *context, uint64_t id, StyxRpcNode *node)
{
    StyxRpcModuleSlot *slot = context;
    uint64_t generation = id >> IMAGE_SHIFT;
    if (styxrpc_slot_program_id(id))
    {
        return program_stat(slot, id, node);
    }
    if (!generation)
    {
        if (id == STYXRPC_NODE_EXEC_QID)
        {
            *node = (StyxRpcNode){.entry = {id, STYXRPC_NODE_EXEC_SERVICE, 0666, 0}};
            return 1;
        }
        if (id >= STYXRPC_NODE_ID_FIRST)
        {
            return styxrpc_nodes_tree.stat(slot->nodes, id, node);
        }
        if (!styxrpc_control_tree.stat(slot->control, id, node))
        {
            return 0;
        }
        if (!id)
        {
            node->revision = slot->revision;
        }
        return 1;
    }
    if (!slot->module || generation != slot->generation || !(uint32_t)id ||
        !styxrpc_module_tree.stat(slot->module, (uint32_t)id, node))
    {
        return 0;
    }
    node->entry.id = id;
    if (node->parent)
    {
        node->parent = image_id(slot, node->parent);
    }
    return 1;
}


/* EN: Open exactly the requested generation and link image fids for immediate retirement.
 * RU: Открыть запрошенное поколение и учесть fid образа для немедленного отзыва. */
static int open_file(void *context, uint64_t id, unsigned access, void **cookie)
{
    StyxRpcModuleSlot *slot = context;
    uint64_t generation = id >> IMAGE_SHIFT;
    int process = styxrpc_slot_program_id(id);
    if ((process && !slot->programs) ||
        (!process && generation && (!slot->module || generation != slot->generation)))
    {
        return 0;
    }
    SlotFile *opened = calloc(1, sizeof(*opened));
    if (!opened)
    {
        return 0;
    }
    int execute = id == STYXRPC_NODE_EXEC_QID;
    int callback = !generation && (execute || id >= STYXRPC_NODE_ID_FIRST);
    const StyxRpcVfs *files = process ? &styxrpc_program_tree.files : execute ? &styxrpc_node_exec_files :
        callback ? &styxrpc_nodes_tree.files : generation ? &styxrpc_module_tree.files : &styxrpc_control_tree.files;
    void *data = process ? (void *)slot->programs :
        callback ? (void *)slot->nodes : generation ? (void *)slot->module : slot->control;
    uint64_t inner = process ? id & ~STYXRPC_SLOT_PROGRAM_ID : (uint32_t)id;
    if (styxrpc_file_open(&opened->file, files, data, inner, access) != STYXRPC_OK)
    {
        free(opened);
        return 0;
    }
    if (!process && (generation || callback))
    {
        SlotFile **head = callback ? &slot->node_files : &slot->opened;
        opened->id = id;
        opened->next = *head;
        opened->previous = head;
        if (opened->next)
        {
            opened->next->previous = &opened->next;
        }
        *head = opened;
    }
    *cookie = opened;
    return 1;
}


/* EN: Borrow only a live nested control cookie, not an image or callback.
 * RU: Заимствовать только живой вложенный fid управления, не образ или колбэк. */
void *styxrpc_slot_control_cookie(void *cookie)
{
    SlotFile *opened = cookie;
    return opened && opened->file.ops == &styxrpc_control_tree.files ? opened->file.cookie : NULL;
}


/* EN: Read the original open or refuse a retired image fid.
 * RU: Читать исходный файл либо отклонить отозванный fid образа. */
static int read_file(void *cookie, uint64_t offset, void *bytes, size_t capacity, size_t *used)
{
    SlotFile *opened = cookie;
    return styxrpc_file_read(&opened->file, offset, bytes, capacity, used) == STYXRPC_OK;
}


/* EN: Write the original open or refuse a retired image fid.
 * RU: Писать в исходный файл либо отклонить отозванный fid образа. */
static int write_file(void *cookie, uint64_t offset, const void *bytes, size_t count, size_t *used)
{
    SlotFile *opened = cookie;
    return styxrpc_file_write(&opened->file, offset, bytes, count, used) == STYXRPC_OK;
}


/* EN: Unlink and consume an outer fid, including already retired image fids.
 * RU: Исключить и освободить внешний fid, включая отозванный fid образа. */
static void close_file(void *cookie)
{
    SlotFile *opened = cookie;
    unlink_file(opened);
    styxrpc_file_close(&opened->file);
    free(opened);
}

const StyxRpcTree styxrpc_module_slot_tree = {{enumerate, open_file, read_file, write_file, close_file}, describe};
