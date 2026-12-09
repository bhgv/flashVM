/* Copyright (c) 2026 bhgv
 * EN: Fail closed if retained code reaches a CLI filesystem operation.
 * RU: Закрыть доступ, если сохранённый код вызовет файловую операцию CLI.
 */

#include <sys/stat.h>


/* EN: Refuse host path acquisition inside a compiler job.
 * RU: Отклонить открытие пути хоста во время сборки. */
int __wrap_open(const char *path, int flags, ...)
{
    (void)path;
    (void)flags;
    errno = EACCES;
    return -1;
}

int __wrap_open64(const char *, int, ...) __attribute__((alias("__wrap_open")));


/* EN: Refuse path acquisition relative to a host descriptor.
 * RU: Отклонить открытие пути относительно дескриптора хоста. */
int __wrap_openat(int parent, const char *path, int flags, ...)
{
    (void)parent;
    return __wrap_open(path, flags);
}

int __wrap_openat64(int, const char *, int, ...) __attribute__((alias("__wrap_openat")));


/* EN: Refuse creating an ordinary host file.
 * RU: Отклонить создание обычного файла на хосте. */
int __wrap_creat(const char *path, mode_t mode)
{
    (void)mode;
    return __wrap_open(path, 0);
}

int __wrap_creat64(const char *, mode_t) __attribute__((alias("__wrap_creat")));

int __wrap_mkdir(const char *, mode_t) __attribute__((alias("__wrap_creat")));


/* EN: Refuse allocating or removing a host pathname.
 * RU: Отклонить создание или удаление пути на хосте. */
int __wrap_mkstemp(char *path)
{
    return __wrap_open(path, 0);
}

int __wrap_mkstemp64(char *) __attribute__((alias("__wrap_mkstemp")));

int __wrap_remove(const char *path)
{
    return __wrap_open(path, 0);
}

int __wrap_unlink(const char *) __attribute__((alias("__wrap_remove")));


/* EN: Refuse a host rename, retaining only the in-memory outputs.
 * RU: Отклонить переименование на хосте. Результаты остаются в памяти. */
int __wrap_rename(const char *old, const char *newname)
{
    (void)newname;
    return __wrap_remove(old);
}


/* EN: Host descriptor metadata is unavailable to the compiler.
 * RU: Метаданные дескрипторов хоста недоступны компилятору. */
int __wrap_fstat(int fd, struct stat *info)
{
    (void)fd;
    (void)info;
    errno = EBADF;
    return -1;
}

int __wrap_fstat64(int fd, struct stat64 *info)
{
    (void)fd;
    (void)info;
    errno = EBADF;
    return -1;
}


/* EN: An embedded job has a logical source path supplied by its caller.
 * RU: Встроенное задание получает логический путь исходника от вызывающего. */
char *__wrap_getcwd(char *path, size_t size)
{
    (void)path;
    (void)size;
    errno = EACCES;
    return NULL;
}
