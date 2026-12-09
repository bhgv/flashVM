/* Copyright (c) 2026 bhgv
 * EN: Shared instruction helper ABI and rooted invocation used by AVM2 execution.
 * RU: Общий ABI обработчиков и удерживаемая активация для исполнения AVM2.
 */
#ifndef FVM_AVM2_HANDLERS_HPP
#define FVM_AVM2_HANDLERS_HPP
#include "activation.hpp"
#include "../jit/internal.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Borrow the live activation and its already rooted registers and stacks.
 * RU: Заимствовать активный кадр с уже укоренёнными регистрами и стеками. */
struct Invocation : FVM_JitInvocation
{
    Activation &activation;       /* Borrowed frame for the synchronous invocation. */
    const Instruction *operations;/* Start of the verified method. */
    size_t next;                   /* Next index for the interpreter. */


    /* EN: Prepare one invocation over frame and verified operations owned by owner.
     * RU: Подготовить вызов с frame и проверенными operations владельца owner. */
    Invocation(Activation &frame, FVM_Context *owner, const Instruction *instructions);
};


/* EN: Select the C ABI helper for an already verified opcode.
 * RU: Выбрать обработчик с ABI C для уже проверенной инструкции. */
FVM_JitStep instruction_handler(Opcode opcode);


/* EN: Lower a verified method of count operations through the existing native call-plan backend.
 * The caller owns code and must discard it on failure.
 * RU: Перенести count проверенных инструкций метода в план существующего нативного генератора.
 * code принадлежит вызывающей стороне и при ошибке отбрасывается. */
FVM_Result lower_native(const Instruction *operations, size_t count, FVM_JitCode &code);
}
#endif
