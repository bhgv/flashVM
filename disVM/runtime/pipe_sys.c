/* Copyright (c) 2026 bhgv
 * EN: Sys.pipe and Sys.dup over native file slots and process file views.
 * RU: Sys.pipe и Sys.dup через файловые слоты и таблицы процессов.
 */
#include "lib9.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "kernel.h"
#include "raise.h"
#include "sys_capture.h"
#include "shared_mapped.h"
#include "launch_files.h"
#include "pipe_sys.h"
#include "vfs/byte_pipe.h"
#include <stddef.h>

extern Type *TFD; /* [GC:] Hosted Sys.FD type initialized at native module registration. */


/* EN/RU: See pipe_sys.h. / См. pipe_sys.h. */
int dvm_install_guest_file(DVM_VfsHandle *handle, unsigned access)
{
    DVM_FileGate *gate = dvm_file_gate_create();
    DVM_CloseJob *close = gate ? dvm_close_prepare() : NULL;
    int number = close ? dvm_file_slots_reserve_masked(gate, close, dvm_launch_file_mask()) : -1;
    if (number < 0)
    {
        dvm_file_gate_destroy(gate);
        dvm_close_discard(close);
        kwerrstr("file handle quota exceeded");
        return -1;
    }
    dvm_file_slots_publish_resource(number, handle);
    dvm_launch_mark_guest_file(number, access);
    return number;
}


/* EN: Scratch state for one pipe transaction. Outputs stay private and rooted.
 * RU: Временное состояние одной операции pipe. Результаты приватны и укоренены. */
typedef struct
{
    Array *array;       /* [GC:] Borrowed destination from the rooted frame. */
    Sys_FD *objects[2]; /* [GC:] Owned FD wrappers until the final mapped copy. */
    int rooted;         /* Prefix admitted to the temporary root list. */
    WORD result;        /* Final Sys.pipe status, default -1. */
} PipeCall;


/* [GC:] EN: Allocate wrappers, install both native handles, then publish the
 * pair as one array span. Return one through kprotect even on resource refusal.
 * RU: Выделить обёртки, установить оба handle и опубликовать пару одним
 * массивом. Через kprotect вернуть один и при отказе ресурса. */
static int make_pipe(void *argument)
{
    PipeCall *job = argument;
    for (int index = 0; index < 2; index++)
    {
        job->objects[index] = H2D(Sys_FD *, heapz(TFD));
        job->objects[index]->fd = -1;
        ptradd(D2H(job->objects[index]));
        Setmark(D2H(job->objects[index]));
        job->rooted++;
    }
    DVM_VfsHandle handles[2] = {{0}};
    if (!dvm_byte_pipe(handles))
    {
        kwerrstr("cannot create byte pipe");
        return 1;
    }
    for (int index = 0; index < 2; index++)
    {
        int number = dvm_install_guest_file(&handles[index], FVM_ACCESS_READ | FVM_ACCESS_WRITE);
        if (number < 0)
        {
            dvm_vfs_close(&handles[0]);
            dvm_vfs_close(&handles[1]);
            return 1;
        }
        job->objects[index]->fd = number;
    }
    dvm_runtime_mapped_array_span(job->objects, job->array->data, job->array->t, 2);
    job->result = 0;
    return 1;
}


/* [GC:] EN: Validate the captured Sys.pipe frame and publish two FD refs
 * into the first two cells. Any abandoned wrapper closes its owned slot.
 * RU: Проверить кадр Sys.pipe и положить две ссылки FD в начало массива.
 * При отказе временные обёртки освобождают свои слоты. */
void Sys_pipe(void *frame)
{
    F_Sys_pipe call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Sys_pipe, ret), sizeof(*call.ret));
    dvm_sys_owner(&call.fds);
    if (call.fds == H || D2H(call.fds)->t != &Tarray || call.fds->len < 2 ||
        call.fds->t->size != sizeof(Sys_FD *) || call.fds->t->np != 1 || call.fds->t->map[0] != 0x80)
    {
        error(exType);
    }
    PipeCall job = {.array = call.fds, .objects = {H, H}, .result = -1};
    int returned = kprotect(make_pipe, &job);
    for (int index = 0; index < 2; index++)
    {
        if (index < job.rooted)
        {
            ptrdel(D2H(job.objects[index]));
        }
        destroy(job.objects[index]);
    }
    if (!returned)
    {
        krethrow();
    }
    dvm_sys_scalar_result(&job.result, call.ret, sizeof(job.result));
}


/* EN: Map a guest descriptor to another number without changing its cursor.
 * The captured frame provides exact checked numbers and a scalar result slot.
 * RU: Сопоставить дескриптор другому номеру с тем же курсором.
 * Кадр содержит проверенные номера и позицию результата. */
void Sys_dup(void *frame)
{
    F_Sys_dup call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Sys_dup, ret), sizeof(*call.ret));
    WORD result = -1;
    if (call.old >= 0 && call.old < DVM_LAUNCH_FD_COUNT &&
        call.new >= -1 && call.new < DVM_LAUNCH_FD_COUNT)
    {
        result = dvm_launch_dup_file((int)call.old, (int)call.new);
    }
    if (result < 0)
    {
        kwerrstr("cannot duplicate descriptor in the current file view");
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}


/* EN: Copy the logical name recorded when the pinned descriptor was opened.
 * Unnamed streams return nil. The captured frame owns the input during copy.
 * RU: Скопировать логическое имя из момента открытия дескриптора.
 * Безымянные потоки возвращают nil. Кадр держит вход на время копирования. */
void Sys_fd2path(void *frame)
{
    F_Sys_fd2path call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Sys_fd2path, ret), sizeof(*call.ret));
    dvm_sys_owner(&call.fd);
    dvm_sys_owner(call.ret);
    if (call.fd != H && D2H(call.fd)->t != TFD)
    {
        error(exType);
    }
    const char *path = call.fd == H ? NULL : dvm_file_slots_path(dvm_sys_fd_slot(call.fd));
    retstr((char *)path, call.ret);
}
