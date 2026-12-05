/* Copyright (c) 2026 bhgv
 * EN: Translate ordinary file offsets to the selected player's private message fid.
 * RU: Передать обычные файловые смещения в закрытый fid сообщений выбранного плеера.
 */
#include "flashvm_port_file.h"
#include "client.h"
#include "styxrpc/exchange_qid.h"
#include <stdlib.h>
#include <string.h>


/* EN/RU: Immutable player node and its exclusive terminal claim. / Узел плеера и захват терминала. */
typedef struct FlashvmPortNode
{
    StyxClient *client; /* Owned player session, shared across opens. */
    const char *name; /* Borrowed constant port name on that session. */
    int exclusive; /* The presentation terminal admits one consumer. */
    int busy; /* Atomic exclusive claim, released after clunk. */
} FlashvmPortNode;


/* EN/RU: One ordinary VFS open on one exact message fid. / Открытый VFS-файл на одном fid сообщений. */
typedef struct FlashvmPortOpen
{
    FlashvmPortNode *node; /* Borrowed through the provider handle's reference. */
    StyxFid *fid; /* Owned opened message fid. */
    unsigned long long offset; /* Byte offset selected by the enclosing Styx dispatcher. */
} FlashvmPortOpen;


/* EN: Walk and stat the exact declared exchange. Return an owned unopened fid on success.
 * RU: Пройти и проверить точный порт. При успехе вернуть собственный ещё не открытый fid. */
static StyxFid *port_fid(FlashvmPortNode *node)
{
    StyxFid *fid = styxclientwalk(node->client, node->name);
    StyxMeta info;
    if (!fid || !styxclientstat(fid, &info) || info.directory || !STYXRPC_EXCHANGE_QID(info.identity))
    {
        styxclientclunk(fid);
        return NULL;
    }
    return fid;
}


/* EN: Describe the reserved dot file in the bridge's own VFS without opening the player port.
 * RU: Описать файл «.» в VFS моста без открытия порта плеера. */
static FVM_Result port_info(void *state, const char *path, FVM_FileInfo *info)
{
    FlashvmPortNode *node = state;
    if (strcmp(path, ".") || !styxclientalive(node->client))
    {
        return FVM_NOT_FOUND;
    }
    memset(info, 0, sizeof(*info));
    strcpy(info->name, node->name);
    info->mode = 0666;
    return FVM_OK;
}


/* EN: Stat the borrowed opened port through its retained device node.
 * RU: Описать открытый порт через удержанный узел устройства. */
static FVM_Result port_cursor_info(void *state, FVM_FileInfo *info)
{
    FlashvmPortOpen *opened = state;
    return port_info(opened->node, ".", info);
}


/* EN: Transfer one complete or partial prefix at the confirmed offset of the borrowed open.
 * RU: Передать полный или частичный префикс с подтверждённого смещения открытого файла. */
static void port_transfer(FlashvmPortOpen *opened, void *bytes, size_t count, int writing, DVM_IoResult *out)
{
    StyxTransfer result;
    if (writing)
    {
        styxclientwrite(opened->fid, opened->offset, bytes, count, &result);
    }
    else
    {
        styxclientread(opened->fid, opened->offset, bytes, count, &result);
    }
    *out = (DVM_IoResult){.status = result.success ? FVM_OK : FVM_ERROR,
        .count = result.count, .flags = (result.confirmed ? DVM_IO_PREFIX : 0) |
            (result.uncertain ? DVM_IO_UNCERTAIN : 0), .stop = result.stop};
    opened->offset += result.count;
}


/* EN: Read copied player messages through the borrowed file cursor. / RU: Прочитать сообщения плеера из файла. */
static void port_read(void *state, void *bytes, size_t count, DVM_IoResult *out)
{
    port_transfer(state, bytes, count, 0, out);
}


/* EN: Write copied messages through the borrowed file cursor. / RU: Записать сообщения плееру в файл. */
static void port_write(void *state, const void *bytes, size_t count, DVM_IoResult *out)
{
    port_transfer(state, (void *)bytes, count, 1, out);
}


/* EN: Accept only ordinary absolute byte offsets. The bridge performs nonblocking player reads.
 * RU: Принять обычное абсолютное смещение. Мост использует неблокирующие чтения плеера. */
static FVM_Result port_seek(void *state, long offset, int origin, long *position)
{
    if (origin != FVM_FILE_SEEK_START || offset < 0 || (unsigned long long)offset >= (1ULL << 62))
    {
        return FVM_INVALID_ARGUMENT;
    }
    ((FlashvmPortOpen *)state)->offset = (unsigned long long)offset;
    *position = offset;
    return FVM_OK;
}


/* EN: Clunk this consumer's fid before making the terminal available again.
 * RU: Закрыть fid потребителя, затем вновь разрешить захват терминала. */
static void port_close(void *state)
{
    FlashvmPortOpen *opened = state;
    styxclientclunk(opened->fid);
    if (opened->node->exclusive)
    {
        __atomic_store_n(&opened->node->busy, 0, __ATOMIC_RELEASE);
    }
    free(opened);
}


/* EN: Open the exact exchange in ordinary read/write mode. An active terminal retains its claim.
 * RU: Открыть точный порт на чтение и запись. Активный терминал удерживает свой захват. */
static FVM_Result port_open(void *state, const char *path, const char *mode, DVM_VfsHandle *handle)
{
    FlashvmPortNode *node = state;
    static const DVM_VfsOps operations = {.info = port_cursor_info, .seek = port_seek, .close = port_close,
        .read_chunk = port_read, .write_chunk = port_write};
    if (strcmp(path, ".") || strcmp(mode, "rw"))
    {
        return FVM_UNSUPPORTED;
    }
    FlashvmPortOpen *opened = calloc(1, sizeof(*opened));
    if (!opened)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (node->exclusive && __atomic_exchange_n(&node->busy, 1, __ATOMIC_ACQ_REL))
    {
        free(opened);
        return FVM_ERROR;
    }
    opened->node = node;
    opened->fid = port_fid(node);
    if (!opened->fid || !styxclientopen(opened->fid, 2))
    {
        port_close(opened);
        return FVM_ERROR;
    }
    *handle = (DVM_VfsHandle){.ops = &operations, .state = opened, .native_flags = DVM_VFS_CANCEL_CLOSE};
    return FVM_OK;
}


/* EN: Release the connected client only when the exported node and its cursors have retired.
 * RU: Снять ссылку клиента после выхода узла и его открытых курсоров. */
static void port_dispose(void *state)
{
    FlashvmPortNode *node = state;
    styxclientfree(node->client);
    free(node);
}


/* EN/RU: See flashvm_port_file.h. / См. flashvm_port_file.h. */
DVM_Provider *dvm_flashvm_port_file(StyxClient *client, const char *name, int exclusive)
{
    static const DVM_ProviderOps operations = {.info = port_info, .open = port_open, .destroy = port_dispose,
        .flags = DVM_PROVIDER_STABLE_BIND};
    FlashvmPortNode *node = calloc(1, sizeof(*node));
    if (!node || !styxclientretain(client))
    {
        free(node);
        return NULL;
    }
    *node = (FlashvmPortNode){.client = client, .name = name, .exclusive = exclusive};
    StyxFid *probe = port_fid(node);
    DVM_Provider *file = probe ? dvm_provider_create_routed(&operations, node, NULL, 0,
        DVM_PROVIDER_CANCEL_PATH, NULL) : NULL;
    styxclientclunk(probe);
    if (!file)
    {
        port_dispose(node);
    }
    return file;
}
