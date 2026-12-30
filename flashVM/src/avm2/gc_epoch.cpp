/* Copyright (c) 2026 bhgv
 * [GC:] EN: Fence publication of references while an AVM2 graph is in flight.
 * RU: Защитить публикацию ссылок, пока фоновые потоки работают с графом AVM2.
 */
#include "handlers.hpp"

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Recognize primitive inputs with callback-free numeric coercion.
 * RU: Распознать примитивы, числовое преобразование которых не вызывает скрипт. */
bool scalar(const FVM_Value &value)
{
    return !value.metatable && (value.type == FVM_VALUE_NUMBER || value.type == FVM_VALUE_BOOLEAN);
}
}


/* [GC:] EN/RU: See activation.hpp. / См. activation.hpp. */
bool Activation::preserves_gc_epoch(const Instruction &ins) const
{
    switch (ins.opcode)
    {
    case Nop: case Label: case Jump: case CoerceAny:
    case Pop: case Dup: case Swap: case PopScope:
    case GetLocal: case SetLocal: case Kill: case GetScopeObject:
    case GetSlot: case SetSlot: case GetGlobalSlot: case SetGlobalSlot:
        /* Slot handlers revoke certification before coercions or callbacks. */
    case PushNull: case PushUndefined: case PushTrue: case PushFalse: case PushNaN:
    case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble: case PushString:
        return true;
    case IfTrue: case IfFalse:
        return scalar(stack_.back());
    case NewObject:
        return !ins.arguments; /* The empty literal only publishes a rooted prototype. */
    default:
        break;
    }
    if (is_local_numeric(ins.opcode))
    {
        return scalar(locals_[ins.index]);
    }
    const unsigned int arity = is_relative_branch(ins.opcode) ? 2 : scalar_arity(ins.opcode);
    return arity && scalar(stack_.back()) && (arity == 1 || scalar(stack_[stack_.size() - 2]));
}


/* [GC:] EN/RU: See handlers.hpp. / См. handlers.hpp. */
Invocation::~Invocation()
{
    if (context->gc_background.frame == this)
    {
        context->gc_background.frame = 0;
    }
}


/* [GC:] EN/RU: See handlers.hpp. / См. handlers.hpp. */
const void *Invocation::gc_frame() const
{
    return !diagnostic && !context->worker && !context->execution_mode.breakpoint_probe ? this : 0;
}
}
