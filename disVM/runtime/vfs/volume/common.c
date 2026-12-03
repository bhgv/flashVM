/* Copyright (c) 2026 bhgv
 * EN: Path, metadata and offset rules shared by local DisVM volumes.
 * RU: Общие правила путей, метаданных и смещений томов DisVM.
 */
#include "tree.h"
#include "vfs/cancel.h"
#include "flashvm/utf8.h"
#include <dlfcn.h>
#include <limits.h>
#include <string.h>


/* EN: Check the borrowed cancellation source of the current native call.
 * RU: Проверить заимствованный источник отмены текущего нативного вызова. */
int dvm_volume_cancelled(void)
{
    return dvm_cancel_requested(dvm_cancel_current());
}


/* EN: Normalize a borrowed container path into caller storage; reject escapes and invalid UTF-8.
 * RU: Нормализовать путь контейнера в буфер вызывающего; отклонить выход наружу и неверный UTF-8. */
int dvm_volume_path(const char *name, char path[DVM_NS_PATH_LIMIT])
{
    size_t used = 0;
    if (!name || !*name || *name == '/' || strchr(name, '\\') ||
        (((name[0] >= 'A' && name[0] <= 'Z') || (name[0] >= 'a' && name[0] <= 'z')) &&
         name[1] == ':') || fvm_utf8_validate(name, strlen(name), NULL) != FVM_UTF8_OK)
    {
        return 0;
    }
    while (*name)
    {
        size_t length = strcspn(name, "/");
        if (length == 2 && !memcmp(name, "..", 2))
        {
            return 0;
        }
        if (length && !(length == 1 && *name == '.'))
        {
            if (used + (used != 0) + length >= DVM_NS_PATH_LIMIT)
            {
                return 0;
            }
            if (used)
            {
                path[used++] = '/';
            }
            memcpy(path + used, name, length);
            used += length;
        }
        name += length;
        name += (*name == '/');
    }
    if (!used)
    {
        path[used++] = '.';
    }
    path[used] = '\0';
    return 1;
}


/* EN: Fill portable metadata from borrowed canonical name, numeric IDs and permissions.
 * RU: Заполнить переносимые метаданные каноническим именем, номерами и правами. */
void dvm_volume_info(FVM_FileInfo *info, const char *name, uint64_t identity, uint64_t size,
    uint64_t modified, unsigned mode, int directory)
{
    const char *base = strrchr(name, '/');
    *info = (FVM_FileInfo){0};
    strcpy(info->name, base ? base + 1 : name);
    info->length = (FVM_FileNumber64){size >> 32, size & UINT32_MAX};
    info->identity = (FVM_FileNumber64){identity >> 32, identity & UINT32_MAX};
    info->modified = (FVM_FileNumber64){modified >> 32, modified & UINT32_MAX};
    info->accessed = info->modified;
    info->mode = mode;
    info->directory = directory;
}


/* EN: Compute a valid native offset; preserve cursor and output on error.
 * RU: Вычислить допустимое смещение; при ошибке сохранить курсор и результат. */
FVM_Result dvm_volume_seek(long *cursor, uint64_t size, long offset, int origin, long *position)
{
    long base = 0;
    switch (origin)
    {
        case FVM_FILE_SEEK_START:
            break;
        case FVM_FILE_SEEK_CURRENT:
            base = *cursor;
            break;
        case FVM_FILE_SEEK_END:
            if (size > LONG_MAX)
            {
                return FVM_INVALID_ARGUMENT;
            }
            base = (long)size;
            break;
        default:
            return FVM_INVALID_ARGUMENT;
    }
    if (offset < -base || offset > LONG_MAX - base)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *position = *cursor = base + offset;
    return FVM_OK;
}


/* EN: Give runnable Dis modules execute permission, preserve archive/Git executable bits.
 * RU: Дать право запуска модулям Dis и учесть биты исполнения архива/Git. */
unsigned dvm_volume_mode(const char *path, unsigned mode, int directory, int writable)
{
    size_t length = strlen(path);
    int module = length >= 4 && !strcmp(path + length - 4, ".dis");
    return 0444 | (writable ? 0222 : 0) | (directory || module ? 0111 : mode & 0111);
}


/* EN: Open the first available compatible library from a borrowed NULL-terminated list.
 * RU: Открыть первую доступную совместимую библиотеку из списка с концом NULL. */
void *dvm_volume_library(const char *const *names)
{
    for (; *names; names++)
    {
        void *library = dlopen(*names, RTLD_NOW | RTLD_LOCAL);
        if (library)
        {
            return library;
        }
    }
    return NULL;
}


/* EN: Copy a required POSIX function symbol to the caller's typed pointer slot.
 * RU: Скопировать обязательный POSIX-символ в типизированный указатель вызывающего. */
int dvm_volume_symbol(void *library, const char *name, void *slot, size_t size)
{
    void *symbol = dlsym(library, name);
    if (!symbol || size != sizeof(symbol))
    {
        return 0;
    }
    memcpy(slot, &symbol, size);
    return 1;
}
