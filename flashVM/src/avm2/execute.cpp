/* Copyright (c) 2026 bhgv
 * EN: Execute verified ABC activations with shared FlashVM values and work accounting.
 * RU: Исполнять проверенные активации ABC с общими значениями и бюджетом FlashVM.
 */
#include "handlers.hpp"
#include "flashvm/exception.h"
#include "../avm1/encoding_constants.h"
#include "../core/numeric_words.hpp"
#include "../core/value_compare.hpp"
#include "../gc/background/background.h"
#include <limits>

namespace fvm_avm2
{


/* EN/RU: See activation.hpp. / См. activation.hpp. */
Activation::Activation(Script &script, Method &method, const FVM_Value *outer, size_t available, unsigned int depth)
    : script_(script), method_(method), outer_(outer), available_(available), depth_(depth), initial_receiver_(0), locals_(method.locals),
      local_roots_(script.context, locals_), operand_roots_(script.context, stack_), scope_roots_(script.context, scopes_)
{
    stack_.reserve(method.stack);
    scopes_.reserve(method.scopes);
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::numeric(const Instruction &ins)
{
    const Opcode opcode = ins.opcode;
    if (opcode == IncrementInt || opcode == DecrementInt)
    {
        FVM_Value &operand = stack_.back();
        const FVM_Result result = coerce(script_.context, operand, UIntType);
        if (result == FVM_OK)
        {
            const unsigned long word = static_cast<unsigned long>(operand.number);
            fvm_value_number(&operand, fvm_numeric_signed_word(opcode == IncrementInt ? word + 1 : word - 1));
        }
        return result;
    }
    FVM_Value &left = stack_[stack_.size() - 2];
    const FVM_Value &right = stack_.back();
    if (opcode == StrictEquals)
    {
        fvm_value_boolean(&left, fvm_values_strict_equal(left, right));
    }
    else if (opcode == AddInt || opcode == SubtractInt || opcode == MultiplyInt)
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
FVM_Result Activation::stack(const Instruction &ins)
{
    FVM_Value value;
    switch (ins.opcode)
    {
    case Nop:
    case Label:
    case CoerceAny:
        break;
    case PopScope:
        scopes_.pop_back();
        break;
    case PushScope:
        if (!script_.scope_receiver(stack_.back()))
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
        stack_.push_back(outer_ ? outer_[0] : scopes_[0]);
        break;
    case NewFunction:
        return new_function(ins);
    case NewActivation:
        return new_activation();
    case NewObject:
    case NewArray:
        return data_literal(ins);
    case GetPublicLate:
    case SetPublicLate:
        return late_property(ins);
    case GetOuterScope:
        stack_.push_back(outer_[ins.index]);
        break;
    case SetLocal:
        locals_[ins.index] = stack_.back();
        stack_.pop_back();
        break;
    default:
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::checkpoint(bool poll)
{
    const FVM_Result result = script_.work.step();
    return result == FVM_OK && poll ? fvm_gc_background_step(script_.context, 0) : result;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::convert(const Instruction &ins)
{
    if (ins.opcode == Not)
    {
        const FVM_Result result = coerce(script_.context, stack_.back(), BooleanType);
        if (result == FVM_OK)
        {
            fvm_value_boolean(&stack_.back(), !stack_.back().boolean);
        }
        return result;
    }
    if (ins.opcode == ConvertString)
    {
        return coerce(script_.context, stack_.back(), StringType, true);
    }
    if (ins.opcode == Coerce)
    {
        return coerce_linked(script_.movie, stack_.back(), static_cast<Type>(ins.index), ins.arguments);
    }
    size_t klass = ins.arguments;
    if (ins.opcode == IsTypeLate || ins.opcode == AsTypeLate)
    {
        klass = class_index(script_.movie, stack_.back());
        if (klass == FVM_AVM2_NO_CLASS)
        {
            return FVM_UNSUPPORTED;
        }
        stack_.pop_back();
    }
    FVM_Value &value = stack_.back();
    const bool compatible = is_subclass(script_.movie, instance(script_.movie, value).index, klass);
    if (ins.opcode == IsType || ins.opcode == IsTypeLate)
    {
        fvm_value_boolean(&value, compatible);
    }
    else if (!compatible)
    {
        default_value(ClassInstanceType, value);
    }
    return FVM_OK;
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::control(const Instruction &ins, Invocation &state)
{
    switch (ins.opcode)
    {
    case Jump:
        state.next = ins.index;
        return FVM_OK;
    case IfTrue:
    case IfFalse:
    {
        const FVM_Result result = coerce(script_.context, stack_.back(), BooleanType);
        if (result == FVM_OK)
        {
            state.condition = (stack_.back().boolean != 0) == (ins.opcode == IfTrue);
            if (state.condition)
            {
                state.next = ins.index;
            }
            stack_.pop_back();
        }
        return result;
    }
    case ReturnVoid:
        fvm_value_undefined(&state.result);
        state.returned = true;
        return FVM_OK;
    case ReturnValue:
    {
        const FVM_Result result = coerce_linked(script_.movie, stack_.back(), method_.result, method_.result_class);
        if (result == FVM_OK)
        {
            state.result = stack_.back();
            state.returned = true;
        }
        return result;
    }
    case Throw:
        return fvm_exception_raise(script_.context, &stack_.back());
    default:
        return FVM_ERROR;
    }
}


/* EN/RU: See activation.hpp. / См. activation.hpp. */
FVM_Result Activation::invoke(Script &script, size_t index, const FVM_Value &receiver, size_t count,
                             const FVM_Value *args, size_t available, unsigned int depth, FVM_Value &out,
                             const FVM_Value *outer)
{
    if (depth >= FVM_AVM1_MAX_SCRIPT_DEPTH || receiver.type == FVM_VALUE_NULL ||
        receiver.type == FVM_VALUE_UNDEFINED)
    {
        return FVM_ERROR;
    }
    Method &method = script.movie.methods[index];
    if (count < method.required || count > method.parameter_count || (!outer && method.outer > 1))
    {
        return FVM_ERROR;
    }
    const size_t slots = method.locals + method.stack + method.scopes;
    if (script.movie.state_bytes > available || sizeof(Activation) > available - script.movie.state_bytes ||
        slots > (available - script.movie.state_bytes - sizeof(Activation)) / sizeof(FVM_Value))
    {
        return FVM_OUT_OF_MEMORY;
    }
    available -= sizeof(Activation) + slots * sizeof(FVM_Value);
    const FVM_Value *enclosing = method.outer ? (outer ? outer : &script.global()) : 0;
    Activation activation(script, method, enclosing, available, depth);
    activation.initial_receiver_ = receiver.type == FVM_VALUE_OBJECT ? receiver.object : 0;
    activation.locals_[0] = receiver;
    for (size_t i = 0; i < method.parameter_count; ++i)
    {
        const Parameter &parameter = script.movie.parameters[method.parameters + i];
        FVM_Value &local = activation.locals_[i + 1];
        local = i < count ? args[i] : parameter.initial;
        const FVM_Result result = coerce_linked(script.movie, local, parameter.type, parameter.klass);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return activation.run(out);
}
}
