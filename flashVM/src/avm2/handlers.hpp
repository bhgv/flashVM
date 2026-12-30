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
class DebugFrame;


/* [GC:] EN: Borrow the live activation and its already rooted registers and stacks.
 * RU: Заимствовать активный кадр с уже укоренёнными регистрами и стеками. */
struct Invocation : FVM_JitInvocation
{
    Activation &activation;       /* Borrowed frame for the synchronous invocation. */
    const Instruction *operations;/* Start of the verified method. */
    DebugFrame *diagnostic;         /* Optional linked source and register frame. */
    size_t next;                   /* Next verified instruction or native continuation. */


    /* EN: Prepare one invocation over frame and verified operations owned by owner.
     * RU: Подготовить вызов с frame и проверенными operations владельца owner. */
    Invocation(Activation &frame, FVM_Context *owner, const Instruction *instructions);


    /* [GC:] EN: Revoke any certificate before destroying the rooted activation.
     * RU: Отозвать допуск перед уничтожением кадра с корнями. */
    ~Invocation();


    /* [GC:] EN: Identify this activation if no external poll can enter the VM.
     * RU: Вернуть идентификатор кадра, если нет входа через внешний опрос. */
    const void *gc_frame() const;
};


/* EN: Select the C ABI helper for an already verified opcode.
 * RU: Выбрать обработчик с ABI C для уже проверенной инструкции. */
FVM_JitStep instruction_handler(Opcode opcode);

}
#endif
