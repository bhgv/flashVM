/* Copyright (c) 2026 bhgv
 * EN: Install an already opened native handle as an ordinary guest file.
 * RU: Установка уже открытого native handle как обычного файла гостя.
 */
#ifndef DVM_PIPE_SYS_H
#define DVM_PIPE_SYS_H
#include "vfs/handle.h"


/* EN: Move a handle into the current process's file view with access bits.
 * Return the guest number, or -1 and leave ownership in handle on refusal.
 * RU: Перенести handle с правами access в таблицу текущего процесса.
 * Вернуть номер либо -1, при отказе владение остаётся в handle. */
int dvm_install_guest_file(DVM_VfsHandle *handle, unsigned access);
#endif
