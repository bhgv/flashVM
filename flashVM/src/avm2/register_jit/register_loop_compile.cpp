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

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool register_word(const FVM_Value &value, int32_t &word)
{
    if (value.type != FVM_VALUE_NUMBER || value.metatable ||
        !(value.number >= std::numeric_limits<int32_t>::min() && value.number <= std::numeric_limits<int32_t>::max()) ||
        (value.number == 0 && std::signbit(value.number)))
    {
        return false;
    }
    word = static_cast<int32_t>(value.number);
    return static_cast<double>(word) == value.number;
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
                 size_t right = NoRegisterValue, size_t home = 0, int32_t literal = 0)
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
        const RegisterHome home = {slot, false, false};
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

/* EN: Map scalar ABC operators whose exact result is an Int32.
 * RU: Сопоставить скалярные команды ABC с точным результатом Int32. */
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
        int32_t word;
        if (!register_word(ins.literal, word))
        {
            return false;
        }
        state.stack.push_back(operation(loop, RegisterLiteral, NoRegisterValue, NoRegisterValue, 0, word));
        return true;
    }
    case IncLocalInt: case DecLocalInt:
    {
        const size_t home = find_home(state, ins.index);
        const size_t left = load_local(state, home);
        const size_t right = operation(loop, RegisterLiteral, NoRegisterValue, NoRegisterValue, 0, 1);
        store_local(state, home, operation(loop, ins.opcode == IncLocalInt ? RegisterAdd : RegisterSubtract,
                                          left, right));
        return true;
    }
    case IncrementInt: case DecrementInt:
        if (depth)
        {
            const size_t left = take(state);
            const size_t right = operation(loop, RegisterLiteral, NoRegisterValue, NoRegisterValue, 0, 1);
            state.stack.push_back(operation(loop, ins.opcode == IncrementInt ? RegisterAdd : RegisterSubtract,
                                            left, right));
        }
        return depth != 0;
    case Coerce:
        return depth && ins.index == IntType;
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
        state.stack.push_back(operation(loop, kind, left, right));
        return true;
    }
}

/* EN: Normalize either a comparison branch or a compare followed by Boolean branching.
 * RU: Свести переход по сравнению или отдельному булеву результату к условию цикла. */
bool predicate(Opcode opcode, Opcode previous, RegisterPredicate &kind, bool &fused)
{
    fused = false;
    if (opcode == IfTrue || opcode == IfFalse)
    {
        fused = previous == LessThan || previous == LessEqual || previous == GreaterThan ||
            previous == GreaterEqual || previous == Equals || previous == StrictEquals;
        if (!fused)
        {
            kind = opcode == IfTrue ? RegisterNonzero : RegisterZero;
            return true;
        }
        switch (previous)
        {
        case LessThan: opcode = opcode == IfTrue ? IfLessThan : IfGreaterEqual; break;
        case LessEqual: opcode = opcode == IfTrue ? IfLessEqual : IfGreaterThan; break;
        case GreaterThan: opcode = opcode == IfTrue ? IfGreaterThan : IfLessEqual; break;
        case GreaterEqual: opcode = opcode == IfTrue ? IfGreaterEqual : IfLessThan; break;
        default: opcode = opcode == IfTrue ? IfEqual : IfNotEqual; break;
        }
    }
    switch (opcode)
    {
    case IfLessThan: kind = RegisterLess; return true;
    case IfLessEqual: kind = RegisterLessEqual; return true;
    case IfGreaterThan: kind = RegisterGreater; return true;
    case IfGreaterEqual: kind = RegisterGreaterEqual; return true;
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
    if (!predicate(operations[branch].opcode, operations[branch - 1].opcode, loop.predicate, fused))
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
        const size_t child_index = parent.blocks.size();
        parent.blocks.push_back(FVM_JitBlock(0, first));
        FVM_JitCode *child = new FVM_JitCode;
        parent.blocks.back().code = child;
        RegisterLoopHeader header = {branch + 1, work, 0, loop.homes.size()};
        if (!emit_register_loop(loop, *child, header.words, code_left))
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
