/* Copyright (c) 2026 bhgv
 * EN: Cancellable two-ended byte pipe for the ordinary Sys file interface.
 * RU: Двунаправленный байтовый канал Sys с отменяемым ожиданием.
 */
#ifndef DVM_BYTE_PIPE_H
#define DVM_BYTE_PIPE_H
#include "handle.h"


/* EN: Create two owned handles in empty slots. Return one on success or zero
 * without publishing anything. Each end reads bytes written to the other.
 * RU: Создать два собственных handle в пустых позициях. Вернуть один при
 * успехе или ноль без публикации. Каждый конец читает запись с другого конца. */
int dvm_byte_pipe(DVM_VfsHandle handles[2]);
#endif
