/* Copyright (c) 2026 bhgv
 * EN: Translate verified AVM2 operand-stack operations into explicit register definitions.
 * RU: Переводить операции проверенного стека AVM2 в явные определения регистров.
 */
#include "register_lowering.hpp"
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

/* EN: Compile a stack-neutral loop over checked scalar locals and instance fields.
 * RU: Собрать цикл с нейтральным стеком над проверенными скалярными значениями и полями. */
bool body(const Instruction *operations, size_t first, size_t branch, RegisterLowering &state)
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
        const Instruction &op = operations[i];
        const bool field = op.opcode == GetSlot || op.opcode == SetSlot ||
            op.opcode == GetProperty || op.opcode == SetProperty;
        if (!(field ? lower_register_field(state, op) : op.opcode == CallProperty ?
            lower_register_call(state, op) : lower_register_scalar(state, op)))
        {
            return false;
        }
    }
    const bool two = loop.predicate != RegisterNonzero && loop.predicate != RegisterZero;
    if (state.stack.size() != (two ? 2u : 1u) || !register_scalar_operands(state, state.stack.size()) ||
        loop.homes.empty())
    {
        return false;
    }
    loop.right = two ? state.stack.back().word : NoRegisterValue;
    loop.left = state.stack[0].word;
    for (size_t i = 0; i < loop.fields.size() + loop.calls.size(); ++i)
    {
        const size_t receiver = i < loop.fields.size() ? loop.fields[i].receiver :
            loop.calls[i - loop.fields.size()].receiver;
        const size_t home = state.by_local[receiver];
        if (home != NoRegisterValue && loop.homes[home].written)
        {
            return false;
        }
    }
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
void compile_register_loops(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                            FVM_JitCode &parent,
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
        RegisterLowering state(movie, method, loop, by_local, scan_left);
        const bool accepted = body(operations, first, branch, state);
        for (size_t i = 0; i < loop.homes.size(); ++i)
        {
            if (!loop.homes[i].field)
            {
                by_local[loop.homes[i].slot] = NoRegisterValue;
            }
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
        RegisterLoopHeader header = {branch + 1, work + loop.inline_work, 0, loop.homes.size(), loop.binary64,
                                     loop.fields.size(), loop.calls.size(), loop.inline_work, loop.inline_slots};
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
        const size_t homes = loop.homes.size() * sizeof(RegisterHome);
        const size_t fields = loop.fields.size() * sizeof(RegisterField);
        const size_t calls = loop.calls.size() * sizeof(RegisterCall);
        child->source.resize(sizeof(header) + homes + fields + calls);
        unsigned char *const source = child->source.begin();
        std::memcpy(source, &header, sizeof(header));
        std::memcpy(source + sizeof(header), loop.homes.begin(), homes);
        if (fields)
        {
            std::memcpy(source + sizeof(header) + homes, loop.fields.begin(), fields);
        }
        if (calls)
        {
            std::memcpy(source + sizeof(header) + homes + fields, loop.calls.begin(), calls);
        }
        gates[first].exit = header.exit;
        gates[first].child = child_index;
    }
}
}
#endif
