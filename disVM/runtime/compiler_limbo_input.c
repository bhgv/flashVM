/* Copyright (c) 2026 bhgv
 * EN: Snapshot compiler includes through the regular Dis resource resolver.
 * RU: Снимки include компилятора через обычный resolver ресурсов Dis.
 */
#include "compiler_limbo.h"
#include "vfs/cancel.h"
#include "vfs/resource.h"
#include "../../tools/limbo-bootstrap/host/workspace_io.h"
#include <stdlib.h>
#include <string.h>


/* EN: Open a borrowed path plan with ordinary read permissions and union order.
 * Return the selection/open status and transfer the handle on success.
 * RU: Открыть путь с обычными правами чтения и порядком union.
 * Вернуть статус выбора/открытия и передать handle при успехе. */
static FVM_Result open_include(DVM_ResourcePlan *plan, DVM_VfsHandle *handle)
{
    FVM_FileInfo info;
    plan->requested_access = FVM_ACCESS_READ;
    plan->absence_only = 1;
    FVM_Result status = dvm_union_info(plan, &info);
    if (status != FVM_OK)
    {
        return status;
    }
    if (info.directory || plan->directory || plan->union_root)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (plan->provider)
    {
        return dvm_provider_open(plan->provider, plan->relative, "r", handle);
    }
    FVM_PortFile *file = NULL;
    FVM_PortDirectory *directory = NULL;
    status = dvm_resource_open(plan, "r", &file, &directory);
    if (status == FVM_OK && !dvm_vfs_adopt(handle, file, directory))
    {
        abort();
    }
    return status;
}


/* EN: Fill limit+1 capacity from the borrowed namespace/path. Return length or
 * reason, closing this call's handle and plan. Inherited cancellation is native.
 * RU: Заполнить limit+1 из namespace/path. Вернуть длину или причину,
 * закрыть handle и plan этого вызова. Отмена наследуется через native scope. */
static uint32_t snapshot(DVM_Namespace *group, const char *path, int module, uint32_t limit, unsigned char *bytes)
{
    DVM_ResourcePlan plan;
    DVM_VfsHandle handle = {0};
    if (!dvm_resource_plan(group, path, module, &plan))
    {
        return LIMBO_WORKSPACE_ERROR;
    }
    FVM_Result status = open_include(&plan, &handle);
    uint32_t size = 0;
    while (status == FVM_OK && size <= limit &&
           !dvm_cancel_requested(dvm_cancel_current()))
    {
        size_t part = 0;
        size_t room = limit + 1U - size;
        if (room > 16384U)
        {
            room = 16384U;
        }
        status = dvm_vfs_read(&handle, bytes + size, room, &part);
        if (status != FVM_OK || part > room)
        {
            status = FVM_ERROR;
        }
        if (status != FVM_OK || !part)
        {
            break;
        }
        size += (uint32_t)part;
    }
    dvm_vfs_close(&handle);
    dvm_resource_close(&plan);
    if (dvm_cancel_requested(dvm_cancel_current()))
    {
        return LIMBO_WORKSPACE_ERROR;
    }
    if (status == FVM_NOT_FOUND)
    {
        return LIMBO_WORKSPACE_ABSENT;
    }
    if (status != FVM_OK)
    {
        return LIMBO_WORKSPACE_ERROR;
    }
    return size <= limit ? size : LIMBO_WORKSPACE_LIMIT;
}


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
int dvm_limbo_source(DVM_Namespace *group, const char *path, int module, unsigned char **bytes, size_t *size)
{
    return dvm_compiler_source_read(group, path, module, LIMBO_WORKSPACE_FILE, bytes, size);
}


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
int dvm_compiler_source_read(DVM_Namespace *group, const char *path, int module, uint32_t limit,
    unsigned char **bytes, size_t *size)
{
    unsigned char *data = malloc(limit + 1U);
    if (!data)
    {
        return -1;
    }
    uint32_t length = snapshot(group, path, module, limit, data);
    if (length > limit)
    {
        free(data);
        return length == LIMBO_WORKSPACE_ABSENT ? 0 : -1;
    }
    *bytes = data;
    *size = length;
    return 1;
}


/* EN: Match the compiler's requested path against the same namespace as editor paths.
 * RU: Сопоставить запрошенный путь с путями редактора в том же пространстве имён. */
static const DvmCompilerSource *editor_source(const char *path, const DvmCompilerSources *overrides)
{
    if (overrides)
    {
        for (size_t i = 0; i < overrides->count; ++i)
        {
            if (!strcmp(path, overrides->files[i].path))
            {
                return &overrides->files[i];
            }
        }
    }
    return NULL;
}


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
uint32_t dvm_compile_limbo_read(void *owner, const char *path, unsigned char *bytes)
{
    const DvmLimboInputs *inputs = owner;
    DVM_NamespacePlan plan;
    if (!dvm_namespace_plan(inputs->group, path, &plan))
    {
        return LIMBO_WORKSPACE_ERROR;
    }
    if (!strcmp(plan.path, inputs->path))
    {
        if (inputs->size)
        {
            memcpy(bytes, inputs->source, inputs->size);
        }
        return (uint32_t)inputs->size;
    }
    const DvmCompilerSource *editor = editor_source(plan.path, inputs->overrides);
    if (editor)
    {
        if (editor->size)
        {
            memcpy(bytes, editor->data, editor->size);
        }
        return (uint32_t)editor->size;
    }
    uint32_t length = snapshot(inputs->group, plan.path, 0, LIMBO_WORKSPACE_FILE, bytes);
    return length == LIMBO_WORKSPACE_ABSENT ? dvm_compiler_sdk_read(plan.path, bytes) : length;
}
