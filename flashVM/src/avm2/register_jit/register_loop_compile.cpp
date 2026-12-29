/* Copyright (c) 2026 bhgv
 * EN: Translate verified AVM2 operand-stack operations into explicit register definitions.
 * RU: Переводить операции проверенного стека AVM2 в явные определения регистров.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../core_members.hpp"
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
bool predicate(Opcode opcode, Opcode previous, RegisterCondition &condition, bool &fused)
{
    fused = false;
    if (opcode == IfTrue || opcode == IfFalse)
    {
        fused = previous == LessThan || previous == LessEqual || previous == GreaterThan ||
            previous == GreaterEqual || previous == Equals || previous == StrictEquals;
        if (!fused)
        {
            condition.predicate = opcode == IfTrue ? RegisterNonzero : RegisterZero;
            condition.unordered = opcode == IfFalse;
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
    condition.unordered = (opcode >= IfNotLessThan && opcode <= IfNotGreaterEqual) ||
        opcode == IfNotEqual || opcode == IfStrictNotEqual;
    RegisterPredicate &kind = condition.predicate;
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

}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_operation(RegisterLowering &state, const Instruction &ins)
{
    switch (ins.opcode)
    {
    case GetSlot: case SetSlot: case GetProperty: case SetProperty:
        return lower_register_field(state, ins);
    case CallProperty:
        return lower_register_call(state, ins);
    default:
        return lower_register_scalar(state, ins);
    }
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_block(RegisterLowering &state, const Instruction *operations, size_t first, size_t end,
                          bool branch, RegisterCondition &condition)
{
    bool fused = false;
    condition.left = condition.right = NoRegisterValue;
    if (branch && !predicate(operations[end].opcode, first < end ? operations[end - 1].opcode : Nop,
                             condition, fused))
    {
        return false;
    }
    const size_t limit = end - static_cast<size_t>(fused);
    for (size_t i = first; i < limit;)
    {
        const size_t consumed = limit - i >= 3 && operations[i + 2].opcode == GetPublicLate &&
            lower_register_dictionary(state, operations, i) ? 3 : lower_register_text(state, operations + i, limit - i);
        if (!consumed && !lower_register_operation(state, operations[i]))
        {
            return false;
        }
        i += consumed ? consumed : 1;
    }
    if (!branch)
    {
        return state.stack.empty();
    }
    const size_t arity = condition.predicate == RegisterNonzero || condition.predicate == RegisterZero ? 1 : 2;
    if (state.stack.size() != arity || !register_scalar_operands(state, arity))
    {
        return false;
    }
    condition.left = state.stack[0].word;
    if (arity == 2)
    {
        condition.right = state.stack.back().word;
    }
    state.stack.clear();
    return true;
}

namespace
{

/* EN: Keep every guarded receiver invariant across the entire graph.
 * RU: Сохранять неизменными всех проверенных получателей графа. */
bool stable_inputs(const RegisterLowering &state)
{
    const RegisterLoop &loop = state.loop;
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
    for (fvm_detail::map<size_t, size_t>::const_iterator i = state.by_length.begin(); i != state.by_length.end(); ++i)
    {
        const size_t home = state.by_local[i->first];
        if (home != NoRegisterValue && loop.homes[home].written)
        {
            return false;
        }
    }
    for (size_t i = 0; i < loop.texts.size(); ++i)
    {
        const size_t home = state.by_local[loop.texts[i].local];
        if (home != NoRegisterValue && loop.homes[home].written)
        {
            return false;
        }
    }
    return true;
}

/* EN: Select the original constant-work path for a linear body.
 * RU: Для линейного тела выбрать прежний путь с постоянным числом команд. */
bool body(const Instruction *operations, size_t first, size_t last, RegisterLowering &state)
{
    register_dictionary_inputs(state, operations, first, last);
    bool branching = operations[last].opcode == Jump;
    for (size_t i = first; !branching && i < last; ++i)
    {
        branching = is_relative_branch(operations[i].opcode);
    }
    RegisterLoop &loop = state.loop;
    const bool accepted = branching ? lower_register_flow(state, operations, first, last + 1) :
        lower_register_block(state, operations, first, last, true, loop.condition);
    if (!branching)
    {
        loop.maximum_work = last + 1 - first + loop.inline_work;
    }
    return accepted && (!branching || loop.texts.empty()) && !loop.homes.empty() &&
        register_dictionary_exits(loop) && stable_inputs(state);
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

/* EN: Own one emitted region and store the data needed by its guarded entry.
 * RU: Удержать выпущенный участок и записать данные, необходимые для проверок на входе. */
void emit_region(RegisterLoop &loop, FVM_JitCode &parent, RegisterLoopGate &gate,
                 size_t first, size_t exit, size_t &available_actions, size_t &code_left)
{
    if (loop.binary64)
    {
        assign_word_homes(loop);
    }
    const size_t child_index = parent.blocks.size();
    parent.blocks.push_back(FVM_JitBlock(0, first));
    FVM_JitCode *child = new FVM_JitCode;
    parent.blocks.back().code = child;
    RegisterLoopHeader header = {exit, loop.maximum_work, 0, loop.homes.size(), loop.binary64,
                                 loop.fields.size(), loop.calls.size(), loop.inline_work, loop.inline_slots,
                                 !loop.blocks.empty(), loop.once, loop.unary || loop.binary, loop.texts.size()};
    const bool emitted = loop.binary64 ? emit_number_loop(loop, *child, header.words, code_left) :
        emit_register_loop(loop, *child, header.words, code_left);
    if (!emitted)
    {
        delete child;
        parent.blocks.pop_back();
        return;
    }
    code_left -= child->bytes;
    --available_actions;
    const size_t homes = loop.homes.size() * sizeof(RegisterHome);
    const size_t fields = loop.fields.size() * sizeof(RegisterField);
    const size_t calls = loop.calls.size() * sizeof(RegisterCall);
    const size_t texts = loop.texts.size() * sizeof(RegisterText);
    child->source.resize(sizeof(header) + homes + fields + calls + texts);
    unsigned char *const source = child->source.begin();
    std::memcpy(source, &header, sizeof(header));
    if (homes)
    {
        std::memcpy(source + sizeof(header), loop.homes.begin(), homes);
    }
    if (fields)
    {
        std::memcpy(source + sizeof(header) + homes, loop.fields.begin(), fields);
    }
    if (calls)
    {
        std::memcpy(source + sizeof(header) + homes + fields, loop.calls.begin(), calls);
    }
    if (texts)
    {
        std::memcpy(source + sizeof(header) + homes + fields + calls, loop.texts.begin(), texts);
    }
    gate.exit = header.exit;
    gate.child = child_index;
}

/* EN: Clear only the scratch entries this candidate touched.
 * RU: Очистить только рабочие слоты, которыми пользовался участок. */
void reset_locals(const RegisterLoop &loop, fvm_detail::vector<size_t> &by_local)
{
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        if (loop.homes[i].source == LocalSource)
        {
            by_local[loop.homes[i].slot] = NoRegisterValue;
        }
    }
}

/* EN: Mark every alternate entry. The register leaf owns only the fallthrough between entries.
 * RU: Пометить все альтернативные входы. Регистровый участок выполняет только последовательный путь. */
void control_entries(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                     fvm_detail::vector<unsigned char> &entries)
{
    for (size_t i = method.handlers; i < method.handlers + method.handler_count; ++i)
    {
        entries[movie.handlers[i].target] = 1;
    }
    for (size_t i = 0; i < method.length; ++i)
    {
        const Instruction &ins = operations[i];
        if (ins.opcode == LookUpSwitch)
        {
            for (size_t j = ins.index; j < ins.index + ins.arguments; ++j)
            {
                entries[movie.switch_targets[j]] = 1;
            }
        }
        else if (is_relative_branch(ins.opcode))
        {
            entries[ins.index] = 1;
        }
    }
}

/* EN: A previous ordinary GetLex can leave Math among the rooted operands. Recheck its identity at entry.
 * RU: Предыдущая обычная GetLex может оставить Math в удерживаемых операндах. Проверить идентичность на входе. */
bool math_operand(const FVM_AVM2Movie &movie, const Instruction &previous)
{
    return previous.opcode == GetLex && core_name(movie.properties[previous.index].member, "Math");
}

/* EN: Prefer regions with arithmetic or a typed call over cheap isolated stack moves.
 * RU: Предпочитать участки с арифметикой или типизированным вызовом одиночным пересылкам стека. */
bool useful_region(const RegisterLoop &loop)
{
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        if (loop.instructions[i].opcode >= RegisterAdd)
        {
            return true;
        }
    }
    return false;
}

/* EN: String patterns may consume three adjacent instructions inside this entry.
 * RU: Шаблон чтения строки может объединить три соседние команды внутри этого входа. */
size_t text_window(size_t first, size_t end, size_t budget,
                   const fvm_detail::vector<unsigned char> &entries,
                   const fvm_detail::vector<RegisterLoopGate> &gates)
{
    const size_t maximum = std::min(std::min(end - first, budget), static_cast<size_t>(3));
    size_t count = 1;
    for (; count < maximum; ++count)
    {
        if (entries[first + count] || gates[first + count].exit)
        {
            break;
        }
    }
    return count;
}
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
void compile_register_loops(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                            FVM_JitCode &parent,
                            fvm_detail::vector<RegisterLoopGate> &gates, size_t available_actions)
{
    if (!available_actions || method.length < 3)
    {
        return;
    }
    size_t scan_left = FVM_JIT_MAX_ACTIONS;
    size_t code_left = FVM_JIT_MAX_CODE_BYTES;
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    // EN: Prefer the whole loop over an earlier conditional continue to the same header.
    // RU: Предпочесть целый цикл более раннему continue к тому же заголовку.
    for (size_t branch = method.length - 2; branch && available_actions && scan_left; --branch)
    {
        const Instruction &end = operations[branch];
        const size_t first = end.index;
        if (!is_relative_branch(end.opcode) || first >= branch || gates[first].exit)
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
        reset_locals(loop, by_local);
        if (accepted)
        {
            emit_region(loop, parent, gates[first], first, branch + 1, available_actions, code_left);
        }
    }
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
void compile_register_regions(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                              FVM_JitCode &parent, fvm_detail::vector<RegisterLoopGate> &gates, size_t available_actions)
{
    size_t code_left = FVM_JIT_MAX_CODE_BYTES - fvm_jit_retained_bytes(&parent);
    size_t scan_left = FVM_JIT_MAX_ACTIONS;
    fvm_detail::vector<unsigned char> entries(method.length);
    control_entries(movie, method, operations, entries);
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    size_t first = 0;
    while (first + 1 < method.length && available_actions && scan_left && code_left)
    {
        if (gates[first].exit)
        {
            first = gates[first].exit;
            continue;
        }
        RegisterLoop loop = RegisterLoop();
        loop.once = true;
        RegisterLowering state(movie, method, loop, by_local, scan_left);
        const bool math = first && math_operand(movie, operations[first - 1]);
        if (math)
        {
            state.stack.push_back(RegisterOperand());
        }
        size_t end = first;
        for (; end + 1 < method.length && scan_left &&
             (end == first || (!entries[end] && !gates[end].exit)); ++end)
        {
            const Instruction &ins = operations[end];
            const size_t text = ins.opcode == GetLocal ? lower_register_text(state, operations + end,
                text_window(end, method.length - 1, scan_left, entries, gates)) : 0;
            if (text)
            {
                scan_left -= text;
                end += text - 1;
                continue;
            }
            --scan_left;
            if (math && !loop.unary && !loop.binary && (ins.opcode == CallProperty || ins.opcode == CallPropVoid))
            {
                if (!lower_register_math(state, ins))
                {
                    break;
                }
            }
            else if (!lower_register_scalar(state, ins))
            {
                break;
            }
        }
        const bool exit_stack = state.stack.empty() || (state.stack.size() == 1 && register_scalar_operands(state, 1));
        const bool stable = stable_inputs(state);
        reset_locals(loop, by_local);
        const bool useful = math ? loop.unary || loop.binary :
            !loop.texts.empty() || (end - first >= 3 && useful_region(loop));
        if (stable && exit_stack && useful)
        {
            if (!state.stack.empty())
            {
                const RegisterHome output = {NoRegisterValue, false, false, false, LocalSource};
                loop.homes.push_back(output);
                register_write(state, loop.homes.size() - 1, state.stack.back().word);
            }
            loop.maximum_work = end - first;
            emit_region(loop, parent, gates[first], first, end, available_actions, code_left);
        }
        first = end > first ? end : first + 1;
    }
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool register_region_candidate(const FVM_AVM2Movie &movie, const Instruction &ins)
{
    switch (ins.opcode)
    {
    case Add: case Subtract: case Multiply: case Divide: case Negate:
    case AddInt: case SubtractInt: case MultiplyInt: case BitAnd: case BitOr: case BitXor:
    case Increment: case Decrement: case IncrementInt: case DecrementInt:
    case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
        return true;
    case GetLex:
        return math_operand(movie, ins);
    case CallProperty:
        return register_char_call(movie, ins);
    default:
        return false;
    }
}
}
#endif
