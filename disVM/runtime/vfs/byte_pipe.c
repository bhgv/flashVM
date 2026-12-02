/* Copyright (c) 2026 bhgv
 * EN: Bounded byte streams with condition waits, EOF and exact write receipts.
 * RU: Ограниченные потоки байтов с ожиданием, EOF и точной длиной записи.
 */
#include "byte_pipe.h"
#include "cancel.h"
#include "channel_sync.h"
#include <stdlib.h>
#include <string.h>

#define PIPE_CAPACITY 16384U /* Buffered bytes in each direction. */

typedef struct Pipe Pipe; /* Shared backing store retained by each end. */


/* EN: Ring and liveness of a read end. Guarded by pipe's native mutex.
 * RU: Кольцо и состояние читающего конца под мьютексом pipe. */
typedef struct
{
    unsigned char bytes[PIPE_CAPACITY]; /* Private receive payload. */
    size_t head; /* Read offset modulo the buffer size. */
    size_t used; /* Available bytes, never beyond the capacity. */
    int open; /* One until this end's final descriptor is closed. */
    int id; /* Destination index for reads, peer index for writes. */
    Pipe *pipe; /* Lifetime retained by this end. */
} End;


/* EN: A pair of rings with a native condition shared by both ends.
 * RU: Два кольца с общей нативной условной переменной. */
struct Pipe
{
    FVM_PortSync *ready; /* Protects both rings; changes wake readers and writers. */
    unsigned refs; /* Ends plus outstanding cancellation callbacks. */
    End ends[2]; /* Fixed endpoints with independent cursors. */
};


/* EN: Release one native pipe reference, destroying it on the last release.
 * RU: Снять одну нативную ссылку, удалить канал при последней. */
static void release(void *state)
{
    Pipe *pipe = state;
    if (__atomic_sub_fetch(&pipe->refs, 1, __ATOMIC_ACQ_REL) == 0)
    {
        fvm_port_sync_destroy(pipe->ready);
        free(pipe);
    }
}


/* EN: Wake cancelled operations while the cancellation tap pins pipe.
 * RU: Разбудить отменённые операции, пока подписка удерживает pipe. */
static void wake(void *state)
{
    Pipe *pipe = state;
    fvm_port_sync_lock(pipe->ready);
    fvm_port_sync_signal_all(pipe->ready);
    fvm_port_sync_unlock(pipe->ready);
}


/* EN: Exchange a bounded prefix with the supplied end. write selects write
 * to the peer or read from this end. Report exact movement, EOF or cancellation.
 * RU: Передать ограниченный префикс через end. write выбирает запись в пару
 * либо чтение этого конца. Вернуть точное число переданных байтов, EOF или отмену. */
static void transfer(End *end, void *bytes, size_t size, int write, DVM_IoResult *result)
{
    Pipe *pipe = end->pipe;
    End *peer = &pipe->ends[1 - end->id];
    End *ring = write ? peer : end;
    DVM_Cancel *cancel = dvm_cancel_current();
    DVM_CancelTap *tap = NULL;
    *result = (DVM_IoResult){.status = FVM_OK, .flags = DVM_IO_PREFIX};
    if (!size)
    {
        return;
    }
    if (cancel)
    {
        __atomic_add_fetch(&pipe->refs, 1, __ATOMIC_RELAXED);
        tap = dvm_cancel_subscribe(cancel, wake, pipe, release);
        if (!tap)
        {
            release(pipe);
            result->status = FVM_OUT_OF_MEMORY;
            result->stop = DVM_IO_FAILURE;
            return;
        }
    }
    fvm_port_sync_lock(pipe->ready);
    size_t available = write ? PIPE_CAPACITY - ring->used : ring->used;
    while (!available && peer->open && !dvm_cancel_requested(cancel))
    {
        fvm_port_sync_wait(pipe->ready);
        available = write ? PIPE_CAPACITY - ring->used : ring->used;
    }
    if (dvm_cancel_requested(cancel))
    {
        result->status = FVM_ERROR;
        result->stop = DVM_IO_CANCELLED;
    }
    else if (write && !peer->open)
    {
        result->status = FVM_ERROR;
        result->stop = DVM_IO_FAILURE;
    }
    else if (!available)
    {
        result->stop = DVM_IO_EOF;
    }
    else
    {
        size_t position = write ? (ring->head + ring->used) % PIPE_CAPACITY : ring->head;
        size_t count = size < available ? size : available;
        size_t first = count < PIPE_CAPACITY - position ? count : PIPE_CAPACITY - position;
        if (write)
        {
            memcpy(ring->bytes + position, bytes, first);
            memcpy(ring->bytes, (const unsigned char *)bytes + first, count - first);
            ring->used += count;
        }
        else
        {
            memcpy(bytes, ring->bytes + position, first);
            memcpy((unsigned char *)bytes + first, ring->bytes, count - first);
            ring->head = (position + count) % PIPE_CAPACITY;
            ring->used -= count;
        }
        result->count = count;
        fvm_port_sync_signal_all(pipe->ready);
    }
    fvm_port_sync_unlock(pipe->ready);
    dvm_cancel_unsubscribe(tap);
}


/* EN/RU: Read into a borrowed output. / Читать в переданный output. */
static void read_pipe(void *end, void *bytes, size_t size, DVM_IoResult *result)
{
    transfer(end, bytes, size, 0, result);
}


/* EN/RU: Write a borrowed input. / Записать переданный input. */
static void write_pipe(void *end, const void *bytes, size_t size, DVM_IoResult *result)
{
    transfer(end, (void *)bytes, size, 1, result);
}


/* EN: Consume the end after its I/O completes. Readers drain its peer's data
 * before EOF; writers promptly fail once their destination closes.
 * RU: Закрыть конец после его I/O. Читатель получает данные пары до EOF,
 * запись в закрывшийся конец завершается ошибкой. */
static void close_pipe(void *state)
{
    End *end = state;
    Pipe *pipe = end->pipe;
    fvm_port_sync_lock(pipe->ready);
    end->open = 0;
    fvm_port_sync_signal_all(pipe->ready);
    fvm_port_sync_unlock(pipe->ready);
    release(pipe);
}

static const DVM_VfsOps operations = { /* Immutable pipe file callbacks. */
    .close = close_pipe,
    .read_chunk = read_pipe,
    .write_chunk = write_pipe,
};


/* EN/RU: See byte_pipe.h. / См. byte_pipe.h. */
int dvm_byte_pipe(DVM_VfsHandle handles[2])
{
    Pipe *pipe = calloc(1, sizeof(*pipe));
    if (!pipe || !(pipe->ready = fvm_port_sync_create()))
    {
        free(pipe);
        return 0;
    }
    pipe->refs = 2;
    for (int id = 0; id < 2; id++)
    {
        pipe->ends[id].id = id;
        pipe->ends[id].open = 1;
        pipe->ends[id].pipe = pipe;
        handles[id].ops = &operations;
        handles[id].state = &pipe->ends[id];
        handles[id].native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_CLOSE;
    }
    return 1;
}
