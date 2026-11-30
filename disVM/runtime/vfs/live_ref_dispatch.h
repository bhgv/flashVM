/* Copyright (c) 2026 bhgv
 * EN: Dispatch decoded field operands through the native ADT lease.
 * RU: Обращаться к разобранным полям через аренду нативного ADT.
 */
#ifndef DVM_LIVE_REF_DISPATCH_H
#define DVM_LIVE_REF_DISPATCH_H
#include "live_ref_proxy.h"

struct Inst; /* Stable bytecode before the VM advances PC. */


/* EN: Dispatch one exact live field instruction or return zero for local operands.
 * The borrowed handler executes once on typed private staging and may raise.
 * RU: Выполнить инструкцию точного живого поля либо вернуть ноль для локальных операндов.
 * Заимствованный обработчик исполняется один раз на частных типизированных данных. */
int dvm_live_ref_instruction(const struct Inst *pc, void (*handler)(void));
#endif
