/* Copyright (c) 2026 bhgv
 * EN: Provide C ABI instruction adapters to the interpreter and native encoders.
 * RU: Предоставить адаптеры инструкций с ABI C интерпретатору и нативным генераторам.
 */
#include "handlers.hpp"
#include "debug_frame.hpp"
#include "../core/worker_context.h"
#include "../jit/mode_internal.hpp"
#include <new>

namespace fvm_avm2
{


/* EN/RU: See handlers.hpp. / См. handlers.hpp. */
Invocation::Invocation(Activation &frame, FVM_Context *owner, const Instruction *instructions)
    : FVM_JitInvocation(), activation(frame), operations(instructions), diagnostic(0), next(0)
{
    context = owner;
    fvm_value_undefined(&result);
}

namespace
{


/* EN: Invoke a stack or value operation on the current rooted activation.
 * RU: Выполнить операцию над стеком или значением в текущей активации. */
template<FVM_Result (Activation::*Operation)(const Instruction &)>
FVM_Result operate(Invocation &state, const Instruction &ins)
{
    return (state.activation.*Operation)(ins);
}


/* EN: Update the shared return, exception or branch state of this invocation.
 * RU: Обновить общие поля возврата, исключения или перехода текущего вызова. */
FVM_Result control(Invocation &state, const Instruction &ins)
{
    const FVM_Result result = state.activation.control(ins, state);
    /* EN: Worker control must be observed at a taken back edge and at function exit,
     * even between periodic instruction polls.
     * RU: Учитывать управление рабочим потоком на обратном переходе и при выходе
     * из функции, даже между периодическими проверками команд. */
    return result == FVM_OK && state.context->worker &&
        (state.returned || state.next <= static_cast<size_t>(&ins - state.operations)) ?
        fvm_worker_checkpoint(state.context, state.context->worker) : result;
}


/* EN: Run a verified operation at index. Contain exceptions before returning
 * to emitted code which has no C++ unwind information for this call.
 * RU: Выполнить проверенную операцию index. Не пропускать исключения
 * в машинный код без информации для раскрутки C++-стека. */
FVM_Result execute(FVM_JitInvocation *frame, unsigned int index,
                   FVM_Result (*operation)(Invocation &, const Instruction &))
{
    Invocation &state = *static_cast<Invocation *>(frame);
    try
    {
        const Instruction &ins = state.operations[index];
        state.next = (size_t)index + 1;
        if (state.diagnostic)
        {
            state.diagnostic->locate(ins);
        }
        const bool poll = (state.steps++ & FVM_JIT_POLL_MASK) == 0;
        FVM_Result result = state.activation.checkpoint(poll, poll ? state.gc_frame() : 0);
        if (result == FVM_OK && (state.diagnostic || (poll && state.context->execution_mode.breakpoint_probe)))
        {
            result = fvm_debug_breakpoint_poll(state.context, 0);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        if (state.context->gc_background.frame && !state.activation.preserves_gc_epoch(ins))
        {
            state.context->gc_background.frame = 0;
        }
        result = operation(state, ins);
        if (result == FVM_OK && state.returned && state.diagnostic)
        {
            result = fvm_debug_breakpoint_poll(state.context, &state.result);
            state.returned = result == FVM_OK;
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
}


/* EN: Adapt a verified register, scope or stack instruction at index in frame.
 * RU: Вызвать проверенную операцию index со стеком, областью или регистром frame. */
extern "C" FVM_Result fvm_abc_stack(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, operate<&Activation::stack>);
}


/* EN: Adapt a verified numeric instruction at index in frame.
 * RU: Вызвать проверенную числовую инструкцию index для frame. */
extern "C" FVM_Result fvm_abc_numeric(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, operate<&Activation::numeric>);
}


/* EN: Adapt a verified domain memory operation at index in frame.
 * RU: Вызвать проверенную операцию памяти домена index для frame. */
extern "C" FVM_Result fvm_abc_memory(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, operate<&Activation::memory>);
}


/* EN: Adapt the verified coercion instruction at index in frame.
 * RU: Вызвать проверенное преобразование index для frame. */
extern "C" FVM_Result fvm_abc_convert(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, operate<&Activation::convert>);
}


/* EN: Adapt a verified branch, return or throw at index in frame.
 * RU: Вызвать проверенный переход, возврат или исключение index для frame. */
extern "C" FVM_Result fvm_abc_control(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, control);
}


/* EN: Adapt a verified fixed slot access at index in frame.
 * RU: Вызвать проверенный доступ к фиксированному слоту index для frame. */
extern "C" FVM_Result fvm_abc_slot(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, operate<&Activation::fixed_slot>);
}


/* EN: Adapt a verified static property access at index in frame.
 * RU: Вызвать проверенный доступ к свойству index для frame. */
extern "C" FVM_Result fvm_abc_property(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, operate<&Activation::property>);
}


/* EN: Adapt a verified call or construction at index in frame.
 * RU: Выполнить проверенный вызов или создание объекта index для frame. */
extern "C" FVM_Result fvm_abc_call(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, operate<&Activation::call>);
}


/* EN: Adapt a verified class creation or super construction at index in frame.
 * RU: Выполнить проверенное создание класса или вызов базы index для frame. */
extern "C" FVM_Result fvm_abc_class(FVM_JitInvocation *frame, unsigned int index)
{
    return execute(frame, index, operate<&Activation::class_operation>);
}


/* EN/RU: See handlers.hpp. / См. handlers.hpp. */
FVM_JitStep instruction_handler(Opcode opcode)
{
    if (is_relative_branch(opcode))
    {
        return fvm_abc_control;
    }
    if (memory_arity(opcode))
    {
        return fvm_abc_memory;
    }
    if (scalar_arity(opcode) || is_local_numeric(opcode))
    {
        return fvm_abc_numeric;
    }
    switch (opcode)
    {
    case ReturnVoid:
    case ReturnValue:
    case Throw:
    case LookUpSwitch:
        return fvm_abc_control;
    case Not:
    case Coerce:
    case AsType:
    case AsTypeLate:
    case IsType:
    case IsTypeLate:
    case InstanceOf:
    case ConvertString:
    case ConvertObject:
        return fvm_abc_convert;
    case GetSlot:
    case SetSlot:
    case GetGlobalSlot:
    case SetGlobalSlot:
        return fvm_abc_slot;
    case FindPropStrict:
    case FindProperty:
    case FindDefinition:
    case GetLex:
    case DeleteProperty:
    case GetDescendants:
    case GetProperty:
    case SetProperty:
    case InitProperty:
    case GetSuper:
    case SetSuper:
        return fvm_abc_property;
    case CallPublicLate:
    case CallPublicLateVoid:
    case ApplyType:
    case Call:
    case Construct:
    case ConstructProp:
    case CallStatic:
    case CallProperty:
    case CallPropLex:
    case CallPropVoid:
    case CallSuper:
    case CallSuperVoid:
        return fvm_abc_call;
    case NewClass:
    case ConstructSuper:
        return fvm_abc_class;
    default:
        return fvm_abc_stack;
    }
}
}
