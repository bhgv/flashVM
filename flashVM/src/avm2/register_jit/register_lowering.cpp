/* Copyright (c) 2026 bhgv
 * EN: Lower scalar operations and local reads into explicit AVM2 register values.
 * RU: Переводить скалярные операции и чтение локальных переменных в явные регистры AVM2.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../core_members.hpp"
#include <algorithm>
namespace fvm_avm2
{
namespace
{
/* EN: Emit a definition and return its virtual register, or emit a store with no result.
 * RU: Выпустить определение и вернуть виртуальный регистр либо записать слот без результата. */
size_t operation(RegisterLoop &loop, RegisterOpcode opcode, size_t left = NoRegisterValue,
                 size_t right = NoRegisterValue, size_t home = 0, double literal = 0)
{
    const size_t output = opcode == RegisterWrite ? NoRegisterValue : loop.values++;
    const RegisterInstruction instruction = {opcode, output, left, right, home, literal};
    loop.instructions.push_back(instruction);
    return output;
}

/* EN: Obtain the unique scratch home of a verified local.
 * RU: Получить единственный временный слот проверенной локальной переменной. */
size_t find_home(RegisterLowering &state, size_t slot)
{
    size_t &index = state.by_local[slot];
    if (index == NoRegisterValue)
    {
        const RegisterHome home = {slot, false, false, false, LocalSource};
        index = state.loop.homes.size();
        state.loop.homes.push_back(home);
    }
    return index;
}

}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t register_read(RegisterLowering &state, size_t index)
{
    RegisterHome &home = state.loop.homes[index];
    home.read_before_write = home.read_before_write || !home.written;
    return operation(state.loop, RegisterRead, NoRegisterValue, NoRegisterValue, index);
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void register_write(RegisterLowering &state, size_t index, size_t word)
{
    state.loop.homes[index].written = true;
    operation(state.loop, RegisterWrite, word, NoRegisterValue, index);
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t register_coerce(RegisterLoop &loop, size_t value, Type type)
{
    if (type == IntType || type == UIntType)
    {
        loop.binary64 = loop.binary64 || type == UIntType;
        return operation(loop, type == IntType ? RegisterSignedWord : RegisterUnsignedWord, value);
    }
    loop.binary64 = loop.binary64 || type == NumberType;
    return value;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool register_scalar_operands(const RegisterLowering &state, size_t count)
{
    if (count > state.stack.size())
    {
        return false;
    }
    for (size_t i = state.stack.size() - count; i < state.stack.size(); ++i)
    {
        if (state.stack[i].word == NoRegisterValue)
        {
            return false;
        }
    }
    return true;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_math(RegisterLowering &state, const Instruction &ins)
{
    RegisterLoop &loop = state.loop;
    const size_t count = ins.arguments;
    if ((count != 1 && count != 2) || state.stack.size() != count + 1 ||
        state.stack[0].word != NoRegisterValue || state.stack[0].receiver != NoRegisterValue ||
        !register_scalar_operands(state, count))
    {
        return false;
    }
    const Property &binding = state.movie.properties[ins.index];
    if (!register_public_binding(state.movie, binding))
    {
        return false;
    }
    loop.unary = count == 1 ? unary_math(binding.member) : 0;
    loop.binary = count == 2 ? binary_math(binding.member) : 0;
    if (!loop.unary && !loop.binary)
    {
        return false;
    }
    const size_t left = state.stack[1].word;
    const size_t right = loop.binary ? state.stack[2].word : NoRegisterValue;
    loop.binary64 = true;
    state.stack.clear();
    const size_t result = operation(loop, RegisterMathCall, left, right);
    if (ins.opcode == CallProperty)
    {
        state.stack.push_back(result);
    }
    return true;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool register_char_call(const FVM_AVM2Movie &movie, const Instruction &ins)
{
    if (ins.opcode != CallProperty || ins.arguments > 1)
    {
        return false;
    }
    const Property &binding = movie.properties[ins.index];
    return core_name(binding.member, "charCodeAt") && register_public_binding(movie, binding);
}

namespace
{
/* EN: Reuse the read-only UTF-16 count for all length queries on this local.
 * RU: Переиспользовать число единиц UTF-16 для всех обращений к длине данного слота. */
size_t text_length(RegisterLowering &state, size_t slot)
{
    const fvm_detail::map<size_t, size_t>::iterator old = state.by_length.find(slot);
    if (old != state.by_length.end())
    {
        return register_read(state, old->second);
    }
    const RegisterHome home = {slot, true, false, false, LengthSource};
    const size_t index = state.loop.homes.size();
    state.loop.homes.push_back(home);
    state.by_length[slot] = index;
    return register_read(state, index);
}

/* EN: Reuse one borrowed view and count each typed character access.
 * RU: Переиспользовать один вид строки и учитывать каждое типизированное чтение символа. */
size_t text_character(RegisterLowering &state, size_t slot, size_t operand)
{
    RegisterLoop &loop = state.loop;
    const fvm_detail::map<size_t, size_t>::iterator old = state.by_text.find(slot);
    size_t index;
    if (old == state.by_text.end())
    {
        index = loop.texts.size();
        const RegisterText string = {slot, 0};
        loop.texts.push_back(string);
        state.by_text[slot] = index;
    }
    else
    {
        index = old->second;
    }
    ++loop.texts[index].reads;
    return operation(loop, RegisterAsciiChar, operand, NoRegisterValue, index);
}

/* EN: Identify a real formal declared as String before borrowing its local.
 * RU: Определить реальный параметр String перед заимствованием его слота. */
bool string_formal(const RegisterLowering &state, size_t slot)
{
    return slot && slot <= state.method.parameter_count &&
        state.movie.parameters[state.method.parameters + slot - 1].type == StringType;
}


/* EN: Recognize a simple numeric index before mutating the symbolic stack.
 * RU: Распознать простой числовой индекс до изменения символического стека. */
bool text_index(const RegisterLowering &state, size_t source, const Instruction &ins)
{
    switch (ins.opcode)
    {
    case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
        return ins.literal.type == FVM_VALUE_NUMBER && !ins.literal.metatable;
    case GetLocal:
        return ins.index != source && !string_formal(state, ins.index) &&
            register_receiver_class(state.movie, state.method, ins.index) == FVM_AVM2_NO_CLASS;
    default:
        return false;
    }
}
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t lower_register_text(RegisterLowering &state, const Instruction *operations, size_t available)
{
    if (available < 2 || operations[0].opcode != GetLocal)
    {
        return 0;
    }
    const size_t slot = operations[0].index;
    const Instruction &next = operations[1];
    if (next.opcode == GetProperty)
    {
        const Property &binding = state.movie.properties[next.index];
        /* EN: Infer String from a declared formal or a character read in this region.
         * Array and other length lookups keep their normal dispatch.
         * RU: Определить String по объявленному параметру или чтению символа на участке.
         * Длину Array и других объектов обслуживает обычный путь. */
        const bool string = string_formal(state, slot) || state.by_text.find(slot) != state.by_text.end();
        if (string && core_name(binding.member, "length") && register_public_binding(state.movie, binding))
        {
            state.loop.binary64 = true;
            state.stack.push_back(text_length(state, slot));
            return 2;
        }
    }
    if (register_char_call(state.movie, next) && !next.arguments)
    {
        state.loop.binary64 = true;
        const size_t zero = operation(state.loop, RegisterLiteral);
        state.stack.push_back(text_character(state, slot, zero));
        return 2;
    }
    if (available >= 3 && text_index(state, slot, next) && register_char_call(state.movie, operations[2]) &&
        operations[2].arguments == 1 && lower_register_scalar(state, next))
    {
        state.loop.binary64 = true;
        const size_t index = state.stack.back().word;
        state.stack.pop_back();
        state.stack.push_back(text_character(state, slot, index));
        return 3;
    }
    return 0;
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_borrowed_text(RegisterLowering &state, const Instruction &ins)
{
    const bool length = ins.opcode == GetProperty;
    if (!length && !register_char_call(state.movie, ins))
    {
        return false;
    }
    const size_t argc = length ? 0 : ins.arguments;
    if (state.stack.size() <= argc || !register_scalar_operands(state, argc))
    {
        return false;
    }
    const size_t base = state.stack.size() - argc - 1;
    const RegisterOperand string = state.stack[base];
    if (!string.text)
    {
        return false;
    }
    const Property &binding = state.movie.properties[ins.index];
    if (length && (!core_name(binding.member, "length") || !register_public_binding(state.movie, binding)))
    {
        return false;
    }
    RegisterLoop &loop = state.loop;
    loop.binary64 = true;
    const size_t index = argc ? state.stack.back().word :
        (length ? NoRegisterValue : operation(loop, RegisterLiteral));
    const size_t result = length ? text_length(state, string.receiver) : text_character(state, string.receiver, index);
    state.stack.resize(base);
    state.stack.push_back(result);
    return true;
}


namespace
{

/* EN: Read a local from the current real or inlined frame.
 * RU: Прочитать локальное значение из текущего реального или встроенного кадра. */
size_t local_value(RegisterLowering &state, size_t slot)
{
    if (!state.frame)
    {
        return register_read(state, find_home(state, slot));
    }
    const RegisterInlineFrame &frame = *state.frame;
    const size_t value = frame.locals[slot].word;
    if (value != NoRegisterValue && !frame.homes.empty() && frame.homes[slot] != NoRegisterValue)
    {
        return register_read(state, frame.homes[slot]);
    }
    return value;
}

/* EN: Write a local in the current real or inlined frame.
 * RU: Записать локальное значение в текущий реальный или встроенный кадр. */
void assign_local(RegisterLowering &state, size_t slot, size_t word)
{
    if (state.frame)
    {
        RegisterInlineFrame &frame = *state.frame;
        if (!frame.homes.empty() && frame.homes[slot] != NoRegisterValue)
        {
            register_write(state, frame.homes[slot], word);
        }
        frame.locals[slot] = RegisterOperand(word);
    }
    else
    {
        register_write(state, find_home(state, slot), word);
    }
}

/* EN: Consume the top symbolic stack position after verifying the depth.
 * RU: Снять верхнюю позицию символьного стека после проверки глубины. */
size_t take(RegisterLowering &state)
{
    const size_t word = state.stack.back().word;
    state.stack.pop_back();
    return word;
}

/* EN: Map scalar ABC arithmetic to exact Int32 or Number operations.
 * RU: Сопоставить скалярную арифметику ABC с точными операциями Int32 или Number. */
bool binary(Opcode opcode, RegisterOpcode &kind)
{
    switch (opcode)
    {
    case AddInt: kind = RegisterAdd; return true;
    case SubtractInt: kind = RegisterSubtract; return true;
    case MultiplyInt: kind = RegisterMultiply; return true;
    case BitAnd: kind = RegisterAnd; return true;
    case BitOr: kind = RegisterOr; return true;
    case BitXor: kind = RegisterXor; return true;
    case ShiftLeft: kind = RegisterShiftLeft; return true;
    case ShiftRight: kind = RegisterShiftRight; return true;
    case ShiftUnsigned: kind = RegisterShiftUnsigned; return true;
    case Add: kind = RegisterNumberAdd; return true;
    case Subtract: kind = RegisterNumberSubtract; return true;
    case Multiply: kind = RegisterNumberMultiply; return true;
    case Divide: kind = RegisterNumberDivide; return true;
    default: return false;
    }
}

}

/* EN: Fold stack shuffles and lower one checked word instruction.
 * RU: Свернуть перестановки стека и понизить одну проверенную целочисленную команду. */
bool lower_register_scalar(RegisterLowering &state, const Instruction &ins)
{
    RegisterLoop &loop = state.loop;
    const size_t depth = state.stack.size();
    switch (ins.opcode)
    {
    case Nop: case Label:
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

}
#endif
