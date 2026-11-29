/* Copyright (c) 2026 bhgv
 * EN: Adapt the SDK's module-reference port to an exact guest file in a mixed pair.
 * RU: Адаптация порта ссылок SDK к точному файлу гостя в смешанной паре.
 */
#include "module_refs.h"
#include "entropy.h"
#include "styxrpc/module_ref_port.h"
#include "styxrpc/named_peer.h"
#include "styxrpc/variable_file.h"
#include "caller_styx.h"
#include "client.h"
#include "../vfs/cancel.h"
#include <stdlib.h>
#include <string.h>


struct DvmModuleRefs
{
    struct StyxClient *issuer;                       /* Set once before guest dispatch, owned by the provider. */
    StyxCallerServer *local;                          /* Retained issuer of reverse Qids. */
    unsigned char scope[STYXRPC_MODULE_REF_SCOPE_SIZE]; /* Immutable in both directions. */
};


typedef struct RefCursor
{
    const DvmModuleRefs *service; /* Borrowed through the provider pin of this handle. */
    StyxRpcModuleRefPort *port;   /* Owned for a guest ORDWR open, NULL on the scope view. */
    long position;                /* Byte offset, serialized by the Dis fd. */
} RefCursor;


/* EN: Describe the scope at the exact provider root.
 * RU: Описать область в точном корне провайдера. */
static FVM_Result info(void *state, const char *path, FVM_FileInfo *out)
{
    (void)state;
    if (strcmp(path, "."))
    {
        return FVM_NOT_FOUND;
    }
    memset(out, 0, sizeof(*out));
    strcpy(out->name, STYXRPC_MODULE_REF_SCOPE_FILE);
    out->length.low = STYXRPC_MODULE_REF_SCOPE_SIZE;
    out->mode = 0666;
    return FVM_OK;
}


/* EN: Report the selected per-open view. Read/write ports carry framed requests.
 * RU: Описать представление выбранного открытия. Порты чтения и записи принимают кадры. */
static FVM_Result cursor_info(void *state, FVM_FileInfo *out)
{
    const RefCursor *cursor = state;
    info(NULL, ".", out);
    if (cursor->port)
    {
        out->length.low = 0;
    }
    else
    {
        out->mode = 0444;
    }
    return FVM_OK;
}


/* EN: Report access for the exact local namespace service.
 * RU: Сообщить доступ к точному сервису локального пространства имён. */
static FVM_Result access(void *state, const char *path, unsigned requested)
{
    (void)state;
    return !strcmp(path, ".") && !(requested & FVM_ACCESS_EXEC) ? FVM_OK : FVM_NOT_FOUND;
}


/* EN: Read a local scope fragment, advancing the borrowed read-only cursor.
 * RU: Прочитать фрагмент местной области и продвинуть курсор чтения. */
static FVM_Result scope_read(void *state, void *bytes, size_t size, size_t *used)
{
    RefCursor *cursor = state;
    const size_t limit = sizeof(cursor->service->scope);
    size_t left = cursor->position < (long)limit ? limit - (size_t)cursor->position : 0;
    *used = size < left ? size : left;
    if (*used)
    {
        memcpy(bytes, cursor->service->scope + cursor->position, *used);
    }
    cursor->position += (long)*used;
    return FVM_OK;
}


/* EN: Sample the borrowed native cancel source in the same Sys operation.
 * RU: Проверить заимствованный источник отмены в той же операции Sys. */
static int stopped(void *state)
{
    return dvm_cancel_requested(state);
}


/* EN: Publish one port outcome and advance cursor only for confirmed bytes.
 * A cancelled assignment can retain uncertainty even with zero bytes confirmed.
 * RU: Выдать исход порта и продвинуть курсор только по подтверждённым байтам.
 * Отмена присваивания может оставить неопределённость при нулевом подтверждении. */
static void transfer_result(RefCursor *cursor, StyxRpcIoOutcome status, size_t count, int writing,
    DVM_Cancel *cancel, DVM_IoResult *out)
{
    *out = (DVM_IoResult){.status = FVM_ERROR, .stop = DVM_IO_FAILURE, .flags = DVM_IO_PREFIX};
    if (status == STYXRPC_IO_OK)
    {
        cursor->position += (long)count;
        out->status = FVM_OK;
        out->stop = !writing && !count ? DVM_IO_EOF : DVM_IO_NONE;
        out->count = count;
    }
    else if (status == STYXRPC_IO_CANCELLED)
    {
        out->stop = DVM_IO_CANCELLED;
    }
    else if (status == STYXRPC_IO_UNCERTAIN)
    {
        out->stop = dvm_cancel_requested(cancel) ? DVM_IO_CANCELLED : DVM_IO_FAILURE;
        out->flags |= DVM_IO_UNCERTAIN;
    }
    else if (status == STYXRPC_IO_NOT_OPEN)
    {
        out->stop = DVM_IO_DENIED;
    }
}


/* EN: Read from the serialized SDK port under this native Sys cancellation scope.
 * RU: Читать из сериализованного порта SDK с текущей нативной отменой Sys. */
static void cursor_read(void *state, void *bytes, size_t size, DVM_IoResult *out)
{
    RefCursor *cursor = state;
    DVM_Cancel *cancel = dvm_cancel_current();
    size_t used;
    StyxRpcIoOutcome status = styxrpc_module_ref_port_read_until(cursor->port, cursor->position,
        bytes, size, &used, cancel ? stopped : NULL, cancel);
    transfer_result(cursor, status, used, 0, cancel, out);
}


/* EN: Bind or write on the serialized SDK port, borrowing bytes through return.
 * RU: Привязать или записать в сериализованный порт SDK. bytes заимствуются до возврата. */
static void cursor_write(void *state, const void *bytes, size_t size, DVM_IoResult *out)
{
    RefCursor *cursor = state;
    DVM_Cancel *cancel = dvm_cancel_current();
    StyxRpcIoOutcome status = styxrpc_module_ref_port_write_until(cursor->port, cursor->position,
        bytes, size, cancel ? stopped : NULL, cancel);
    transfer_result(cursor, status, size, 1, cancel, out);
}


/* EN: Set a bounded explicit position, in bytes, from the start of the service.
 * RU: Установить ограниченную позицию в байтах от начала сервиса. */
static FVM_Result cursor_seek(void *state, long offset, int origin, long *out)
{
    RefCursor *cursor = state;
    if (origin != FVM_FILE_SEEK_START || offset < 0 ||
        offset > STYXRPC_REF_PORT_FRAME + STYXRPC_MODULE_REF_WIRE_MAX + 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    cursor->position = offset;
    *out = offset;
    return FVM_OK;
}


/* EN: Release the cursor and queue retirement of its exact remote fid, if any.
 * RU: Освободить курсор и поставить в очередь закрытие его точного удалённого fid. */
static void cursor_close(void *state)
{
    RefCursor *cursor = state;
    styxrpc_module_ref_port_close(cursor->port);
    free(cursor);
}


/* EN: Pass one positioned read through the retained local cursor.
 * RU: Передать одно позиционное чтение удерживаемому местному курсору. */
static int local_read(void *file, uint64_t offset, void *bytes, size_t capacity, size_t *size)
{
    StyxTransfer result;
    styxfileread(file, offset, bytes, capacity, &result);
    *size = result.count;
    return result.success && result.confirmed && !result.uncertain;
}


/* EN: Perform a single positioned write and confirm only a definitive reply.
 * RU: Выполнить одну позиционную запись и подтвердить только определённый ответ. */
static int local_write(void *file, uint64_t offset, const void *bytes, size_t count, size_t *size)
{
    StyxTransfer result;
    styxfilewrite(file, offset, bytes, count, &result);
    *size = result.count;
    return result.success && result.confirmed && !result.uncertain;
}


/* EN: Check the typed extent on an owned open and transfer it to out on success.
 * RU: Проверить размер типа для своего открытия и передать его в out при успехе. */
static StyxRpcIoOutcome local_file(StyxOpen *file, const StyxRpcModuleRef *ref, StyxRpcFile *out)
{
    static const StyxRpcVfs ops = {.read = local_read, .write = local_write, .close = styxfileclose};
    StyxMeta info;
    if (!file || !styxfileinfo(file, &info) || info.directory || info.length != styxrpc_module_ref_value_size(ref->kind))
    {
        styxfileclose(file);
        return STYXRPC_IO_NOT_OPEN;
    }
    *out = (StyxRpcFile){.ops = &ops, .cookie = file,
        .access = STYXRPC_READ | (ref->writable ? STYXRPC_WRITE : 0)};
    return STYXRPC_IO_OK;
}


/* EN: Resolve the already issued Qid on this server and retain its exact open.
 * RU: Разрешить уже выданный Qid этого сервера и удержать его точное открытие. */
static StyxRpcIoOutcome resolve_local(void *state, const StyxRpcModuleRef *ref, StyxRpcFile *out)
{
    StyxOpen *file = styxcalleropen_shared(state, ref->path, ref->node, ref->writable ? 2 : 0);
    return local_file(file, ref, out);
}


/* EN: Capture a current local typed export in the reverse Qid registry.
 * RU: Захватить текущий местный типизированный экспорт во встречном реестре Qid. */
static StyxRpcIoOutcome capture_local(void *state, StyxRpcModuleRef *ref, StyxRpcFile *out)
{
    StyxOpen *file = styxcallercapture_shared(state, ref->path, styxrpc_module_ref_value_size(ref->kind),
        ref->writable ? 2 : 0, &ref->node);
    return local_file(file, ref, out);
}


/* EN: Open an independent scope cursor or the guest's framed SDK port at dot.
 * RU: Открыть независимый курсор области либо порт SDK гостя в точке. */
static FVM_Result open_ref(void *state, const char *path, const char *mode, DVM_VfsHandle *out)
{
    static const DVM_VfsOps reader = {.info = cursor_info, .read = scope_read,
        .seek = cursor_seek, .close = cursor_close}; /* Peer capability view. */
    static const DVM_VfsOps proxy = {.info = cursor_info, .read_chunk = cursor_read, .write_chunk = cursor_write,
        .seek = cursor_seek, .close = cursor_close}; /* Guest binding and value I/O. */
    const DvmModuleRefs *service = state;
    int writable = !strcmp(mode, "rw") || !strcmp(mode, "rwo");
    if (strcmp(path, ".") || (!writable && strcmp(mode, "r")) || (writable && !service->issuer))
    {
        return FVM_UNSUPPORTED;
    }
    RefCursor *cursor = calloc(1, sizeof(*cursor));
    if (!cursor)
    {
        return FVM_OUT_OF_MEMORY;
    }
    cursor->service = service;
    if (writable)
    {
        cursor->port = styxrpc_module_ref_port_open_owned(service->issuer, STYXRPC_MODULE_REF_FORWARD,
            service->scope, service->local ? resolve_local : NULL, service->local ? capture_local : NULL,
            service->local);
        if (!cursor->port)
        {
            free(cursor);
            return FVM_ERROR;
        }
    }
    *out = (DVM_VfsHandle){.ops = writable ? &proxy : &reader, .state = cursor,
        .native_flags = writable ? DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_INFO : 0};
    return FVM_OK;
}


/* EN: Drop the provider's mount pin when both the binding and its open handles are gone.
 * RU: Снять удержание подключения после закрытия привязки и открытых дескрипторов. */
static void destroy(void *state)
{
    DvmModuleRefs *service = state;
    styxclientfree(service->issuer);
    styxcallerrelease(service->local);
    free(service);
}


/* EN/RU: See module_refs.h. / См. module_refs.h. */
DvmModuleRefs *dvm_terminal_module_refs_install(DVM_Namespace *group)
{
    static const DVM_ProviderOps ops = {.info = info, .open = open_ref, .destroy = destroy, .access = access};
    DvmModuleRefs *service = calloc(1, sizeof(*service));
    if (!service || !dvm_terminal_entropy(service->scope, sizeof(service->scope)))
    {
        free(service);
        return NULL;
    }
    DVM_Provider *provider = dvm_provider_create(&ops, service);
    if (!provider)
    {
        free(service);
        return NULL;
    }
    DVM_NamespacePlan target;
    int mounted = dvm_namespace_plan(group, "/" STYXRPC_MODULE_REF_SCOPE_FILE, &target) &&
        dvm_namespace_mount_provider(group, &target, provider, "/styx-module-refs") == 1;
    dvm_provider_release(provider);
    return mounted ? service : NULL;
}


/* EN/RU: See module_refs.h. / См. module_refs.h. */
int dvm_terminal_module_refs_local(DvmModuleRefs *service, StyxCallerServer *local)
{
    if (!service || service->local || !styxcallerretain(local))
    {
        return 0;
    }
    service->local = local;
    return 1;
}


/* EN/RU: See module_refs.h. / См. module_refs.h. */
void dvm_terminal_module_refs_attach(DvmModuleRefs *service, struct StyxClient *issuer)
{
    if (service && !service->issuer && styxclientretain(issuer))
    {
        service->issuer = issuer;
    }
}
