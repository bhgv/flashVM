/* Copyright (c) 2026 bhgv
 * EN: Publish immutable trusted adapter bytes as one exact VFS file.
 * RU: Опубликовать неизменяемые байты доверенного адаптера одним файлом VFS.
 */
#include "module_adapter.h"
#include "scalar_files.h"
#include "provider_internal.h"
#include "view_internal.h"
#include "loader.h"
#include "module_shapes.h"
#include "cancel.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>


typedef struct AdapterImage
{
    size_t size; /* Immutable positive byte length. */
    const char *name; /* Static file name with lifetime beyond the provider. */
    unsigned mode; /* Exact access mask, including optional Dis execute rights. */
    int uploaded; /* Set for an image adopted from an authorized upload. */
    unsigned char *bytes; /* Owned native bytes, pinned by provider and open handles. */
} AdapterImage;


typedef struct AdapterCursor
{
    AdapterImage *image; /* Borrowed from the factory pin held by the open handle. */
    size_t offset; /* This handle's independent sequential read position. */
} AdapterCursor;


/* EN/RU: Describe the immutable file or report cancellation.
 * Описать неизменяемый файл либо сообщить об отмене. */
static FVM_Result image_info(void *state, const char *relative, FVM_FileInfo *out)
{
    AdapterImage *image = state;
    if (strcmp(relative, "."))
    {
        return FVM_NOT_FOUND;
    }
    if (dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    memset(out, 0, sizeof(*out));
    strcpy(out->name, image->name);
    out->mode = image->mode;
    out->length.high = (unsigned long)((uint64_t)image->size >> 32);
    out->length.low = (uint32_t)image->size;
    return FVM_OK;
}


/* EN/RU: Describe the image pinned by this cursor.
 * Описать образ, удерживаемый этой позицией чтения. */
static FVM_Result cursor_info(void *state, FVM_FileInfo *out)
{
    return image_info(((AdapterCursor *)state)->image, ".", out);
}


/* EN/RU: Copy at most size bytes from the current position into borrowed output.
 * Скопировать до size байт с текущей позиции в заимствованный буфер. */
static FVM_Result cursor_read(void *state, void *bytes, size_t size, size_t *received)
{
    AdapterCursor *cursor = state;
    *received = 0;
    if (dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    size_t remaining = cursor->image->size - cursor->offset;
    *received = size < remaining ? size : remaining;
    if (*received)
    {
        memcpy(bytes, cursor->image->bytes + cursor->offset, *received);
        cursor->offset += *received;
    }
    return FVM_OK;
}

/* EN: Seek within the immutable byte extent, without signed overflow.
 * RU: Переместить курсор в пределах образа без знакового переполнения. */
static FVM_Result cursor_seek(void *state, long offset, int origin, long *position)
{
    AdapterCursor *cursor = state;
    if (origin < 0 || origin > 2 || dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    size_t base = origin == 0 ? 0 : origin == 1 ? cursor->offset : cursor->image->size;
    if (offset < 0)
    {
        unsigned long back = (unsigned long)(-(offset + 1)) + 1;
        if (back > base)
        {
            return FVM_ERROR;
        }
        base -= back;
    }
    else
    {
        if ((unsigned long)offset > cursor->image->size - base)
        {
            return FVM_ERROR;
        }
        base += offset;
    }
    if (base > LONG_MAX)
    {
        return FVM_ERROR;
    }
    cursor->offset = base;
    *position = (long)base;
    return FVM_OK;
}

static const DVM_VfsOps stream = { /* Read-only cursor with independent position. */
    .info = cursor_info, .read = cursor_read, .seek = cursor_seek, .close = free
};


/* EN/RU: Allocate a read cursor for dot. Writable opens have no authority.
 * Выделить позицию чтения для точки. Запись не разрешена. */
static FVM_Result image_open(void *state, const char *relative, const char *mode, DVM_VfsHandle *out)
{
    if (strcmp(relative, "."))
    {
        return FVM_NOT_FOUND;
    }
    if (strcmp(mode, "r") || dvm_cancel_requested(dvm_cancel_current()))
    {
        return FVM_ERROR;
    }
    AdapterCursor *cursor = calloc(1, sizeof(*cursor));
    if (!cursor)
    {
        return FVM_OUT_OF_MEMORY;
    }
    cursor->image = state;
    out->ops = &stream;
    out->state = cursor;
    out->native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_INFO | DVM_VFS_CANCEL_SEEK | DVM_VFS_CANCEL_CLOSE;
    return FVM_OK;
}

/* EN/RU: Report effective rights to MAUTORWX for the exact immutable node.
 * Сообщить MAUTORWX права точного неизменяемого узла. */
static FVM_Result image_access(void *state, const char *relative, unsigned access)
{
    const AdapterImage *image = state;
    if (strcmp(relative, "."))
    {
        return FVM_NOT_FOUND;
    }
    return (access & ~image->mode) || dvm_cancel_requested(dvm_cancel_current()) ?
        FVM_ERROR : FVM_OK;
}

/* EN: Consume the owned bytes after the last open handle closes.
 * RU: Освободить байты после закрытия последнего открытого дескриптора. */
static void image_destroy(void *state)
{
    AdapterImage *image = state;
    free(image->bytes);
    free(image);
}

static const DVM_ProviderOps factory = { /* Private identity distinguishes local adapter grants. */
    .info = image_info, .open = image_open, .destroy = image_destroy, .flags = DVM_PROVIDER_STABLE_BIND,
    .access = image_access
};


/* EN: Adopt bytes only once the immutable provider is ready.
 * RU: Принять байты только после создания неизменяемого провайдера. */
static DVM_Provider *adopt_image(void *bytes, size_t size, const char *name, unsigned mode, int uploaded)
{
    if (!bytes || !size)
    {
        return NULL;
    }
    AdapterImage *image = malloc(sizeof(*image));
    if (!image)
    {
        return NULL;
    }
    image->size = size;
    image->name = name;
    image->mode = mode;
    image->uploaded = uploaded;
    image->bytes = bytes;
    DVM_Provider *provider = dvm_provider_create_native(&factory, image, NULL, 1,
        DVM_PROVIDER_CANCEL_PATH | DVM_PROVIDER_CANCEL_CAPTURE);
    if (!provider)
    {
        free(image);
    }
    return provider;
}

/* EN: Copy small immutable adapters, preserving the existing admission limit.
 * RU: Копировать малые неизменяемые адаптеры с прежним пределом допуска. */
static DVM_Provider *image_provider(const void *bytes, size_t size, const char *name, unsigned mode)
{
    if (!bytes || !size || size >= DVM_MODULE_IMAGE_LIMIT)
    {
        return NULL;
    }
    void *copy = malloc(size);
    if (!copy)
    {
        return NULL;
    }
    memcpy(copy, bytes, size);
    DVM_Provider *provider = adopt_image(copy, size, name, mode, 0);
    if (!provider)
    {
        free(copy);
    }
    return provider;
}

DVM_Provider *dvm_module_upload_image(void *bytes, size_t size)
{
    return adopt_image(bytes, size, "upload.dis", 0555, 1);
}

const unsigned char *dvm_module_upload_bytes(DVM_Provider *provider, size_t *size)
{
    AdapterImage *image = provider && provider->ops == &factory ? provider->state : NULL;
    if (!image || !image->uploaded)
    {
        return NULL;
    }
    *size = image->size;
    return image->bytes;
}

/* EN/RU: See module_adapter.h. / См. module_adapter.h. */
DVM_Provider *dvm_module_adapter(const void *bytes, size_t size)
{
    return image_provider(bytes, size, "adapter.dis", 0555);
}


/* EN/RU: See module_adapter.h. / См. module_adapter.h. */
DVM_Provider *dvm_readonly_image_file(const void *bytes, size_t size, const char *name)
{
    return image_provider(bytes, size, name, 0444);
}


/* EN/RU: See module_adapter.h. / См. module_adapter.h. */
DVM_Provider *dvm_module_ref_names_file(const void *bytes, size_t size)
{
    return dvm_readonly_image_file(bytes, size, STYXRPC_REF_NAMES_FILE);
}


/* EN/RU: See module_adapter.h. / См. module_adapter.h. */
DVM_Provider *dvm_module_description_file(const void *bytes, size_t size)
{
    return dvm_readonly_image_file(bytes, size, STYXRPC_DIS_INFO_FILE);
}


typedef struct ModulePublication
{
    DVM_Provider *original; /* Owned fixed-root original file. */
    DVM_Provider *adapter; /* Owned exact local executable adapter. */
    DVM_Provider *profile; /* Optional owned interface grant. */
    unsigned long tag; /* Profile record tag. */
    unsigned long request_tag; /* Direct scalar request tag; zero for bytecode adapters. */
    DVM_ScalarFiles *files; /* Optional exact request and reply grants. */
    unsigned long reply_tag; /* Direct scalar result tag. */
} ModulePublication;


/* EN/RU: Return the original file's current metadata.
 * Вернуть текущие метаданные исходного файла. */
static FVM_Result publication_info(void *state, const char *path, FVM_FileInfo *out)
{
    ModulePublication *publication = state;
    return strcmp(path, ".") ? FVM_NOT_FOUND : dvm_provider_info(publication->original, ".", out);
}


/* EN/RU: Open the original for data reads only.
 * Открыть исходный файл только для чтения данных. */
static FVM_Result publication_open(void *state, const char *path, const char *mode, DVM_VfsHandle *out)
{
    ModulePublication *publication = state;
    if (strcmp(path, "."))
    {
        return FVM_NOT_FOUND;
    }
    return strcmp(mode, "r") ? FVM_ERROR : dvm_provider_open(publication->original, ".", mode, out);
}


/* EN/RU: Keep ordinary executable launch discovery on the original node.
 * Сохранить обычный поиск маршрута запуска на исходном узле. */
static struct DVM_LaunchAddress *publication_launch(void *state, const char *path)
{
    ModulePublication *publication = state;
    return strcmp(path, ".") ? NULL : dvm_provider_launch(publication->original, ".");
}


/* EN/RU: Release the retained original file and local adapter.
 * Освободить удерживаемые исходный файл и локальный адаптер. */
static void publication_destroy(void *state)
{
    ModulePublication *publication = state;
    dvm_provider_release(publication->original);
    dvm_provider_release(publication->adapter);
    dvm_provider_release(publication->profile);
    dvm_scalar_files_release(publication->files);
    free(publication);
}

/* EN/RU: Preserve the original's read/execute policy and deny write access.
 * Сохранить права чтения и исполнения исходного узла и запретить запись. */
static FVM_Result publication_access(void *state, const char *path, unsigned access)
{
    ModulePublication *publication = state;
    if (strcmp(path, "."))
    {
        return FVM_NOT_FOUND;
    }
    return (access & FVM_ACCESS_WRITE) ? FVM_ERROR :
        dvm_provider_access(publication->original, ".", access);
}

static const DVM_ProviderOps publication_ops = { /* Exact node with separate code and data views. */
    .info = publication_info, .open = publication_open, .destroy = publication_destroy,
    .access = publication_access
};


/* EN/RU: Capture the original before publication and retain the exact local adapter.
 * Захватить исходный файл до публикации и удержать точный локальный адаптер. */
static DVM_Provider *publish(DVM_Provider *original, DVM_Provider *adapter,
    DVM_Provider *profile, unsigned long tag, unsigned long request_tag, unsigned long reply_tag, DVM_ScalarFiles *files)
{
    if ((profile && (!tag || tag > UINT32_MAX)) || (adapter && adapter->ops != &factory) ||
        (!adapter && (!profile || !request_tag || request_tag > UINT32_MAX ||
            !reply_tag || reply_tag > UINT32_MAX)) ||
        !(dvm_provider_native_flags(original) & DVM_PROVIDER_CANCEL_PATH))
    {
        return NULL;
    }
    ModulePublication *publication = calloc(1, sizeof(*publication));
    if (!publication)
    {
        return NULL;
    }
    publication->original = dvm_provider_capture(original, ".");
    FVM_FileInfo info;
    if (!publication->original ||
        !(dvm_provider_native_flags(publication->original) & DVM_PROVIDER_CANCEL_PATH) ||
        dvm_provider_info(publication->original, ".", &info) != FVM_OK || info.directory ||
        !dvm_provider_retain(adapter))
    {
        publication_destroy(publication);
        return NULL;
    }
    publication->adapter = adapter;
    publication->request_tag = request_tag;
    publication->reply_tag = reply_tag;
    if (!dvm_scalar_files_retain(files))
    {
        publication_destroy(publication);
        return NULL;
    }
    publication->files = files;
    if (profile)
    {
        publication->profile = dvm_provider_capture(profile, ".");
        if (!(dvm_provider_native_flags(publication->profile) & DVM_PROVIDER_CANCEL_PATH))
        {
            publication_destroy(publication);
            return NULL;
        }
        publication->tag = tag;
    }
    unsigned flags = DVM_PROVIDER_CANCEL_PATH | DVM_PROVIDER_CANCEL_CAPTURE |
        (dvm_provider_native_flags(publication->original) & DVM_PROVIDER_CANCEL_LAUNCH);
    DVM_Provider *provider = dvm_provider_create_routed(&publication_ops, publication, NULL, 1,
        flags, publication_launch);
    if (!provider)
    {
        publication_destroy(publication);
    }
    return provider;
}


/* EN/RU: Publish a checked local bytecode adapter.
 * Опубликовать проверяемый локальный адаптер. */
DVM_Provider *dvm_module_publish_profile(DVM_Provider *original, DVM_Provider *adapter,
    DVM_Provider *profile, unsigned long tag)
{
    return publish(original, adapter, profile, tag, 0, 0, NULL);
}


/* EN/RU: Publish a direct scalar route with a required profile.
 * Опубликовать прямой скалярный маршрут с обязательным профилем. */
DVM_Provider *dvm_module_publish_scalar(DVM_Provider *original, DVM_Provider *profile,
    unsigned long profile_tag, unsigned long request_tag, unsigned long reply_tag)
{
    return publish(original, NULL, profile, profile_tag, request_tag, reply_tag, NULL);
}


/* EN/RU: Publish one route bound to exact files, independent of namespace aliases.
 * Опубликовать маршрут с точными файлами, независимо от имён VFS. */
DVM_Provider *dvm_module_publish_scalar_files(DVM_Provider *original, DVM_Provider *profile,
    unsigned long profile_tag, DVM_Provider *request, unsigned long request_tag,
    DVM_Provider *reply, unsigned long reply_tag)
{
    DVM_ScalarFiles *files = dvm_scalar_files(request, reply);
    DVM_Provider *provider = files ?
        publish(original, NULL, profile, profile_tag, request_tag, reply_tag, files) : NULL;
    dvm_scalar_files_release(files);
    return provider;
}


/* EN/RU: Retain the legacy publication form with no profile.
 * Сохранить прежнюю публикацию без профиля. */
DVM_Provider *dvm_module_publish(DVM_Provider *original, DVM_Provider *adapter)
{
    return dvm_module_publish_profile(original, adapter, NULL, 0);
}


/* EN/RU: Borrow the executable source from the selected exact native provider.
 * Заимствовать исполняемый источник выбранного точного нативного провайдера. */
DVM_Provider *dvm_module_adapter_source(DVM_Provider *provider, const char *relative, int *denied,
    DVM_Provider **profile, unsigned long *tag, unsigned long *request_tag, unsigned long *reply_tag, DVM_ScalarFiles **files)
{
    char suffix[DVM_NS_PATH_LIMIT];
    int blocked = 0;
    *denied = 0;
    *profile = NULL;
    *tag = 0;
    *request_tag = 0;
    *reply_tag = 0;
    *files = NULL;
    for (unsigned depth = 0; provider && relative && depth < 32; depth++)
    {
        if (!strcmp(relative, "."))
        {
            if (provider->ops == &publication_ops)
            {
                *denied = blocked;
                ModulePublication *publication = provider->state;
                *profile = publication->profile;
                *tag = publication->tag;
                *request_tag = publication->request_tag;
                *reply_tag = publication->reply_tag;
                *files = publication->files;
                return publication->adapter;
            }
            if (provider->ops == &factory)
            {
                *denied = blocked;
                return provider;
            }
        }
        int step = dvm_view_module_source(provider, relative, &provider, suffix);
        if (!step)
        {
            return NULL;
        }
        blocked |= step < 0;
        relative = suffix;
    }
    return NULL;
}
