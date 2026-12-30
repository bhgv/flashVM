/* Copyright (c) 2026 bhgv
 * EN: Select straight-line and single-entry branch regions inside an AVM2 method.
 * RU: Выбирать прямые участки и ветвления с одним входом внутри метода AVM2.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../core_members.hpp"
#include "register_checkpoint.hpp"
#include <algorithm>

namespace fvm_avm2
{
namespace
{


/* EN: Count alternate entries up to two, including handlers and switch edges.
 * RU: Считать альтернативные входы до двух, включая обработчики и ветви switch. */
void record_entry(unsigned char &count)
{
    if (count < 2)
    {
        ++count;
    }
}


/* EN: Record all control entries indexed by PC in the verified method.
 * RU: Записать все точки входа по номеру команды проверенного метода. */
void control_entries(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                     fvm_detail::vector<unsigned char> &entries)
{
    for (size_t i = method.handlers; i < method.handlers + method.handler_count; ++i)
    {
        record_entry(entries[movie.handlers[i].target]);
    }
    for (size_t i = 0; i < method.length; ++i)
    {
        const Instruction &ins = operations[i];
        if (ins.opcode == LookUpSwitch)
        {
            for (size_t j = ins.index; j < ins.index + ins.arguments; ++j)
            {
                record_entry(entries[movie.switch_targets[j]]);
            }
        }
        else if (is_relative_branch(ins.opcode))
        {
            record_entry(entries[ins.index]);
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

/* EN: Lower scalar operations and typed fields with the same checks as a register loop.
 * RU: Переводить скаляры и типизированные поля с теми же проверками, что в цикле. */
bool region_operation(RegisterLowering &state, const Instruction &ins)
{
    switch (ins.opcode)
    {
    case GetSlot: case SetSlot: case GetProperty: case SetProperty:
        return lower_register_field(state, ins);
    default:
        return lower_register_scalar(state, ins);
    }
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


/* EN: Recognize one forward branch with one or two arms. Reject alternate
 * entries into either arm, existing native gates, and nested branches.
 * RU: Распознать прямое ветвление с одной или двумя ветвями. Отклонить внешние входы
 * в обе ветви, уже выбранные машинные участки и вложенные переходы. */
size_t branch_join(const Instruction *operations, size_t branch, size_t length, size_t scan_left,
                   const fvm_detail::vector<unsigned char> &entries,
                   const fvm_detail::vector<RegisterLoopGate> &gates)
{
    const Instruction &ins = operations[branch];
    if (!is_relative_branch(ins.opcode) || ins.opcode == Jump || ins.index <= branch + 1 ||
        ins.index >= length)
    {
        return 0;
    }
    const size_t tail = ins.index - 1;
    const bool two_arms = operations[tail].opcode == Jump;
    const size_t join = two_arms ? operations[tail].index : ins.index;
    if ((two_arms && join <= ins.index) || join >= length || join - branch > scan_left)
    {
        return 0;
    }
    for (size_t pc = branch + 1; pc < join; ++pc)
    {
        const Opcode opcode = operations[pc].opcode;
        if (entries[pc] != (pc == ins.index ? 1 : 0) || gates[pc].exit ||
            (!(two_arms && pc == tail) && (is_relative_branch(opcode) || opcode == LookUpSwitch)))
        {
            return 0;
        }
    }
    return join;
}


/* EN: Extend an admitted field-branch shape through adjacent single-entry
 * branches so their field checks can be shared. Charge lookahead to scan_left
 * and bound the whole passage by the observed-work quantum.
 * RU: Продлить участок с полями через соседние ветвления с одним входом,
 * чтобы переиспользовать проверки. Учесть просмотр в scan_left и ограничить
 * весь участок квантом работы между контрольными точками. */
size_t adjacent_branches(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                         size_t first, size_t join, size_t &scan_left, fvm_detail::vector<size_t> &by_local,
                         const fvm_detail::vector<unsigned char> &entries,
                         const fvm_detail::vector<RegisterLoopGate> &gates)
{
    while (join + 1 < method.length && entries[join] == 1 && !gates[join].exit && scan_left)
    {
        RegisterLoop prefix = RegisterLoop();
        RegisterLowering probe(movie, method, prefix, by_local, scan_left);
        size_t branch = join;
        for (; branch + 1 < method.length && scan_left && branch - first < FVM_AVM2_REGISTER_POLL_WORK &&
             (branch == join || (!entries[branch] && !gates[branch].exit)); ++branch)
        {
            --scan_left;
            if (!region_operation(probe, operations[branch]))
            {
                break;
            }
        }
        reset_register_locals(prefix, by_local);
        if (branch == join || branch + 1 >= method.length || entries[branch] || gates[branch].exit ||
            branch - first >= FVM_AVM2_REGISTER_POLL_WORK)
        {
            break;
        }
        const size_t next = branch_join(operations, branch, method.length, scan_left, entries, gates);
        if (!next || next - first > FVM_AVM2_REGISTER_POLL_WORK)
        {
            break;
        }
        scan_left -= next - branch;
        join = next;
    }
    return join;
}


/* EN: Emit a branch ending at join. Index reads with moving keys carry
 * exact fallback points at stack-neutral ABC boundaries.
 * RU: Выпустить ветвление до join. Чтения с меняющимся ключом имеют
 * точные точки возврата на границах ABC с нейтральным стеком. */
bool emit_branch_region(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                        FVM_JitCode &parent, RegisterLoopGate &gate, fvm_detail::vector<size_t> &by_local,
                        size_t first, size_t join, size_t &scan_left, size_t &available_actions, size_t &code_left,
                        bool stored_predicate = false)
{
    if (join - first > scan_left)
    {
        return false;
    }
    scan_left -= join - first;
    RegisterLoop loop = RegisterLoop();
    loop.once = true;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    register_index_inputs(state, operations, first, join);
    const bool lowered = lower_register_flow(state, operations, first, join, stored_predicate);
    const bool guarded = loop.calls.empty() && loop.borrows.empty() &&
        loop.texts.empty() && !loop.inline_labels &&
        !loop.unary && !loop.binary && !loop.maximum_work.expression;
    if (lowered && guarded && (stored_predicate || !loop.fields.empty() || useful_region(loop)) && stable_register_inputs(state))
    {
        emit_register_region(state, parent, gate, first, join, available_actions, code_left);
    }
    reset_register_locals(loop, by_local);
    return gate.exit != 0;
}


/* EN: Identify a checked read whose result is assigned to a real local.
 * RU: Найти проверяемое чтение с присваиванием результата локальной переменной. */
bool staged_read(const Instruction *code, size_t first, size_t limit)
{
    return limit - first >= 4 && code[first].opcode == GetLocal &&
        code[first + 2].opcode == GetPublicLate && code[first + 3].opcode == SetLocal;
}


/* EN: Find the first indexed store after a read and scalar local operations
 * in a single-entry range. Charge the search to the ordinary scan budget.
 * RU: Найти первую индексную запись после чтения и скалярных операций
 * с локальными в участке с одним входом. Учесть поиск в обычном бюджете. */
size_t staged_end(const Instruction *code, size_t first, size_t limit,
                  const fvm_detail::vector<unsigned char> &entries,
                  const fvm_detail::vector<RegisterLoopGate> &gates, size_t &scan_left)
{
    for (size_t pc = first + 1; pc < limit && pc - first < FVM_AVM2_REGISTER_POLL_WORK && scan_left; ++pc)
    {
        --scan_left;
        if (entries[pc] || gates[pc].exit)
        {
            break;
        }
        const Opcode opcode = code[pc].opcode;
        if (opcode == SetPublicLate)
        {
            return pc + 1;
        }
        if ((!register_index_operand(opcode) || (opcode == GetPublicLate && pc != first + 2)) &&
            opcode != SetLocal)
        {
            break;
        }
    }
    return 0;
}


/* EN: Use a precise exit for a linear indexed update. The first read miss
 * charges no work; every local write precedes the final store check.
 * RU: Использовать точный выход для прямого индексного обновления. Отказ
 * первого чтения не списывает команды; все записи локальных предшествуют
 * последней проверке записи. */
bool emit_staged_update(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                        FVM_JitCode &parent, RegisterLoopGate &gate, fvm_detail::vector<size_t> &by_local,
                        size_t first, size_t end, size_t &scan_left, size_t &available_actions, size_t &code_left)
{
    RegisterLoop loop = RegisterLoop();
    loop.once = true;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    register_index_inputs(state, operations, first, end);
    if (lower_register_flow(state, operations, first, end) && loop.index_exits.size() == 2 &&
        loop.index_exits.front().pc == first && loop.instructions.back().opcode == RegisterIndexWrite &&
        loop.borrows.empty() && stable_register_inputs(state))
    {
        emit_register_region(state, parent, gate, first, end, available_actions, code_left);
    }
    reset_register_locals(loop, by_local);
    return gate.exit != 0;
}


/* EN: Match the compiler's compare, store and reload of a Boolean before
 * a forward conditional branch. The two operands must be independent loads.
 * RU: Найти сравнение, запись и загрузку Boolean перед прямым условным
 * переходом. Оба операнда должны загружаться независимо. */
bool materialized_branch(const Instruction *code, size_t first, size_t limit)
{
    if (limit - first < 6 || code[first + 3].opcode != SetLocal ||
        code[first + 4].opcode != GetLocal || code[first + 3].index != code[first + 4].index)
    {
        return false;
    }
    const Instruction &branch = code[first + 5];
    if ((branch.opcode != IfFalse && branch.opcode != IfTrue) || branch.index <= first + 6)
    {
        return false;
    }
    RegisterCondition condition;
    bool fused;
    return prepare_register_predicate(branch.opcode, code[first + 2].opcode, condition, fused) && fused;
}


/* EN: Compile a stored predicate and absorb an untargeted fallthrough jump
 * when the taken ABC successor is immediately after it. Charge the jump
 * only on the edge that executes it.
 * RU: Перевести сохранённое условие и следующий за ним Jump без внешних
 * входов, если цель условного перехода стоит сразу после Jump. Списать
 * Jump только на пути, который его выполняет. */
bool emit_materialized_branch(RegisterLowering &state, const Instruction *code, FVM_JitCode &parent,
                             fvm_detail::vector<RegisterLoopGate> &gates,
                             const fvm_detail::vector<unsigned char> &entries,
                             size_t first, size_t &available_actions, size_t &code_left)
{
    const size_t end = first + 6;
    for (size_t pc = first + 1; pc < end; ++pc)
    {
        if (entries[pc] || gates[pc].exit)
        {
            return false;
        }
    }
    RegisterBlock block = RegisterBlock();
    const Instruction &branch = code[end - 1];
    const bool bypass_jump = branch.index == end + 1 && code[end].opcode == Jump && code[end].index > end + 1 &&
        !entries[end] && !gates[end].exit;
    const Opcode opcode = bypass_jump ? (branch.opcode == IfTrue ? IfFalse : IfTrue) : branch.opcode;
    if (!lower_stored_predicate(state, code + first, opcode, block))
    {
        return false;
    }
    RegisterLoop &loop = state.loop;
    block.end = loop.instructions.size();
    block.next = block.taken = 1;
    block.work = end - first;
    block.resume_pc = static_cast<unsigned int>(bypass_jump ? code[end].index : branch.index);
    block.resume_jump = bypass_jump;
    loop.maximum_work.fixed = block.work + bypass_jump;
    loop.blocks.push_back(block);
    emit_register_region(state, parent, gates[first], first, end + bypass_jump, available_actions, code_left);
    return gates[first].exit != 0;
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
        if (scan_left >= 6 && materialized_branch(operations, first, method.length - 1))
        {
            const size_t branch = first + 5;
            const size_t join = branch_join(operations, branch, method.length, scan_left, entries, gates);
            if (join && join - first <= FVM_AVM2_REGISTER_POLL_WORK && join - first <= scan_left - 6)
            {
                bool single_entry = true;
                for (size_t pc = first + 1; pc <= branch; ++pc)
                {
                    if (entries[pc] || gates[pc].exit)
                    {
                        single_entry = false;
                        break;
                    }
                }
                if (single_entry && emit_branch_region(movie, method, operations, parent, gates[first], by_local,
                        first, join, scan_left, available_actions, code_left, true))
                {
                    first = join;
                    continue;
                }
            }
            scan_left -= 6;
            RegisterLoop predicate = RegisterLoop();
            predicate.once = true;
            RegisterLowering comparison(movie, method, predicate, by_local, scan_left);
            const bool emitted = emit_materialized_branch(comparison, operations, parent, gates, entries,
                                                          first, available_actions, code_left);
            reset_register_locals(predicate, by_local);
            if (emitted)
            {
                first = gates[first].exit;
                continue;
            }
        }
        if (staged_read(operations, first, method.length - 1))
        {
            const size_t update = staged_end(operations, first, method.length - 1, entries, gates, scan_left);
            if (update && emit_staged_update(movie, method, operations, parent, gates[first], by_local,
                    first, update, scan_left, available_actions, code_left))
            {
                first = update;
                continue;
            }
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
            if (end != first && state.stack.empty() && (staged_read(operations, end, method.length - 1) ||
                    materialized_branch(operations, end, method.length - 1)))
            {
                break;
            }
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
            else if (!region_operation(state, ins))
            {
                break;
            }
        }
        const bool exit_stack = state.stack.empty() || (state.stack.size() == 1 && register_scalar_operands(state, 1));
        const bool stable = stable_register_inputs(state);
        reset_register_locals(loop, by_local);
        const bool useful = math ? loop.unary || loop.binary :
            !loop.texts.empty() || (end - first >= 3 && (!loop.fields.empty() || useful_region(loop)));
        const size_t join = !math && end + 1 < method.length && (end == first || (!entries[end] && !gates[end].exit)) ?
            branch_join(operations, end, method.length, scan_left, entries, gates) : 0;
        if (join && !loop.fields.empty())
        {
            const size_t extended = adjacent_branches(movie, method, operations, first, join, scan_left, by_local, entries, gates);
            if (extended > join && extended - first + (join - first) <= scan_left &&
                emit_branch_region(movie, method, operations, parent, gates[first], by_local,
                    first, extended, scan_left, available_actions, code_left))
            {
                first = extended;
                continue;
            }
        }
        if (join && emit_branch_region(movie, method, operations, parent, gates[first], by_local,
            first, join, scan_left, available_actions, code_left))
        {
            first = join;
            continue;
        }
        if (stable && exit_stack && useful)
        {
            if (!state.stack.empty())
            {
                const RegisterHome output = {NoRegisterValue, false, false, false, LocalSource};
                loop.homes.push_back(output);
                register_write(state, loop.homes.size() - 1, state.stack.back().word);
            }
            loop.maximum_work.fixed = end - first;
            emit_register_region(state, parent, gates[first], first, end, available_actions, code_left);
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
    case ShiftLeft: case ShiftRight: case ShiftUnsigned: case BitNot:
    case Increment: case Decrement: case IncrementInt: case DecrementInt:
    case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
    case LessThan: case LessEqual: case GreaterThan: case GreaterEqual: case Equals: case StrictEquals:
        return true;
    case GetSlot: case SetSlot: case GetPublicLate: case SetPublicLate:
        return true;
    case GetProperty: case SetProperty:
        return register_public_binding(movie, movie.properties[ins.index]);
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
