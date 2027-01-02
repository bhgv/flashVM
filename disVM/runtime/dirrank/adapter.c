/* Copyright (c) 2027 bhgv
 * EN: Rank entries from the caller's open VFS directory cursor.
 * RU: Упорядочивание записей из открытого курсора каталога VFS.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "kernel.h"
#include "runt.h"
#include "raise.h"
#include "filesystem_sys.h"
#include "metadata_wait.h"
#include "shared_bytes.h"
#include "sys_capture.h"
#include "dirrank_decl.h"
#include "dirrank_table.h"
#include "tree.h"
#include <stddef.h>
#include <string.h>

/* EN: All allocations are native until a completed reply is installed.
 * RU: Все выделения нативные до установки готового ответа. */
typedef struct RankRequest
{
    F_Dirrank_read call; /* Captured, rooted call; no handle is retained afterward. */
    DvmPattern pattern; /* Request-local compiled matcher. */
    DvmRankTree tree; /* Native tree plus serialized reply. */
    FVM_FileInfo *entries; /* VFS-owned staging array borrowed within the batch callback. */
    size_t count; /* Number of records borrowed within the batch callback. */
    int rejected; /* Reject a batch without publishing a partial answer. */
} RankRequest;

/* EN: Filter and insert each entry from this cursor batch. No managed allocations.
 * RU: Отфильтровать и вставить записи текущей порции без выделений в куче ВМ. */
static int collect_batch(void *argument)
{
    RankRequest *request = argument;
    for (size_t i = 0; i < request->count; ++i)
    {
        const FVM_FileInfo *entry = &request->entries[i];
        uint64_t bits = ((uint64_t)entry->length.high << 32) | entry->length.low;
        uint32_t low = (uint32_t)entry->modified.low;
        int32_t stamp = low <= INT32_MAX ? (int32_t)low : -1 - (int32_t)~low;
        if (bits > INT64_MAX || !dvm_rank_collect(&request->tree, &request->pattern, entry->name,
                entry->directory != 0, request->call.root, request->call.prefix, (int64_t)bits, stamp))
        {
            request->rejected = 1;
            break;
        }
    }
    return 1;
}

/* [GC:] EN: Install a single new rooted string after all processing is complete.
 * RU: После завершения обработки установить одну новую укоренённую строку. */
static void reply(RankRequest *request, const char *text, int length)
{
    String *old = dvm_sys_owner(request->call.ret);
    String *value = c2string((char *)text, length);
    memmove(request->call.ret, &value, sizeof(value));
    destroy(old);
}

/* [GC:] EN: Read the authorized cursor with the same admission and cancellation
 * path as Sys->dirread. Cleanup is owned by the outer builtin on all exits.
 * RU: Читать разрешённый курсор с теми же допуском и отменой, что у Sys->dirread.
 * Внешний builtin освобождает нативные данные при любом исходе. */
static int rank_request(void *argument)
{
    RankRequest *request = argument;
    const F_Dirrank_read *call = &request->call;
    const Array *mask = call->mask;
    unsigned char text[4 * DVM_PATTERN_LIMIT];
    int length = 0;
    if (mask != H)
    {
        if (!mask || D2H(mask)->t != &Tarray || !mask->t || mask->t == H ||
            mask->t->size != 1 || mask->t->np || mask->len < 0 || mask->len > (int)sizeof(text))
        {
            reply(request, "!", 1);
            return 1;
        }
        length = mask->len;
        if (length && (!mask->data || mask->data == H ||
                dvm_runtime_bytes_snapshot(mask->data, text, (size_t)length)))
        {
            reply(request, "!", 1);
            return 1;
        }
    }
    if (call->order < 0 || call->order > 7 || call->offset < 0 || call->offset > DVM_RANK_ROWS ||
        call->limit < 0 || call->limit > DVM_RANK_ROWS || call->prefix < 0 ||
        call->prefix > DVM_RANK_PATH + 1 || !dvm_pattern_compile(&request->pattern, text, length))
    {
        reply(request, "!", 1);
        return 1;
    }
    request->tree.order = call->order;
    int descriptor = dvm_filesystem_descriptor(call->fd);
    for (int batch = 0; batch < DVM_RANK_BATCHES; ++batch)
    {
        if (dvm_metadata_directory_read(call->fd, descriptor, &request->entries, &request->count,
                collect_batch, request) != FVM_OK || request->rejected)
        {
            break;
        }
        if (!request->count)
        {
            if (dvm_rank_encode(&request->tree, call->offset, call->limit))
            {
                reply(request, request->tree.reply, (int)request->tree.used);
                return 1;
            }
            break;
        }
    }
    reply(request, "!", 1);
    return 1;
}

/* [GC:] EN: Hold native request ownership across managed errors and cancellation.
 * RU: Удержать владение нативным запросом при ошибках ВМ и отмене. */
void Dirrank_read(void *frame)
{
    RankRequest request = {0};
    dvm_sys_capture(frame, &request.call, sizeof(request.call),
        offsetof(F_Dirrank_read, ret), sizeof(*request.call.ret));
    int completed = kprotect(rank_request, &request);
    dvm_rank_dispose(&request.tree);
    if (!completed)
    {
        krethrow();
    }
}

/* EN: Register the matched typed builtin table at VM startup.
 * RU: Зарегистрировать таблицу типизированного builtin при запуске ВМ. */
void dvm_dirrank_initialize(void)
{
    builtinmod(Dirrank_PATH, Dirrankmodtab, Dirrankmodlen);
}
