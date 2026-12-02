/* Copyright (c) 2026 bhgv
 * EN: Hosted wait files for shell child completion, without a polling loop.
 * RU: Файлы wait для завершений дочерних процессов shell, без опроса.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "runqueue.h"
#include "child_wait.h"
#include "vfs/cancel.h"
#include <stdio.h>

#define WAIT_LIMIT 128U /* Maximum unread terminated children per parent. */


/* EN: A child owns this reserve until publishing it to the retained queue.
 * RU: До публикации в удерживаемую очередь резерв принадлежит ребёнку. */
struct DVM_ChildExit
{
    DVM_ChildExit *next;  /* Owned through the queue once published. */
    DVM_ChildWait *wait; /* Native parent pin while this record is reserved. */
    size_t size;         /* Exact extent of the returned wait record. */
    char text[ERRMAX + 64]; /* PID and plain exit status, terminated locally. */
};


/* EN: Single parent inbox, retained by its handles and active children.
 * RU: Очередь одного родителя, удерживается handle и живыми детьми. */
struct DVM_ChildWait
{
    FVM_PortSync *ready; /* Protects the queue and signals data/close/cancel. */
    DVM_ChildExit *head; /* Oldest unread record. */
    DVM_ChildExit *tail; /* Last unread record, borrowed from head or NULL. */
    unsigned references; /* Parent, granted handles and child reservation pins. */
    unsigned count; /* Queued records. */
    int lost; /* Overflow marker; next read diagnoses the loss before any data. */
    int closed; /* Parent retired; no new publication. */
};


/* EN: Consume an owned queue pin and free unread records on the last release.
 * RU: Снять одну ссылку; при последней освободить непрочитанные записи. */
static void release_wait(void *state)
{
    DVM_ChildWait *wait = state;
    if (__atomic_sub_fetch(&wait->references, 1, __ATOMIC_ACQ_REL) == 0)
    {
        while (wait->head)
        {
            DVM_ChildExit *record = wait->head;
            wait->head = record->next;
            free(record);
        }
        fvm_port_sync_destroy(wait->ready);
        free(wait);
    }
}


/* EN: Wake a native wait after cancellation. Callback state pins the queue.
 * RU: Разбудить ожидание после отмены. Обработчик удерживает очередь. */
static void wake(void *state)
{
    DVM_ChildWait *wait = state;
    fvm_port_sync_lock(wait->ready);
    fvm_port_sync_signal_all(wait->ready);
    fvm_port_sync_unlock(wait->ready);
}


/* EN: Read one complete wait record into bytes. Short or cancelled reads
 * leave it queued; empty open queues block outside managed admission.
 * RU: Прочитать одну запись в bytes. Малый буфер и отмена её не потребляют.
 * Пустая открытая очередь ждёт вне managed admission. */
static void read_wait(void *state, void *bytes, size_t size, DVM_IoResult *result)
{
    DVM_ChildWait *wait = state;
    DVM_Cancel *cancel = dvm_cancel_current();
    DVM_CancelTap *tap = NULL;
    *result = (DVM_IoResult){.status = FVM_OK, .flags = DVM_IO_PREFIX | DVM_IO_RECORD};
    if (!size)
    {
        return;
    }
    if (cancel)
    {
        __atomic_add_fetch(&wait->references, 1, __ATOMIC_RELAXED);
        tap = dvm_cancel_subscribe(cancel, wake, wait, release_wait);
        if (!tap)
        {
            release_wait(wait);
            result->status = FVM_OUT_OF_MEMORY;
            result->stop = DVM_IO_FAILURE;
            return;
        }
    }
    fvm_port_sync_lock(wait->ready);
    while (!wait->head && !wait->lost && !wait->closed && !dvm_cancel_requested(cancel))
    {
        fvm_port_sync_wait(wait->ready);
    }
    DVM_ChildExit *record = wait->head;
    if (dvm_cancel_requested(cancel))
    {
        result->status = FVM_ERROR;
        result->stop = DVM_IO_CANCELLED;
    }
    else if (wait->lost || (record && size < record->size))
    {
        wait->lost = 0;
        result->status = FVM_ERROR;
        result->stop = DVM_IO_FAILURE;
    }
    else if (record)
    {
        memcpy(bytes, record->text, record->size);
        result->count = record->size;
        wait->head = record->next;
        wait->count--;
        if (!wait->head)
        {
            wait->tail = NULL;
        }
        free(record);
    }
    else
    {
        result->stop = DVM_IO_EOF;
    }
    fvm_port_sync_unlock(wait->ready);
    dvm_cancel_unsubscribe(tap);
}

static const DVM_VfsOps operations = { /* Wait file carries one parent inbox. */
    .read_chunk = read_wait,
    .close = release_wait,
};


/* EN/RU: See child_wait.h. / См. child_wait.h. */
int dvm_child_wait_open(Prog *caller, const char *path, DVM_VfsHandle *handle)
{
    if (!caller)
    {
        return 0;
    }
    char name[64];
    snprintf(name, sizeof(name), "/prog/%d/wait", caller->pid);
    if (strcmp(path, name))
    {
        snprintf(name, sizeof(name), "#p/%d/wait", caller->pid);
        if (strcmp(path, name))
        {
            return 0;
        }
    }
    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)caller;
    DVM_ChildWait *wait = owner->child_wait;
    if (!wait)
    {
        wait = calloc(1, sizeof(*wait));
        if (!wait || !(wait->ready = fvm_port_sync_create()))
        {
            free(wait);
            return -1;
        }
        wait->references = 1;
        owner->child_wait = wait;
    }
    __atomic_add_fetch(&wait->references, 1, __ATOMIC_RELAXED);
    handle->ops = &operations;
    handle->state = wait;
    handle->native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_CLOSE;
    return 1;
}


/* EN/RU: See child_wait.h. / См. child_wait.h. */
int dvm_child_wait_inherit(Prog *child, Prog *parent)
{
    DVM_ChildWait *wait = parent && parent == currun() ? ((DVM_RuntimeProcess *)parent)->child_wait : NULL;
    if (!wait)
    {
        return 1;
    }
    DVM_ChildExit *record = calloc(1, sizeof(*record));
    if (!record)
    {
        return 0;
    }
    __atomic_add_fetch(&wait->references, 1, __ATOMIC_RELAXED);
    record->wait = wait;
    ((DVM_RuntimeProcess *)child)->child_exit = record;
    return 1;
}


/* EN/RU: See child_wait.h. / См. child_wait.h. */
void dvm_child_wait_release(Prog *process)
{
    DVM_RuntimeProcess *owner = (DVM_RuntimeProcess *)process;
    if (owner->child_wait)
    {
        DVM_ChildWait *wait = owner->child_wait;
        owner->child_wait = NULL;
        fvm_port_sync_lock(wait->ready);
        wait->closed = 1;
        fvm_port_sync_signal_all(wait->ready);
        fvm_port_sync_unlock(wait->ready);
        release_wait(wait);
    }
    if (owner->child_exit)
    {
        release_wait(owner->child_exit->wait);
        free(owner->child_exit);
        owner->child_exit = NULL;
    }
}


/* EN/RU: See child_wait.h. / См. child_wait.h. */
void dvm_child_wait_report(DVM_ChildExit *record, int pid, const char *status)
{
    if (!record)
    {
        return;
    }
    DVM_ChildWait *wait = record->wait;
    record->size = (size_t)snprintf(record->text, sizeof(record->text), "%d \"\":%.*s",
                                     pid, ERRMAX - 1, status);
    record->wait = NULL;
    fvm_port_sync_lock(wait->ready);
    if (!wait->closed)
    {
        if (wait->count == WAIT_LIMIT)
        {
            DVM_ChildExit *first = wait->head;
            wait->head = first->next;
            free(first);
            wait->count--;
            wait->lost = 1;
        }
        if (wait->tail)
        {
            wait->tail->next = record;
        }
        else
        {
            wait->head = record;
        }
        wait->tail = record;
        wait->count++;
        fvm_port_sync_signal_all(wait->ready);
        record = NULL;
    }
    fvm_port_sync_unlock(wait->ready);
    free(record);
    release_wait(wait);
}
