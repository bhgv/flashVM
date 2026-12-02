/* Copyright (c) 2026 bhgv
 * EN: Write a native script report through the issuing task's numbered FD.
 * RU: Вывод отчёта скрипта через дескриптор вызвавшей задачи.
 */
#include "lib9.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "file_slots.h"
#include "launch_files.h"
#include "runtime_gc.h"
#include "vfs/native_wait.h"

extern FVM_Result dvm_runtime_write_stdio(int, const void *, size_t, size_t *, int *);


/* [GC:] EN: Borrow text from this owner. Pin stderr's current slot through
 * ordered writes outside the heap. Stop on closed streams or cancellation.
 * RU: Заимствовать text своего владельца. Удержать текущий слот stderr при
 * записи вне кучи. Остановиться при закрытии потока или отмене. */
void dvm_script_stderr(const char *text, size_t size)
{
    unsigned access = 0;
    int slot = dvm_launch_pin_current_file(2, &access);
    if (slot == -1 && !dvm_launch_file_hidden(2))
    {
        while (size)
        {
            size_t written;
            int released;
            if (dvm_runtime_write_stdio(2, text, size, &written, &released) != FVM_OK || !written)
            {
                return;
            }
            text += written;
            size -= written;
        }
        return;
    }
    if (slot < 0)
    {
        return;
    }
    DVM_VfsHandle *resource = dvm_runtime_resource(slot);
    DVM_FileGate *gate = dvm_runtime_file_gate(slot);
    while (size && (access & FVM_ACCESS_WRITE) && resource && gate)
    {
        DVM_FileTicket ticket;
        DVM_VfsWait *wait = NULL;
        int released = resource->native_flags & DVM_VFS_CANCEL_DATA ?
            dvm_vfs_gate_enter(gate, &ticket, &wait) : dvm_file_gate_try_release(gate, &ticket);
        if (released < 0)
        {
            break;
        }
        DVM_IoResult result = dvm_vfs_write_chunk(resource, text, size);
        dvm_file_gate_leave(gate, &ticket);
        int cancelled = dvm_vfs_wait_end(wait);
        dvm_runtime_gc_native_enter(released);
        if (cancelled || !(result.flags & DVM_IO_PREFIX) || !result.count || result.count > size)
        {
            break;
        }
        text += result.count;
        size -= result.count;
    }
    dvm_file_slots_drop_launch(slot);
}
