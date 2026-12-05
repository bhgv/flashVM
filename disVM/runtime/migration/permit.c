/* Copyright (c) 2026 bhgv
 * EN: Order destination activation against a source's decision to keep running.
 * RU: Упорядочить запуск назначения и решение источника продолжить исполнение.
 */
#include "permit.h"
#include "vfs/export.h"
#include "vfs/native_wait.h"
#include "runtime_gc.h"
#include <stdlib.h>
#include <string.h>

#define PERMIT_FILE ".activate" /* Exact private node under the per-move capability root. */

struct DVM_MigrationPermit
{
    int state; /* Atomic 0 created, 1 offered, 2 claimed, -1 revoked. */
};


/* EN: Accept a single nonempty read and decide its permission atomically against revocation.
 * RU: Принять одно непустое чтение и атомарно согласовать разрешение с отзывом. */
static void claim(void *state, void *bytes, size_t count, DVM_IoResult *result)
{
    DVM_MigrationPermit *permit = state;
    *result = (DVM_IoResult){.status = FVM_OK, .flags = DVM_IO_PREFIX};
    int offered = 1;
    if (count && __atomic_compare_exchange_n(&permit->state, &offered, 2, 0,
        __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
        *(unsigned char *)bytes = 1;
        result->count = 1;
    }
}


/* EN: Report only the bounded read-only dot file.
 * RU: Описать только ограниченный файл «.» для чтения. */
static FVM_Result permit_info(void *state, const char *path, FVM_FileInfo *info)
{
    (void)state;
    if (strcmp(path, "."))
    {
        return FVM_NOT_FOUND;
    }
    memset(info, 0, sizeof(*info));
    info->length.low = 1;
    info->mode = 0444;
    strcpy(info->name, PERMIT_FILE);
    return FVM_OK;
}


/* EN: Drop an open handle's borrow. The provider owns the permission storage.
 * RU: Снять заимствование открытого дескриптора. Память разрешения принадлежит провайдеру. */
static void permit_close(void *state)
{
    (void)state;
}


/* EN: Open a read-only handle bound to the exact borrowed permit.
 * RU: Открыть дескриптор для чтения точного заимствованного разрешения. */
static FVM_Result permit_open(void *state, const char *path, const char *mode, DVM_VfsHandle *handle)
{
    static const DVM_VfsOps ops = {.read_chunk = claim, .close = permit_close};
    if (strcmp(path, ".") || strcmp(mode, "r"))
    {
        return FVM_NOT_FOUND;
    }
    *handle = (DVM_VfsHandle){.ops = &ops, .state = state, .native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_CLOSE};
    return FVM_OK;
}


/* EN/RU: See permit.h. / См. permit.h. */
DVM_Provider *dvm_migration_permit_view(DVM_Provider *base, DVM_MigrationPermit **out)
{
    static const DVM_ProviderOps ops = {
        .info = permit_info, .open = permit_open, .destroy = free, .flags = DVM_PROVIDER_STABLE_BIND
    };
    *out = NULL;
    DVM_MigrationPermit *permit = calloc(1, sizeof(*permit));
    DVM_Provider *file = permit ? dvm_provider_create_routed(&ops, permit, NULL, 0, DVM_PROVIDER_CANCEL_PATH, NULL) : NULL;
    if (!file)
    {
        free(permit);
        return NULL;
    }
    DVM_View *view = dvm_view_create(NULL, NULL, NULL);
    if (!view || (base && !dvm_view_map(view, "/", base, ".", FVM_ACCESS_MASK, DVM_VIEW_TREE)) ||
        !dvm_view_map(view, "/" PERMIT_FILE, file, ".", FVM_ACCESS_READ, 0))
    {
        dvm_view_discard(view);
        dvm_provider_release(file);
        return NULL;
    }
    DVM_Provider *root = dvm_view_freeze(view);
    dvm_provider_release(file);
    if (root)
    {
        *out = permit;
    }
    return root;
}


/* EN/RU: See permit.h. / См. permit.h. */
void dvm_migration_permit_offer(DVM_MigrationPermit *permit)
{
    __atomic_store_n(&permit->state, 1, __ATOMIC_RELEASE);
}


/* EN/RU: See permit.h. / См. permit.h. */
int dvm_migration_permit_revoke(DVM_MigrationPermit *permit)
{
    int offered = 1;
    return __atomic_compare_exchange_n(&permit->state, &offered, -1, 0,
        __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
}


/* EN/RU: See permit.h. / См. permit.h. */
int dvm_migration_permit_claim(DVM_Provider *program)
{
    DVM_VfsWait *wait;
    int released = program ? dvm_vfs_path_enter(&wait) : -1;
    if (released < 0)
    {
        return 0;
    }
    unsigned char value = 0;
    DVM_VfsHandle handle = {0};
    int accepted = dvm_provider_open(program, ".cap/" PERMIT_FILE, "r", &handle) == FVM_OK;
    if (accepted)
    {
        DVM_IoResult got = dvm_vfs_read_chunk(&handle, &value, 1);
        accepted = got.status == FVM_OK && !(got.flags & DVM_IO_UNCERTAIN) && got.count == 1 && value == 1;
    }
    dvm_vfs_close(&handle);
    int cancelled = dvm_vfs_wait_end(wait);
    dvm_runtime_gc_native_enter(released);
    return accepted && !cancelled;
}
