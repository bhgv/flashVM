/* Copyright (c) 2027 bhgv
 * EN: Lower scalar bytecode and receiver copies through the symbolic stack.
 * RU: Переводить скалярный байткод и копии получателей через символьный стек.
 */


/* EN: Fold stack shuffles and lower one checked word instruction.
 * RU: Свернуть перестановки стека и понизить одну проверенную целочисленную команду. */
bool lower_register_scalar(RegisterLowering &state, const Instruction &ins)
{
    RegisterLoop &loop = state.loop;
    const size_t depth = state.stack.size();
    if (!state.frame && !state.receiver_choices.empty() &&
        (ins.opcode == GetLocal || ins.opcode == SetLocal || ins.opcode == IncLocal ||
         ins.opcode == DecLocal || ins.opcode == IncLocalInt || ins.opcode == DecLocalInt) &&
        state.receiver_choices.find(ins.index) != state.receiver_choices.end())
    {
        return lower_receiver_local(state, ins);
    }
    switch (ins.opcode)
    {
    case Nop: case Label: case CoerceAny:
        return true;
    case GetLocal:
    {
        RegisterOperand operand;
        if (state.frame)
        {
            operand = state.frame->locals[ins.index];
            if (operand.word != NoRegisterValue)
            {
                operand.word = local_value(state, ins.index);
            }
            if (operand.receiver == NoRegisterValue && operand.word == NoRegisterValue)
            {
                return false;
            }
        }
        else if (string_formal(state, ins.index) || register_receiver_class(state.movie, state.method, ins.index) != FVM_AVM2_NO_CLASS)
        {
            operand.receiver = ins.index;
            operand.text = string_formal(state, ins.index);
        }
        else
        {
            operand.word = local_value(state, ins.index);
            if (operand.word == NoRegisterValue)
            {
                return false;
            }
        }
        state.stack.push_back(operand);
        return true;
    }
    case SetLocal:
        if (state.frame && depth && ins.index)
        {
            const RegisterOperand value = state.stack.back();
            if (value.word == NoRegisterValue)
            {
                state.frame->locals[ins.index] = value;
            }
            else
            {
                assign_local(state, ins.index, value.word);
            }
            state.stack.pop_back();
            return true;
        }
        if (state.frame || !register_scalar_operands(state, 1))
        {
            return false;
        }
        assign_local(state, ins.index, take(state));
        return true;
    case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
    {
        if (ins.literal.type != FVM_VALUE_NUMBER || ins.literal.metatable)
        {
            return false;
        }
        int32_t word;
        loop.binary64 = loop.binary64 || !register_word(ins.literal, word);
        state.stack.push_back(operation(loop, RegisterLiteral, NoRegisterValue, NoRegisterValue, 0, ins.literal.number));
        return true;
    }
    case IncLocalInt: case DecLocalInt: case IncLocal: case DecLocal:
    {
        const bool number = ins.opcode == IncLocal || ins.opcode == DecLocal;
        const bool increment = ins.opcode == IncLocal || ins.opcode == IncLocalInt;
        const size_t left = local_value(state, ins.index);
        if (left == NoRegisterValue)
        {
            return false;
        }
        const size_t right = operation(loop, RegisterLiteral, NoRegisterValue, NoRegisterValue, 0, 1);
        const RegisterOpcode kind = number ? (increment ? RegisterNumberAdd : RegisterNumberSubtract) :
            (increment ? RegisterAdd : RegisterSubtract);
        loop.binary64 = loop.binary64 || number;
        assign_local(state, ins.index, operation(loop, kind, left, right));
        return true;
    }
    case Increment: case Decrement: case IncrementInt: case DecrementInt:
        if (register_scalar_operands(state, 1))
        {
            const bool number = ins.opcode == Increment || ins.opcode == Decrement;
            const bool increment = ins.opcode == Increment || ins.opcode == IncrementInt;
            const size_t left = take(state);
            const size_t right = operation(loop, RegisterLiteral, NoRegisterValue, NoRegisterValue, 0, 1);
            const RegisterOpcode kind = number ? (increment ? RegisterNumberAdd : RegisterNumberSubtract) :
                (increment ? RegisterAdd : RegisterSubtract);
            loop.binary64 = loop.binary64 || number;
            state.stack.push_back(operation(loop, kind, left, right));
            return true;
        }
        return false;
    case Negate:
        if (register_scalar_operands(state, 1))
        {
            const size_t operand = take(state);
            loop.binary64 = true;
            state.stack.push_back(operation(loop, RegisterNumberNegate, operand));
            return true;
        }
        return false;
    case BitNot: case NegateInt:
        if (register_scalar_operands(state, 1))
        {
            const size_t operand = take(state);
            const RegisterOpcode kind = ins.opcode == BitNot ? RegisterNot : RegisterNegateWord;
            state.stack.push_back(operation(loop, kind, operand));
            return true;
        }
        return false;
    case Coerce:
        return depth && coerce_register_operand(state, state.stack.back(), static_cast<Type>(ins.index), ins.arguments);
    case Dup:
        if (depth)
        {
            const RegisterOperand value = state.stack.back();
            state.stack.push_back(value);
        }
        return depth != 0;
    case Swap:
        if (depth >= 2)
        {
            std::swap(state.stack[depth - 1], state.stack[depth - 2]);
        }
        return depth >= 2;
    case Pop:
        if (depth)
        {
            state.stack.pop_back();
        }
        return depth != 0;
    default:
        RegisterOpcode kind;
        if (!register_scalar_operands(state, 2) || !binary(ins.opcode, kind))
        {
            return false;
        }
        const size_t right = take(state);
        const size_t left = take(state);
        loop.binary64 = loop.binary64 || kind == RegisterShiftUnsigned || kind >= RegisterNumberAdd;
        state.stack.push_back(operation(loop, kind, left, right));
        return true;
    }
}
