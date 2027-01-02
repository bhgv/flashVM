/* Copyright (c) 2027 bhgv
 * EN: Expose Linux directory changes on a cancellable ordinary Dis descriptor.
 * RU: Выдавать изменения каталогов Linux через отменяемый дескриптор Dis.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1 /* Linux inotify and eventfd flags / Флаги Linux. */
#endif
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "kernel.h"
#include "runt.h"
#include "sys_capture.h"
#include "launch_files.h"
#include "pipe_sys.h"
#include "dirnotify_decl.h"
#include "dirnotify_table.h"
#include "filesystem_native.h"
#include "vfs/cancel.h"
#include "vfs/directory_internal.h"
#include <stddef.h>

#if defined(__linux__)
#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>
#include <unistd.h>


/* EN: Free the eventfd only after all cancellation callbacks retire.
 * RU: Закрыть eventfd только после выхода всех обработчиков отмены. */
static void free_interrupt(void *state)
{
    close(*(int *)state);
    free(state);
}


/* EN: Wake a borrowed cancellation eventfd. It remains open until unsubscribe.
 * RU: Разбудить заимствованный eventfd, который открыт до снятия подписки. */
static void notify_cancel(void *state)
{
    uint64_t one = 1;
    int fd = *(const int *)state;
    ssize_t status;
    do
    {
        status = write(fd, &one, sizeof(one));
    } while (status < 0 && errno == EINTR);
}


/* EN: Block on the kernel notification or the caller's cancel event. The
 * caller owns the stream and serializes reads. Return one copied invalidation.
 * RU: Ждать событие ядра либо отмену. Вызовы чтения сериализованы владельцем.
 * Выдать один скопированный признак изменения. */
static FVM_Result read_notification(void *state, void *bytes, size_t size, size_t *received)
{
    DVM_Cancel *cancel = dvm_cancel_current();
    *received = 0;
    if (!cancel || !size)
    {
        return FVM_ERROR;
    }
    int *interrupt = malloc(sizeof(*interrupt));
    if (!interrupt)
    {
        return FVM_OUT_OF_MEMORY;
    }
    int wake = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (wake < 0)
    {
        free(interrupt);
        return FVM_ERROR;
    }
    *interrupt = wake;
    DVM_CancelTap *tap = dvm_cancel_subscribe(cancel, notify_cancel, interrupt, free_interrupt);
    if (!tap)
    {
        free_interrupt(interrupt);
        return FVM_OUT_OF_MEMORY;
    }
    const int fd = *(const int *)state;
    struct pollfd waits[2] = {{fd, POLLIN, 0}, {wake, POLLIN, 0}};
    int status;
    do
    {
        status = poll(waits, 2, -1);
    } while (status < 0 && errno == EINTR && !dvm_cancel_requested(cancel));
    FVM_Result result = FVM_ERROR;
    if (status > 0 && (waits[0].revents & POLLIN) && !dvm_cancel_requested(cancel))
    {
        char events[8192];
        ssize_t count;
        do
        {
            count = read(fd, events, sizeof(events));
        } while (count < 0 && errno == EINTR);
        if (count > 0)
        {
            *(char *)bytes = '1';
            *received = 1;
            result = FVM_OK;
        }
    }
    dvm_cancel_unsubscribe(tap);
    return result;
}


/* EN: Consume the inotify stream after its last read retires.
 * RU: Закрыть поток inotify после завершения последнего чтения. */
static void close_notification(void *state)
{
    close(*(int *)state);
    free(state);
}


static const DVM_VfsOps notify_ops = {.read = read_notification, .close = close_notification}; /* No path operations. */


extern Type *TFD; /* [GC:] Type of native Dis descriptor wrappers. */


/* EN: Bind the watch to an open authorized directory, using its pinned
 * descriptor through procfs. Never resolve a guest path as an OS path.
 * RU: Привязать наблюдение к уже открытому каталогу через procfs.
 * Использовать закреплённый дескриптор, а не переоткрывать гостевой путь. */
static Sys_FD *open_watch(Sys_FD *folder)
{
    if (folder == H || D2H(folder)->t != TFD)
    {
        return H;
    }
    DVM_VfsHandle *resource = dvm_runtime_resource(dvm_sys_fd_slot(folder));
    FVM_PortDirectory *directory = dvm_vfs_directory(resource);
    if (!directory)
    {
        directory = dvm_directory_native(resource);
    }
    int native = fvm_fs_native_directory_fd(directory);
    if (native < 0)
    {
        return H;
    }
    Sys_FD *output = H2D(Sys_FD *, heapz(TFD));
    output->fd = -1;
    int *state = malloc(sizeof(*state));
    if (!state)
    {
        destroy(output);
        return H;
    }
    *state = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    char path[64];
    snprintf(path, sizeof(path), "/proc/self/fd/%d", native);
    if (*state < 0 || inotify_add_watch(*state, path, IN_ONLYDIR | IN_CREATE | IN_DELETE |
        IN_MOVED_FROM | IN_MOVED_TO | IN_CLOSE_WRITE | IN_ATTRIB | IN_DELETE_SELF | IN_MOVE_SELF | IN_UNMOUNT) < 0)
    {
        close_notification(state);
        destroy(output);
        return H;
    }
    DVM_VfsHandle handle = {.ops = &notify_ops, .state = state, .native_flags = DVM_VFS_CANCEL_DATA};
    output->fd = dvm_install_guest_file(&handle, FVM_ACCESS_READ);
    if (output->fd < 0)
    {
        dvm_vfs_close(&handle);
        destroy(output);
        return H;
    }
    return output;
}
#endif


/* [GC:] EN: Return an owner-local read descriptor or nil on unsupported input.
 * RU: Вернуть локальный файловый дескриптор для чтения либо nil при отказе. */
void Dirnotify_watch(void *frame)
{
    F_Dirnotify_watch call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Dirnotify_watch, ret), sizeof(*call.ret));
    Sys_FD *old = H;
    Sys_FD *result = H;
    dvm_sys_owner(&call.folder);
    dvm_sys_owner(call.ret);
    memmove(&old, call.ret, sizeof(old));
#if defined(__linux__)
    result = open_watch(call.folder);
#endif
    memmove(call.ret, &result, sizeof(result));
    destroy(old);
}


/* EN: Register the generated builtin table. RU: Зарегистрировать таблицу модуля. */
void dvm_dirnotify_initialize(void)
{
    builtinmod(Dirnotify_PATH, Dirnotifymodtab, Dirnotifymodlen);
}
