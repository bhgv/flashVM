/* Copyright (c) 2026 bhgv
 * EN: Install file methods on the attached vfs object and mirror it as os.
 * RU: Установить файловые методы в подключённый vfs и выставить зеркало os.
 */
#include "os_handles.h"
#include "session_methods.h"
#include "channel_carrier.h"
#include "channel_local.h"
#include "module_import.h"
#include "managed_values.h"
#include "wire_wait.h"
#include "styxrpc/module_client.h"
#include <stdlib.h>
#include <string.h>


/* [ASINC] [GC:] EN: Open or create an ordinary file, or open a Dis image or directory.
 * RU: Открыть или создать обычный файл либо открыть образ Dis или каталог. */
static FVM_Result open_path(FVM_Context *context, FVM_StyxRpcMovies *movies, unsigned argc,
    const FVM_Value *args, int directory, FVM_Value *out)
{
    char path[FVM_STYXRPC_MOVIE_PATH], mode[3] = "r";
    StyxRpcFileMode access = STYXRPC_FILE_READ;
    int creating = 0;
    StyxRpcIoOutcome opened;
    OsHandle *handle;
    FVM_Worker *worker = NULL;
    StyxRpcVfsStop stop;
    if (!argc || argc > (directory ? 1U : 2U) || !fvm_styxrpc_resolve_path(movies->binding, args, path) ||
        (argc == 2 && !fvm_styxrpc_name(args + 1, mode, sizeof(mode))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!strcmp(mode, "rw"))
    {
        access = STYXRPC_FILE_RDWR;
    }
    else if (!strcmp(mode, "w"))
    {
        access = STYXRPC_FILE_WRITE;
    }
    else if (!strcmp(mode, "wx"))
    {
        creating = 1;
    }
    else if (strcmp(mode, "r"))
    {
        return FVM_INVALID_ARGUMENT;
    }
    handle = calloc(1, sizeof(*handle));
    if (!handle)
    {
        return FVM_OUT_OF_MEMORY;
    }
    handle->movies = movies;
    strcpy(handle->path, path);
    fvm_worker_current(context, &worker);
    stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    if (directory)
    {
        opened = styxrpc_vfs_dir_open_until(movies->session, path + 1, &handle->directory, stop, worker);
    }
    else
    {
        opened = creating ? styxrpc_vfs_create_until(movies->session, path + 1, &handle->file, stop, worker) :
            styxrpc_vfs_open_until(movies->session, path + 1, access, &handle->file, stop, worker);
        if (!creating && opened == STYXRPC_IO_NOT_OPEN &&
            access == STYXRPC_FILE_READ && fvm_os_extension(path, ".dis"))
        {
            StyxRpcModuleExports exports;
            struct StyxFid *module = NULL;
            uint32_t pid = movies->caller_pid ? movies->caller_pid : movies->binding->program.pid;
            opened = styxrpc_module_capture_until(movies->session, path + 1, NULL, &module, stop, worker);
            if (opened == STYXRPC_IO_OK)
            {
                StyxRpcStatus checked = styxrpc_module_exports_scoped_at_until(module, pid,
                    &exports, NULL, stop, worker);
                if (checked == STYXRPC_OK)
                {
                    handle->module = module;
                }
                else
                {
                    styxrpc_vfs_close(module, checked == STYXRPC_CANCELLED);
                    opened = checked == STYXRPC_CANCELLED ? STYXRPC_IO_CANCELLED : STYXRPC_IO_NOT_OPEN;
                }
            }
        }
    }
    if (opened != STYXRPC_IO_OK)
    {
        free(handle);
        if (opened == STYXRPC_IO_CANCELLED)
        {
            return fvm_styxrpc_managed_fail(context, "os open cancelled");
        }
        if (opened == STYXRPC_IO_UNCERTAIN)
        {
            return fvm_styxrpc_managed_fail(context, "os create outcome is uncertain");
        }
        return opened == STYXRPC_IO_NOT_OPEN ? FVM_NOT_FOUND : FVM_ERROR;
    }
    return fvm_os_wrap_handle(context, handle, directory, out);
}


/* [ASINC] EN/RU: Open a named file. / Открыть файл по имени. */
static FVM_Result open_file(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)self;
    return open_path(context, state, argc, args, 0, out);
}


/* [ASINC] EN/RU: Open a named directory. / Открыть каталог по имени. */
static FVM_Result open_directory(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)self;
    return open_path(context, state, argc, args, 1, out);
}


/* [ASINC] EN: Get live attributes from the attached VFS and optional root selector.
 * RU: Прочитать текущие атрибуты подключённой VFS с необязательным выбором корня. */
static FVM_Result attr(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_StyxRpcMovies *movies = state;
    char path[FVM_STYXRPC_MOVIE_PATH], root_selector[2];
    StyxRpcFileInfo info;
    const char *name;
    StyxRpcIoOutcome status;
    FVM_Worker *worker = NULL;
    (void)self;
    if (!argc || argc > 2 || !fvm_styxrpc_resolve_path(movies->binding, args, path) ||
        (argc == 2 && (!fvm_styxrpc_name(args + 1, root_selector, sizeof(root_selector)) || strcmp(root_selector, "/"))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_worker_current(context, &worker);
    status = styxrpc_vfs_stat_until(movies->session, path + 1, &info,
        worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    if (status == STYXRPC_IO_CANCELLED)
    {
        return fvm_styxrpc_managed_fail(context, "os attribute query cancelled");
    }
    if (status != STYXRPC_IO_OK)
    {
        return status == STYXRPC_IO_NOT_OPEN ? FVM_NOT_FOUND : FVM_ERROR;
    }
    name = strrchr(path, '/');
    return fvm_os_attributes(context, &info, name[1] ? name + 1 : name, out);
}


/* EN: Dispatch chan to an untyped local queue, a named VFS channel, or a Dis adapter.
 * Numeric selectors 1 and 2, followed by a schema, are reserved for Dis call adapters.
 * RU: Направить chan в локальную очередь, именованный канал VFS или адаптер Dis.
 * Числовые селекторы 1 и 2 со схемой предназначены для адаптеров вызова Dis. */
static FVM_Result open_channel(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_StyxRpcMovies *movies = state;
    if (argc > 1 && args[0].type == FVM_VALUE_NUMBER && args[1].type == FVM_VALUE_STRING)
    {
        if (args[0].number == 1 && movies->argument_bus)
        {
            return fvm_styxrpc_new_local_channel(context, self, argc - 1, args + 1, out, NULL);
        }
        if (args[0].number == 2)
        {
            return fvm_styxrpc_new_result_endpoint(context, self, argc - 1, args + 1, out, NULL);
        }
        return FVM_INVALID_ARGUMENT;
    }
    if (!argc || args[0].type != FVM_VALUE_STRING)
    {
        FVM_Result status;
        fvm_value_undefined(out);
        status = fvm_construct(context, "Channel", argc, args, &out->object);
        if (status == FVM_OK)
        {
            out->type = FVM_VALUE_OBJECT;
        }
        return status;
    }
    return movies->named ? fvm_styxrpc_open_peer_channel(context, self, argc, args, out, state) :
        fvm_styxrpc_open_named_channel(context, self, argc, args, out, movies->binding);
}


/* [GC:] EN/RU: See movie_load.h. / См. movie_load.h. */
FVM_Result fvm_styxrpc_os_install(FVM_StyxRpcMovies *movies)
{
    static const char *const names[] = {"open", "opendir", "attr", "unload", "moduleInfo"};
    static const FVM_NativeFunction methods[] = {open_file, open_directory, attr,
        fvm_styxrpc_unload_module, fvm_styxrpc_proxy_info};
    FVM_Context *context = movies->context;
    FVM_GCRootScope *roots;
    FVM_Value vfs;
    unsigned i;
    FVM_Result status = fvm_get_global(context, "vfs", &vfs);
    if (status != FVM_OK || vfs.type != FVM_VALUE_OBJECT)
    {
        return status == FVM_OK ? FVM_NOT_FOUND : status;
    }
    status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_gc_roots_add(roots, &vfs);
    for (i = 0; i < sizeof(methods) / sizeof(methods[0]) && status == FVM_OK; ++i)
    {
        status = fvm_object_define_method_rooted(context, vfs.object, names[i], methods[i], movies, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_val_members(context, vfs.object, movies);
    }
    if (status == FVM_OK && movies->named)
    {
        status = fvm_styxrpc_record_members(context, vfs.object);
    }
    if (status == FVM_OK)
    {
        fvm_styxrpc_carrier_bind(context, movies);
        movies->binding->movies = movies;
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, vfs.object, "chan", open_channel, movies, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_set_global(context, "os", &vfs);
    }
    fvm_gc_roots_end(roots);
    return status;
}
