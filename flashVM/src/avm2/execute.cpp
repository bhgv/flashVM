/* Copyright (c) 2026 bhgv
 * EN: Execute verified ABC activations with shared FlashVM values and work accounting.
 * RU: Исполнять проверенные активации ABC с общими значениями и бюджетом FlashVM.
 */
#include "activation.hpp"
#include "../avm1/encoding_constants.h"
#include "../core/numeric_words.hpp"
#include <limits>

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
Activation::Activation(Script &script, const Method &method, size_t available, unsigned int depth)
    : script_(script), method_(method), available_(available), depth_(depth), locals_(method.locals),
      local_roots_(script.context, locals_), operand_roots_(script.context, stack_), scope_roots_(script.context, scopes_)
{
    stack_.reserve(method.stack);
    scopes_.reserve(method.scopes);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::numeric(Opcode opcode)
{
    FVM_Value &left = stack_[stack_.size() - 2];
    const FVM_Value &right = stack_.back();
    if (opcode == AddInt || opcode == SubtractInt || opcode == MultiplyInt)
    {
        FVM_Value a = left;
        FVM_Value b = right;
        FVM_Result result = coerce(script_.context, a, UIntType);
        if (result == FVM_OK)
        {
            result = coerce(script_.context, b, UIntType);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const unsigned long first = (unsigned long)a.number;
        const unsigned long second = (unsigned long)b.number;
        const unsigned long word = opcode == AddInt ? first + second :
            opcode == SubtractInt ? first - second : first * second;
        fvm_value_number(&left, fvm_numeric_signed_word(word));
    }
    else
    {
        if (left.type != FVM_VALUE_NUMBER || right.type != FVM_VALUE_NUMBER)
        {
            return FVM_UNSUPPORTED;
        }
        switch (opcode)
        {
        case Add:
            fvm_value_number(&left, left.number + right.number);
            break;
        case Subtract:
            fvm_value_number(&left, left.number - right.number);
            break;
        case Multiply:
            fvm_value_number(&left, left.number * right.number);
            break;
        default:
            fvm_value_boolean(&left, left.number < right.number);
            break;
        }
    }
    stack_.pop_back();
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::execute(const Instruction &ins, size_t &pc)
{
    FVM_Value value;
    FVM_Result result;
    switch (ins.opcode)
    {
    case Nop:
    case Label:
    case CoerceAny:
        break;
    case Jump:
        pc = ins.index;
        break;
    case IfTrue:
    case IfFalse:
        result = coerce(script_.context, stack_.back(), BooleanType);
        if (result != FVM_OK)
        {
            return result;
        }
        if ((stack_.back().boolean != 0) == (ins.opcode == IfTrue))
        {
            pc = ins.index;
        }
        stack_.pop_back();
        break;
    case PopScope:
        scopes_.pop_back();
        break;
    case PushScope:
        if (!script_.owns(stack_.back()))
        {
            return FVM_UNSUPPORTED;
        }
        scopes_.push_back(stack_.back());
        stack_.pop_back();
        break;
    case Pop:
        stack_.pop_back();
        break;
    case Dup:
        stack_.push_back(stack_.back());
        break;
    case Swap:
        value = stack_.back();
        stack_.back() = stack_[stack_.size() - 2];
        stack_[stack_.size() - 2] = value;
        break;
    case PushNull:
        default_value(ObjectType, value);
        stack_.push_back(value);
        break;
    case PushUndefined:
    case PushByte:
    case PushShort:
    case PushString:
    case PushInt:
    case PushUInt:
    case PushDouble:
        stack_.push_back(ins.literal);
        break;
    case PushTrue:
    case PushFalse:
        fvm_value_boolean(&value, ins.opcode == PushTrue);
        stack_.push_back(value);
        break;
    case PushNaN:
        default_value(NumberType, value);
        stack_.push_back(value);
        break;
    case GetLocal:
        stack_.push_back(locals_[ins.index]);
        break;
    case Kill:
        fvm_value_undefined(&locals_[ins.index]);
        break;
    case GetScopeObject:
        stack_.push_back(scopes_[ins.index]);
        break;
    case GetGlobalScope:
        stack_.push_back(method_.outer ? script_.global() : scopes_[0]);
        break;
    case GetOuterScope:
        stack_.push_back(script_.global());
        break;
    case SetLocal:
        locals_[ins.index] = stack_.back();
        stack_.pop_back();
        break;
    case Not:
        result = coerce(script_.context, stack_.back(), BooleanType);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_boolean(&stack_.back(), !stack_.back().boolean);
        break;
    case Coerce:
    case ConvertString:
        return coerce(script_.context, stack_.back(), (Type)ins.index, ins.opcode == ConvertString);
    case Add:
    case Subtract:
    case Multiply:
    case AddInt:
    case SubtractInt:
    case MultiplyInt:
    case LessThan:
        return numeric(ins.opcode);
    case GetSlot:
    case SetSlot:
    case GetGlobalSlot:
    case SetGlobalSlot:
        return fixed_slot(ins);
    case FindPropStrict:
    case FindProperty:
    case GetLex:
    case GetProperty:
    case SetProperty:
    case InitProperty:
        return property(ins);
    case Construct:
    case ConstructProp:
    case CallStatic:
    case CallProperty:
    case CallPropLex:
    case CallPropVoid:
        return call(ins);
    default:
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::invoke(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                             const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out)
{
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH || receiver.type == FVM_VALUE_NULL ||
        receiver.type == FVM_VALUE_UNDEFINED)
    {
        return FVM_ERROR;
    }
    const Method &method = script.movie.methods[index];
    if (count < method.required || count > method.parameter_count)
    {
        return FVM_ERROR;
    }
    const size_t slots = method.locals + method.stack + method.scopes;
    if (available < sizeof(Activation) || slots > (available - sizeof(Activation)) / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    available -= sizeof(Activation) + slots * sizeof(FVM_Value);
    Activation activation(script, method, available, depth);
    activation.locals_[0] = receiver;
    for (size_t i = 0; i < method.parameter_count; ++i)
    {
        const Parameter &parameter = script.movie.parameters[method.parameters + i];
        FVM_Value &local = activation.locals_[i + 1];
        local = i < count ? args[i] : parameter.initial;
        const FVM_Result result = coerce(script.context, local, parameter.type);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return activation.run(out);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::run(FVM_Value &out)
{
    const Instruction *code = script_.movie.instructions.begin() + method_.first;
    size_t pc = 0;
    for (;;)
    {
        FVM_Result result = script_.work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        const Instruction &ins = code[pc++];
        if (ins.opcode == ReturnVoid)
        {
            fvm_value_undefined(&out);
            return FVM_OK;
        }
        if (ins.opcode == ReturnValue)
        {
            result = coerce(script_.context, stack_.back(), method_.result);
            if (result == FVM_OK)
            {
                out = stack_.back();
            }
            return result;
        }
        result = execute(ins, pc);
        if (result != FVM_OK)
        {
            return result;
        }
    }
}
}
