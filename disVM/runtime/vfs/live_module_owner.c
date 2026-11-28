/* Copyright (c) 2026 bhgv
 * [GC:] EN: Copy the resident's private profile before preparing native routes.
 * RU: Скопировать частный профиль владельца перед подготовкой нативных маршрутов.
 */
#include "cap_internal.h"
#include "vfsnative_decl.h"
#ifdef DVM_TERMINAL_LAUNCH
#include "../terminal_launch/live_modules_private.h"
#include "guest.h"
#include "native_wait.h"
#include "publish_profile.h"
#include "runtime_gc.h"
#include "module_shapes.h"
#include <stdlib.h>
#endif
#include <stddef.h>
#include <string.h>


#ifdef DVM_TERMINAL_LAUNCH
/* [GC:] EN: Enter the native wait with only copied bytes, then restore the owner.
 * RU: Войти в нативное ожидание с копиями байтов и восстановить владельца. */
static WORD prepare_live(const void *bytes, size_t size, StyxRpcRefNames names, StyxRpcDisBytes info)
{
    Prog *guest = currun();
    DVM_Namespace *group = dvm_namespace_current_group();
    if (!guest || !group)
    {
        return 0;
    }
    WORD result = 0;
    DVM_VfsWait *wait;
    int released = dvm_vfs_path_enter(&wait);
    if (released >= 0)
    {
        result = size ? dvm_live_module_prepare(group, guest->pid, bytes, size, names, info) :
            dvm_live_module_commit(guest->pid);
        result = !dvm_vfs_wait_end(wait) && result;
        dvm_runtime_gc_native_enter(released);
    }
    return result;
}
#endif


/* [GC:] EN: Prepare positional routes or commit an already staged publication.
 * RU: Подготовить позиционные маршруты либо открыть подготовленную публикацию. */
void Vfsnative_scalarliveprepare(void *frame)
{
    F_Vfsnative_scalarliveprepare call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Vfsnative_scalarliveprepare, ret), sizeof(*call.ret));
    WORD result = 0;
#ifdef DVM_TERMINAL_LAUNCH
    Array *array = dvm_sys_owner(&call.profile);
    unsigned char bytes[STYX_MOUNTED_EXPORT_LIMIT * STYX_SHAPED_OFFER_MAX];
    if (array == H)
    {
        result = prepare_live(NULL, 0, (StyxRpcRefNames){0}, (StyxRpcDisBytes){0});
    }
    else if (array && array->len > 0 && (size_t)array->len <= sizeof(bytes))
    {
        memcpy(bytes, array->data, (size_t)array->len);
        result = prepare_live(bytes, (size_t)array->len, (StyxRpcRefNames){0}, (StyxRpcDisBytes){0});
    }
#endif
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}


/* [GC:] EN: Prepare an exact live directory from the resident's rooted anchor.
 * RU: Подготовить точный живой каталог из удержанного anchor владельца. */
void Vfsnative_scalarliveprepareanchor(void *frame)
{
    F_Vfsnative_scalarliveprepareanchor call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Vfsnative_scalarliveprepareanchor, ret), sizeof(*call.ret));
    WORD result = 0;
#ifdef DVM_TERMINAL_LAUNCH
    Modlink *anchor = dvm_sys_owner(&call.anchor);
    unsigned char profile[STYX_MOUNTED_EXPORT_LIMIT * STYX_SHAPED_OFFER_MAX];
    size_t size = dvm_loaded_profile(anchor, profile, sizeof(profile));
    StyxRpcRefNames names = {0};
    if (size && dvm_loaded_ref_names(anchor, &names))
    {
        StyxRpcDisBytes info = dvm_loaded_description(anchor);
        unsigned char *snapshot = info.size ? malloc(info.size) : NULL;
        if (snapshot || !info.size)
        {
            if (snapshot)
            {
                memcpy(snapshot, info.data, info.size);
            }
            result = prepare_live(profile, size, names, (StyxRpcDisBytes){snapshot, info.size});
        }
        free(snapshot);
        free((void *)names.bytes);
    }
#endif
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}


/* EN: Start the session's internal listener loop.
 * RU: Запустить цикл внутреннего приёмника сессии. */
void Vfsnative_scalarlivelisten(void *frame)
{
    (void)frame;
#ifdef DVM_TERMINAL_LAUNCH
    Prog *guest = currun();
    if (guest)
    {
        dvm_live_modules_listen(guest->pid);
    }
#endif
}
