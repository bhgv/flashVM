/* Copyright (c) 2026 bhgv
 * EN: Translate verified AVM2 operand-stack operations into explicit register definitions.
 * RU: Переводить операции проверенного стека AVM2 в явные определения регистров.
 */
#include "register_loop.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace fvm_avm2
{

namespace
{

/* EN: Identify a canonical Number representing one signed word.
 * RU: Определить каноническое значение Number, представляющее знаковое слово. */
bool exact_word(double number, int32_t &word)
{
    if (!(number >= std::numeric_limits<int32_t>::min() && number <= std::numeric_limits<int32_t>::max()) ||
        (number == 0 && std::signbit(number)))
    {
        return false;
    }
    word = static_cast<int32_t>(number);
    return static_cast<double>(word) == number;
}
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool register_word(const FVM_Value &value, int32_t &word)
{
    return value.type == FVM_VALUE_NUMBER && !value.metatable && exact_word(value.number, word);
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool register_word_result(const RegisterInstruction &instruction)
{
    int32_t unused;
    return (instruction.opcode >= RegisterAdd && instruction.opcode <= RegisterSignedWord) ||
        (instruction.opcode == RegisterLiteral && exact_word(instruction.literal, unused));
}

namespace
{

/* EN: Gather stack positions and local-home identities while lowering a body.
 * RU: Собрать позиции стека и идентификаторы локальных слотов при переводе тела. */
struct Lowering
{
    RegisterLoop &loop;
    fvm_detail::vector<size_t> &by_local;
    fvm_detail::vector<size_t> stack;
};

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
size_t find_home(Lowering &state, size_t slot)
{
    size_t &index = state.by_local[slot];
    if (index == NoRegisterValue)
    {
        const RegisterHome home = {slot, false, false, false};
        index = state.loop.homes.size();
        state.loop.homes.push_back(home);
    }
    return index;
}

/* EN: Define the current word in a local, retaining an entry guard when it can be read first.
 * RU: Определить текущее слово локальной переменной, сохранив проверку входа при раннем чтении. */
size_t load_local(Lowering &state, size_t index)
{
    RegisterHome &home = state.loop.homes[index];
    home.read_before_write = home.read_before_write || !home.written;
    return operation(state.loop, RegisterRead, NoRegisterValue, NoRegisterValue, index);
}

/* EN: Write a scalar local home. / RU: Записать скалярное значение в локальный слот. */
void store_local(Lowering &state, size_t index, size_t word)
{
    state.loop.homes[index].written = true;
    operation(state.loop, RegisterWrite, word, NoRegisterValue, index);
}

/* EN: Consume the top symbolic stack position after verifying the depth.
 * RU: Снять верхнюю позицию символьного стека после проверки глубины. */
size_t take(Lowering &state)
{
    const size_t word = state.stack.back();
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
    case Add: kind = RegisterNumberAdd; return true;
    case Subtract: kind = RegisterNumberSubtract; return true;
    case Multiply: kind = RegisterNumberMultiply; return true;
    case Divide: kind = RegisterNumberDivide; return true;
    default: return false;
    }
}

/* EN: Fold stack shuffles and lower one checked word instruction.
 * RU: Свернуть перестановки стека и понизить одну проверенную целочисленную команду. */
bool lower(Lowering &state, const Instruction &ins)
{
    RegisterLoop &loop = state.loop;
    const size_t depth = state.stack.size();
    switch (ins.opcode)
    {
    case Nop: case Label:
        return true;
    case GetLocal:
        state.stack.push_back(load_local(state, find_home(state, ins.index)));
        return true;
    case SetLocal:
        if (depth)
        {
            store_local(state, find_home(state, ins.index), take(state));
        }
        return depth != 0;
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
        const size_t home = find_home(state, ins.index);
        const size_t left = load_local(state, home);
        const size_t right = operation(loop, RegisterLiteral, NoRegisterValue, NoRegisterValue, 0, 1);
        const RegisterOpcode kind = number ? (increment ? RegisterNumberAdd : RegisterNumberSubtract) :
            (increment ? RegisterAdd : RegisterSubtract);
        loop.binary64 = loop.binary64 || number;
        store_local(state, home, operation(loop, kind, left, right));
        return true;
    }
    case Increment: case Decrement: case IncrementInt: case DecrementInt:
        if (depth)
        {
            const bool number = ins.opcode == Increment || ins.opcode == Decrement;
            const bool increment = ins.opcode == Increment || ins.opcode == IncrementInt;
            const size_t left = take(state);
            const size_t right = operation(loop, RegisterLiteral, NoRegisterValue, NoRegisterValue, 0, 1);
            const RegisterOpcode kind = number ? (increment ? RegisterNumberAdd : RegisterNumberSubtract) :
                (increment ? RegisterAdd : RegisterSubtract);
            loop.binary64 = loop.binary64 || number;
            state.stack.push_back(operation(loop, kind, left, right));
        }
        return depth != 0;
    case Negate:
        if (depth)
        {
            const size_t operand = take(state);
            loop.binary64 = true;
            state.stack.push_back(operation(loop, RegisterNumberNegate, operand));
        }
        return depth != 0;
    case Coerce:
        if (depth && (ins.index == IntType || ins.index == UIntType))
        {
            const size_t operand = take(state);
            loop.binary64 = loop.binary64 || ins.index == UIntType;
            state.stack.push_back(operation(loop, ins.index == IntType ? RegisterSignedWord : RegisterUnsignedWord,
                                            operand));
            return true;
        }
        if (depth && ins.index == NumberType)
        {
            loop.binary64 = true;
            return true;
        }
        return false;
    case Dup:
        if (depth)
        {
            const size_t value = state.stack.back();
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
        if (depth < 2 || !binary(ins.opcode, kind))
        {
            return false;
        }
        const size_t right = take(state);
        const size_t left = take(state);
        loop.binary64 = loop.binary64 || kind >= RegisterNumberAdd;
        state.stack.push_back(operation(loop, kind, left, right));
        return true;
    }
}

/* EN: Normalize either a comparison branch or a compare followed by Boolean branching.
 * RU: Свести переход по сравнению или отдельному булеву результату к условию цикла. */
bool predicate(Opcode opcode, Opcode previous, RegisterLoop &loop, bool &fused)
{
    fused = false;
    if (opcode == IfTrue || opcode == IfFalse)
    {
        fused = previous == LessThan || previous == LessEqual || previous == GreaterThan ||
            previous == GreaterEqual || previous == Equals || previous == StrictEquals;
        if (!fused)
        {
            loop.predicate = opcode == IfTrue ? RegisterNonzero : RegisterZero;
            loop.unordered = opcode == IfFalse;
            return true;
        }
        switch (previous)
        {
        case LessThan: opcode = opcode == IfTrue ? IfLessThan : IfNotLessThan; break;
        case LessEqual: opcode = opcode == IfTrue ? IfLessEqual : IfNotLessEqual; break;
        case GreaterThan: opcode = opcode == IfTrue ? IfGreaterThan : IfNotGreaterThan; break;
        case GreaterEqual: opcode = opcode == IfTrue ? IfGreaterEqual : IfNotGreaterEqual; break;
        default: opcode = opcode == IfTrue ? IfEqual : IfNotEqual; break;
        }
    }
    loop.unordered = (opcode >= IfNotLessThan && opcode <= IfNotGreaterEqual) ||
        opcode == IfNotEqual || opcode == IfStrictNotEqual;
    RegisterPredicate &kind = loop.predicate;
    switch (opcode)
    {
    case IfLessThan: case IfNotGreaterEqual: kind = RegisterLess; return true;
    case IfLessEqual: case IfNotGreaterThan: kind = RegisterLessEqual; return true;
    case IfGreaterThan: case IfNotLessEqual: kind = RegisterGreater; return true;
    case IfGreaterEqual: case IfNotLessThan: kind = RegisterGreaterEqual; return true;
    case IfEqual: case IfStrictEqual: kind = RegisterEqual; return true;
    case IfNotEqual: case IfStrictNotEqual: kind = RegisterNotEqual; return true;
    default: return false;
    }
}

/* EN: Compile a closed, stack-neutral loop with numeric locals as its only mutable state.
 * RU: Собрать замкнутый цикл с нейтральным стеком и изменяемыми числовыми локальными значениями. */
bool body(const Instruction *operations, size_t first, size_t branch, Lowering &state)
{
    RegisterLoop &loop = state.loop;
    bool fused;
    if (!predicate(operations[branch].opcode, operations[branch - 1].opcode, loop, fused))
    {
        return false;
    }
    const size_t end = branch - static_cast<size_t>(fused);
    for (size_t i = first; i < end; ++i)
    {
        if (!lower(state, operations[i]))
        {
            return false;
        }
    }
    const bool two = loop.predicate != RegisterNonzero && loop.predicate != RegisterZero;
    if (state.stack.size() != (two ? 2u : 1u) || loop.homes.empty())
    {
        return false;
    }
    loop.right = two ? take(state) : NoRegisterValue;
    loop.left = take(state);
    return true;
}

/* EN: Keep locals in the word lane when a word operator updates them and every store is Int32.
 * RU: Оставить локальные значения в целочисленном пути при обновлении операцией Int32 и всех записях Int32. */
void assign_word_homes(RegisterLoop &loop)
{
    fvm_detail::vector<unsigned char> is_word(loop.values);
    fvm_detail::vector<unsigned char> word_operator(loop.values);
    fvm_detail::vector<unsigned char> word_update(loop.homes.size());
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        loop.homes[i].word = loop.homes[i].written;
    }
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        const RegisterInstruction &ins = loop.instructions[i];
        if (ins.opcode == RegisterWrite)
        {
            RegisterHome &home = loop.homes[ins.home];
            home.word = home.word && is_word[ins.left];
            word_update[ins.home] = word_update[ins.home] || word_operator[ins.left];
        }
        else
        {
            is_word[ins.output] = register_word_result(ins);
            word_operator[ins.output] = ins.opcode >= RegisterAdd && ins.opcode <= RegisterSignedWord;
        }
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        loop.homes[i].word = loop.homes[i].word && word_update[i];
    }
}
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
void compile_register_loops(const Method &method, const Instruction *operations, FVM_JitCode &parent,
                            fvm_detail::vector<RegisterLoopGate> &gates, size_t available_actions)
{
    if (!available_actions)
    {
        return;
    }
    size_t scan_left = FVM_JIT_MAX_ACTIONS;
    size_t code_left = FVM_JIT_MAX_CODE_BYTES;
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    for (size_t branch = 1; branch + 1 < method.length && available_actions && scan_left; ++branch)
    {
        const Instruction &end = operations[branch];
        const size_t first = end.index;
        if (!is_relative_branch(end.opcode) || end.opcode == Jump || first >= branch || gates[first].exit)
        {
            continue;
        }
        const size_t work = branch + 1 - first;
        if (work > scan_left)
        {
            continue;
        }
        scan_left -= work;
        RegisterLoop loop = RegisterLoop();
        Lowering state = {loop, by_local, fvm_detail::vector<size_t>()};
        const bool accepted = body(operations, first, branch, state);
        for (size_t i = 0; i < loop.homes.size(); ++i)
        {
            by_local[loop.homes[i].slot] = NoRegisterValue;
        }
        if (!accepted)
        {
            continue;
        }
        if (loop.binary64)
        {
            assign_word_homes(loop);
        }
        const size_t child_index = parent.blocks.size();
        parent.blocks.push_back(FVM_JitBlock(0, first));
        FVM_JitCode *child = new FVM_JitCode;
        parent.blocks.back().code = child;
        RegisterLoopHeader header = {branch + 1, work, 0, loop.homes.size(), loop.binary64};
        const bool emitted = loop.binary64 ? emit_number_loop(loop, *child, header.words, code_left) :
            emit_register_loop(loop, *child, header.words, code_left);
        if (!emitted)
        {
            delete child;
            parent.blocks.pop_back();
            continue;
        }
        code_left -= child->bytes;
        --available_actions;
        child->source.resize(sizeof(header) + loop.homes.size() * sizeof(RegisterHome));
        std::memcpy(child->source.begin(), &header, sizeof(header));
        std::memcpy(child->source.begin() + sizeof(header), loop.homes.begin(), loop.homes.size() * sizeof(RegisterHome));
        gates[first].exit = header.exit;
        gates[first].child = child_index;
    }
}
}
#endif
