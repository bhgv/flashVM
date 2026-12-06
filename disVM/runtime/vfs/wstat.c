/* Copyright (c) 2026 bhgv
 * EN: Rename a host workspace entry through the standard Sys.wstat call.
 * RU: Переименовывать запись рабочего пространства штатным вызовом Sys.wstat.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "kernel.h"
#include "runtime_gc.h"
#include "sys_capture.h"
#include "guest.h"
#include "resource.h"
#include "native_wait.h"
#include "path_cancel.h"

extern char *dvm_runtime_file_path(String *); /* Borrowed rooted value, checked for embedded NUL. */


/* EN: Accept only a name and otherwise unchanged Sys.nulldir fields.
 * RU: Принять имя при остальных неизменённых полях Sys.nulldir. */
static int rename_fields(const Sys_Dir *dir)
{
    return dir->name != H && dir->name != nil && dir->uid == H && dir->gid == H &&
           dir->muid == H && dir->qid.path == -1 && dir->qid.vers == -1 &&
           dir->qid.qtype == -1 && dir->mode == -1 && dir->atime == -1 &&
           dir->mtime == -1 && dir->length == -1 && dir->dtype == -1 && dir->dev == -1;
}


/* EN: Rename the visible entry selected through the ordinary union lookup.
 * Native I/O runs outside managed admission and keeps the selected anchor.
 * RU: Переименовать видимую запись обычным поиском по ветвям.
 * Нативный ввод-вывод работает вне managed admission с удержанием anchor. */
static WORD rename_entry(DVM_ResourcePlan *plan, const char *name)
{
    DVM_VfsWait *wait = NULL;
    int released = dvm_path_cancellable(plan) ? dvm_vfs_path_enter(&wait) : dvm_runtime_gc_native_try_leave();
    if (released < 0)
    {
        kwerrstr("namespace rename unavailable");
        return -1;
    }
    FVM_Result status = dvm_union_select(plan, 0);
    if (status == FVM_OK)
    {
        status = FVM_UNSUPPORTED;
        if (plan->anchor && !plan->provider && !plan->mount_root)
        {
            status = fvm_port_anchor_rename_at(dvm_anchor_port(plan->anchor), plan->relative, name);
        }
    }
    int cancelled = dvm_vfs_wait_end(wait);
    dvm_runtime_gc_native_enter(released);
    if (status != FVM_OK)
    {
        kwerrstr(cancelled ? "namespace rename cancelled" :
            status == FVM_UNSUPPORTED ? "rename is unavailable for this VFS entry" : "cannot rename namespace entry");
    }
    return status == FVM_OK ? 0 : -1;
}


/* EN: Capture the call and copy the replacement component before native work.
 * Publish only the result after the filesystem operation, without retrying it.
 * RU: Захватить вызов и скопировать новое имя до нативной операции.
 * После операции опубликовать результат без повторного переименования. */
void Sys_wstat(void *frame)
{
    F_Sys_wstat call;
    DVM_ResourcePlan plan;
    char name[FVM_FS_NAME_MAX];
    WORD result = -1;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Sys_wstat, ret), sizeof(*call.ret));
    if (rename_fields(&call.d))
    {
        const char *component = dvm_runtime_file_path(call.d.name);
        if (component && *component && strlen(component) < sizeof(name) && !strchr(component, '/') &&
            strcmp(component, ".") && strcmp(component, ".."))
        {
            strcpy(name, component);
            const char *path = dvm_runtime_file_path(call.s);
            if (path && dvm_resource_plan(dvm_namespace_current_group(), path, 0, &plan))
            {
                result = rename_entry(&plan, name);
                dvm_resource_close(&plan);
            }
            else
            {
                kwerrstr("invalid namespace rename path");
            }
        }
        else
        {
            kwerrstr("invalid namespace replacement name");
        }
    }
    else
    {
        kwerrstr("wstat supports a name change with otherwise unchanged Sys.nulldir");
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}
