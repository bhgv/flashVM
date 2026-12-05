/* Copyright (c) 2026 bhgv
 * EN: Move symbolic module link tables and resolve them through the ordinary Dis linker.
 * RU: Переносить таблицы привязок символами и разрешать их обычным линкером Dis.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "raise.h"
#include "debugger/internal.h"
#include "debugger/frames.h"
#include "module_counts.h"
#include "vfs/loader.h"
#include "vfs/namespace.h"
#include "vfs/resource.h"
#include "isa.h"
#include "runt.h"
#include "metadata_wait.h"
#ifdef DVM_TERMINAL_LAUNCH
#include "mounted.h"
#endif
#include "state_source.h"
#include "state_restore.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>


/* EN: Append one length-prefixed linker name without a native pointer.
 * RU: Записать имя линкера с длиной без нативного указателя. */
static int put_name(MigrationBytes *buffer, const char *name)
{
    size_t size = strlen(name);
    return size && size <= UINT32_MAX && dvm_migration_put(buffer, (uint32_t)size) &&
        dvm_migration_append(buffer, name, size);
}


/* EN: Match an instantiated call slot to an actual export of its owning module.
 * RU: Сопоставить ячейку вызова с действительным экспортом модуля. */
static const Link *link_export(const Modlink *link, const Modl *slot)
{
    for (Link *entry = link->m->ext; entry && entry->name; entry++)
    {
        if (entry->frame == slot->frame &&
            (link->prog ? entry->u.pc == slot->u.pc : entry->u.runt == slot->u.runt))
        {
            return entry;
        }
    }
    return NULL;
}


/* EN: Resolve an original adapter import without following a retired source module.
 * RU: Найти исходный импорт адаптера без обращения к завершённому модулю. */
static int source_remote(Capture *capture, SourceObject *object, const Modlink *link)
{
    if (link->MP != H || !link->m->path || link->m->path[0] != '/')
    {
        return 0;
    }
    const char *path = link->m->path;
#ifdef DVM_TERMINAL_LAUNCH
    path = dvm_migration_mount_project(path);
#endif
    for (size_t i = 0; i < capture->member_count; i++)
    {
        const MigrationTrace *trace = &capture->members[i].target->migration;
        int index = dvm_migration_import(trace, link, &object->import_owner);
        if (index >= 0)
        {
            object->kind = MigrationRemoteLink;
            object->descriptor = (uint32_t)index;
            return put_name(&object->binding, path);
        }
    }
    return 0;
}


/* EN: Encode a parsed Dis instance or a registered native module with symbolic entries.
 * RU: Записать разобранный экземпляр Dis или зарегистрированный нативный модуль по символам. */
int dvm_migration_source_binding(Capture *capture, SourceObject *item, const Modlink *link)
{
    if (!link->m || link->m == H || link->compiled || link->nlinks < 0 || link->data)
    {
        return 0;
    }
    item->scope = UINT32_MAX;
    item->descriptor = UINT32_MAX;
    item->count = (uint32_t)link->nlinks;
    if (link->prog)
    {
        item->kind = MigrationModuleLink;
        if (!dvm_migration_source_image_id(capture, link->m, &item->scope) ||
            (link->MP != H && !dvm_migration_source_object(capture, link->MP, &item->descriptor)))
        {
            return 0;
        }
    }
    else if (link->m->scalar_files)
    {
        if (!source_remote(capture, item, link))
        {
            return 0;
        }
        item->region = (SourceRegion){item->binding.data, NULL, item->binding.size, 0};
        return 1;
    }
    else
    {
        item->kind = MigrationNativeLink;
        const char *path = link->m->path;
        if (link->MP != H || !path || path[0] != '$' || link->m->dlm ||
            !put_name(&item->binding, path))
        {
            return 0;
        }
    }
    for (int i = 0; i < link->nlinks; i++)
    {
        const Link *entry = link_export(link, &link->links[i]);
        if (!entry || !dvm_migration_put(&item->binding, (uint32_t)entry->sig) ||
            !put_name(&item->binding, entry->name))
        {
            return 0;
        }
    }
    item->region = (SourceRegion){item->binding.data, NULL, item->binding.size, 0};
    return 1;
}


/* EN: Copy and terminate an exact wire name; embedded NUL must not alias an export.
 * RU: Скопировать и завершить точное имя, не допуская псевдонима через NUL. */
static char *take_name(MigrationRead *cursor)
{
    uint32_t length;
    if (!dvm_migration_get(cursor, &length) || !length || length > INT_MAX)
    {
        return NULL;
    }
    const unsigned char *bytes = dvm_migration_take(cursor, length);
    if (!bytes || memchr(bytes, 0, length))
    {
        return NULL;
    }
    char *result = malloc((size_t)length + 1);
    if (result)
    {
        memcpy(result, bytes, length);
        result[length] = 0;
    }
    return result;
}


/* EN: Release temporary linker imports after success, refusal or exception.
 * RU: Освободить временные импорты после успеха, отказа или исключения. */
static void free_imports(Import *imports)
{
    for (size_t i = 0; imports[i].name; i++)
    {
        free(imports[i].name);
    }
    free(imports);
}


/* EN: Open only an already admitted library path, using the original compiler import descriptors.
 * RU: Открыть только выданный путь библиотеки с исходными дескрипторами импорта. */
static Modlink *restore_remote(MigrationRestore *state, const RestoreObject *object, MigrationRead cursor)
{
    if (!state->libraries || object->scope >= state->image_count || object->region.count)
    {
        return H;
    }
    Module *caller = state->images[object->scope].module;
    if (!caller->ldt)
    {
        return H;
    }
    for (uint32_t i = 0; i <= object->descriptor; i++)
    {
        if (!caller->ldt[i])
        {
            return H;
        }
    }
    Import *imports = caller->ldt[object->descriptor];
    uint32_t count = 0;
    while (count < object->count && imports[count].name)
    {
        count++;
    }
    if (count != object->count || imports[count].name)
    {
        return H;
    }
    char *path = take_name(&cursor);
    DVM_ResourcePlan *plan = path && path[0] == '/' && !cursor.size ? calloc(1, sizeof(*plan)) : NULL;
    if (!plan)
    {
        free(path);
        return H;
    }
    if (waserror())
    {
        dvm_resource_close(plan);
        free(plan);
        free(path);
        nexterror();
    }
    Module *module = NULL;
    if (dvm_resource_plan_call(state->libraries, path, DVM_ORIGIN_PROVIDER, plan))
    {
        plan->requested_access = FVM_ACCESS_READ | FVM_ACCESS_EXEC;
        FVM_FileInfo metadata;
        if (dvm_metadata_selected(plan, &metadata) == FVM_OK && plan->provider &&
            !dvm_provider_local_code(plan->provider))
        {
            module = dvm_provider_readmod_importer(path, plan, imports, caller);
        }
    }
    dvm_resource_close(plan);
    free(plan);
    free(path);
    poperror();
    if (!module || module == H || module->prog || !module->scalar_files)
    {
        if (module && module != H)
        {
            unload(module);
        }
        return H;
    }
    return dvm_namespace_link_selected(module, imports, state->libraries);
}


/* EN: Resolve exact entries and consume the borrowed image only through an owned link ref.
 * RU: Разрешить точные записи линкером, удерживая отдельную ссылку на образ. */
Modlink *dvm_migration_restore_binding(MigrationRestore *state, const RestoreObject *object)
{
    MigrationRead cursor = {object->region.values, object->region.size};
    if (object->kind == MigrationRemoteLink)
    {
        return restore_remote(state, object, cursor);
    }
    if (object->region.count || object->count > cursor.size / 8)
    {
        return H;
    }
    Import *imports = calloc((size_t)object->count + 1, sizeof(*imports));
    if (!imports)
    {
        return H;
    }
    Module *module = NULL;
    if (object->kind == MigrationModuleLink && object->scope < state->image_count)
    {
        module = state->images[object->scope].module;
        dvm_runtime_module_retain(&module->ref);
    }
    else if (object->kind == MigrationNativeLink && object->scope == UINT32_MAX &&
        object->descriptor == UINT32_MAX)
    {
        char *name = take_name(&cursor);
        module = name && name[0] == '$' ? lookmod(name) : NULL;
        free(name);
        if (module && (module->prog || module->dlm))
        {
            unload(module);
            module = NULL;
        }
    }
    if (!module)
    {
        free(imports);
        return H;
    }
    for (uint32_t i = 0; i < object->count; i++)
    {
        uint32_t signature;
        if (!dvm_migration_get(&cursor, &signature) || !(imports[i].name = take_name(&cursor)))
        {
            free_imports(imports);
            unload(module);
            return H;
        }
        imports[i].sig = (int)signature;
    }
    if (cursor.size)
    {
        free_imports(imports);
        unload(module);
        return H;
    }
    if (waserror())
    {
        free_imports(imports);
        nexterror();
    }
    Modlink *link = linkmod(module, imports, 0);
    poperror();
    free_imports(imports);
    return link;
}
