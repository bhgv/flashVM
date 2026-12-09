/* Copyright (c) 2026 bhgv
 * EN: Snapshot compiler includes through the regular Dis resource resolver.
 * RU: Снимки include компилятора через обычный resolver ресурсов Dis.
 */
#include "compiler_limbo.h"
#include "vfs/cancel.h"
#include "vfs/resource.h"
#include "../../tools/limbo-bootstrap/host/workspace_io.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>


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


/* EN: On namespace absence, allow a single trusted SDK header by basename.
 * Copy into bytes with limit+1 capacity. Return a wire length or reason.
 * RU: При отсутствии в namespace открыть заголовок SDK по одному имени.
 * Копировать в bytes ёмкостью limit+1, вернуть длину либо код отказа. */
static uint32_t sdk_header(const char *sdk, const char *path, unsigned char *bytes)
{
    const size_t prefix = sizeof(LIMBO_WORKSPACE_SDK) - 1;
    if (!sdk || strncmp(path, LIMBO_WORKSPACE_SDK "/", prefix + 1))
    {
        return LIMBO_WORKSPACE_ABSENT;
    }
    const char *name = path + prefix + 1;
    size_t length = strlen(name);
    if (length <= 2 || strchr(name, '/') || strcmp(name + length - 2, ".m"))
    {
        return LIMBO_WORKSPACE_ABSENT;
    }
    char file[2 * LIMBO_WORKSPACE_PATH];
    int count = snprintf(file, sizeof(file), "%s%s/%s", sdk, LIMBO_WORKSPACE_SDK, name);
    if (count < 0 || (size_t)count >= sizeof(file))
    {
        return LIMBO_WORKSPACE_ERROR;
    }
    int input = open(file, O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOFOLLOW);
    if (input < 0)
    {
        return errno == ENOENT ? LIMBO_WORKSPACE_ABSENT : LIMBO_WORKSPACE_ERROR;
    }
    struct stat info;
    uint32_t size = LIMBO_WORKSPACE_ERROR;
    if (!fstat(input, &info) && S_ISREG(info.st_mode))
    {
        size = 0;
        while (size <= LIMBO_WORKSPACE_FILE)
        {
            ssize_t part = read(input, bytes + size, LIMBO_WORKSPACE_FILE + 1U - size);
            if (part > 0)
            {
                size += (uint32_t)part;
            }
            else if (!part)
            {
                break;
            }
            else if (errno != EINTR)
            {
                size = LIMBO_WORKSPACE_ERROR;
            }
        }
    }
    close(input);
    return size == LIMBO_WORKSPACE_FILE + 1U ? LIMBO_WORKSPACE_LIMIT : size;
}


/* EN: Fill limit+1 capacity from the borrowed namespace/path. Return length or
 * reason, closing this call's handle and plan. Inherited cancellation is native.
 * RU: Заполнить limit+1 из namespace/path. Вернуть длину или причину,
 * закрыть handle и plan этого вызова. Отмена наследуется через native scope. */
static uint32_t snapshot(DVM_Namespace *group, const char *sdk, const char *path, unsigned char *bytes)
{
    DVM_ResourcePlan plan;
    DVM_VfsHandle handle = {0};
    if (!dvm_resource_plan(group, path, 0, &plan))
    {
        return LIMBO_WORKSPACE_ERROR;
    }
    FVM_Result status = open_include(&plan, &handle);
    uint32_t size = 0;
    while (status == FVM_OK && size <= LIMBO_WORKSPACE_FILE &&
           !dvm_cancel_requested(dvm_cancel_current()))
    {
        size_t part = 0;
        size_t room = LIMBO_WORKSPACE_FILE + 1U - size;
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
        return sdk_header(sdk, path, bytes);
    }
    if (status != FVM_OK)
    {
        return LIMBO_WORKSPACE_ERROR;
    }
    return size <= LIMBO_WORKSPACE_FILE ? size : LIMBO_WORKSPACE_LIMIT;
}


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
int dvm_limbo_source(DVM_Namespace *group, const char *path, unsigned char **bytes, size_t *size)
{
    unsigned char *data = malloc(LIMBO_WORKSPACE_FILE + 1U);
    if (!data)
    {
        return -1;
    }
    uint32_t length = snapshot(group, NULL, path, data);
    if (length > LIMBO_WORKSPACE_FILE)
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
static const DvmCompilerSource *editor_source(DVM_Namespace *group, const char *path, const DvmCompilerSources *overrides)
{
    DVM_NamespacePlan plan;
    if (overrides && dvm_namespace_plan(group, path, &plan))
    {
        for (size_t i = 0; i < overrides->count; ++i)
        {
            if (!strcmp(plan.path, overrides->files[i].path))
            {
                return &overrides->files[i];
            }
        }
    }
    return NULL;
}


/* EN/RU: See compiler_limbo.h. / См. compiler_limbo.h. */
int dvm_compile_limbo_inputs(int fd, DVM_Namespace *group, const char *sdk, const char *path,
                             unsigned char *source, size_t size, const DvmCompilerSources *overrides)
{
    unsigned char *bytes = NULL;
    int result = 0;
    for (;;)
    {
        char name[LIMBO_WORKSPACE_PATH];
        uint32_t length;
        int status = limbo_workspace_number(fd, &length, 1);
        if (status != 1)
        {
            result = status == 0;
            break;
        }
        if (length < 2 || length >= sizeof(name) ||
            limbo_workspace_transfer(fd, name, length, 1) != 1 ||
            name[0] != '/' || memchr(name, 0, length))
        {
            break;
        }
        name[length] = 0;
        const DvmCompilerSource *editor = editor_source(group, name, overrides);
        unsigned char *reply = source;
        if (!strcmp(name, path))
        {
            length = (uint32_t)size;
        }
        else if (editor)
        {
            reply = editor->data;
            length = (uint32_t)editor->size;
        }
        else
        {
            if (!bytes)
            {
                bytes = malloc(LIMBO_WORKSPACE_FILE + 1U);
            }
            reply = bytes;
            length = bytes ? snapshot(group, sdk, name, bytes) : LIMBO_WORKSPACE_ERROR;
        }
        if (limbo_workspace_number(fd, &length, 0) != 1 ||
            (length <= LIMBO_WORKSPACE_FILE && limbo_workspace_transfer(fd, reply, length, 0) != 1))
        {
            break;
        }
    }
    free(bytes);
    return result;
}
