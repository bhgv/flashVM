/* Copyright (c) 2026 bhgv
 * EN: Carry the rooted return operand through the shared action checkpoint.
 * RU: Передавать удерживаемый результат функции через общую границу действия.
 */
#ifndef FVM_AVM1_CHECKPOINT_INTERNAL_HPP
#define FVM_AVM1_CHECKPOINT_INTERNAL_HPP
#include "flashvm/execution.h"


/* [GC:] EN: returned borrows the top operand for an explicit Return only.
 * RU: returned заимствует верхний операнд только для явного Return. */
FVM_Result fvm_exec_checkpoint_debug(FVM_Context *, unsigned long units, unsigned long location,
    unsigned int flags, const FVM_Value *returned);

#endif
