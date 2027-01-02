/* Copyright (c) 2026 bhgv
 * EN: Admit bounded native passages at rooted AVM2 debugger and worker boundaries.
 * RU: Допускать ограниченные машинные проходы на границах отладчика и потока AVM2.
 */
#ifndef FLASHVM_AVM2_REGISTER_CHECKPOINT_HPP
#define FLASHVM_AVM2_REGISTER_CHECKPOINT_HPP

#include "register_loop.hpp"
#define FVM_AVM2_REGISTER_POLL_WORK 4096UL /* Guest-work scheduling quantum for an observed native loop. */
#define FVM_AVM2_REGISTER_STACK_LIMIT 8U /* Largest live stack accepted by a resumed loop. */
#define FVM_AVM2_REGISTER_STACK_PLANS 4U /* Successful and rejected stack layouts retained per method. */
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS

namespace fvm_avm2
{


/* EN: Check whether this verified region can execute without skipping an active stop.
 * RU: Проверить, допускает ли проверенный участок исполнение без пропуска активной остановки. */
bool register_slice_allowed(const Invocation &state, const RegisterLoopHeader &header, size_t first);


/* [GC:] EN: Try a bounded loop passage over the restored operands in state.
 * A miss leaves the current ABC frame ready for ordinary dispatch.
 * RU: Попробовать ограниченный проход по восстановленным операндам state.
 * При отказе текущий кадр ABC готов к штатному исполнению. */
FVM_Result resume_register_stack(Invocation &state);


/* [GC:] EN: Admit a leaf that preserves the copied reference graph. Return
 * the current owner frame when arguments are borrowed from rooted homes.
 * RU: Допустить машинный блок, сохраняющий граф ссылок. Вернуть кадр
 * владельца, если аргументы заимствуются из удерживаемых слотов. */
const void *register_gc_frame(const Invocation &state, const RegisterLoopHeader &header);

/* [GC:] EN: Poll at an original instruction boundary after publishing the activation.
 * Arm a requested stop for the next ordinary instruction and return cancellation immediately.
 * RU: Опросить управление у исходной команды после публикации значений кадра.
 * Запланировать остановку на следующей штатной команде, немедленно вернуть отмену. */
FVM_Result register_slice_checkpoint(Invocation &state, size_t next, const void *frame);
}
#endif
#endif
