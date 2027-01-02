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


/* EN: Distinguish zero, one, two or additional control entries, including
 * handlers and switch targets.
 * RU: Различать ноль, один, два и больше входов, включая обработчики
 * и цели switch. */
void record_entry(unsigned char &count)
{
    if (count < 3)
    {
        ++count;
    }
}


/* EN: Record control entries and separately mark destinations of back edges
 * so a forward call graph can start at the entry used on every iteration.
 * RU: Записать точки входа и отдельно отметить цели обратных рёбер,
 * чтобы прямой граф вызовов начинался со входа каждой итерации. */
void control_entries(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                     fvm_detail::vector<unsigned char> &entries, fvm_detail::vector<unsigned char> &back_entries)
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
                const size_t target = movie.switch_targets[j];
                record_entry(entries[target]);
                if (target <= i)
                {
                    back_entries[target] = 1;
                }
            }
        }
        else if (is_relative_branch(ins.opcode))
        {
            record_entry(entries[ins.index]);
            if (ins.index <= i)
            {
                back_entries[ins.index] = 1;
            }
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


/* EN: Extend [first, join) through adjacent single-entry branches to share
 * local registers and field checks. Probe operations with movie, method and
 * by_local, and account for lookahead in scan_left. The entries and gates
 * bound the search, and the result stays within one observed-work quantum.
 * RU: Продлить [first, join) через соседние ветвления с одним входом для
 * общих регистров локальных и проверок полей. Использовать movie, method
 * и by_local при проверке команд, списать просмотр из scan_left. Ограничить
 * поиск по entries и gates, результат удержать в одном кванте работы. */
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


/* EN: Emit a branch ending at join. Explicit arms can include guarded
 * numeric callees within one work quantum. Index reads with moving keys
 * carry exact fallback points at stack-neutral ABC boundaries.
 * RU: Выпустить ветвление до join. Явные ветви могут содержать проверенные
 * числовые вызовы в пределах кванта работы. Чтения с меняющимся ключом
 * имеют точные точки возврата на границах ABC с нейтральным стеком. */
bool emit_branch_region(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                        FVM_JitCode &parent, RegisterLoopGate &gate, fvm_detail::vector<size_t> &by_local,
                        size_t first, size_t join, size_t &scan_left, size_t &available_actions, size_t &code_left,
                        bool stored_predicate = false, bool explicit_arms = false)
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
    const bool lowered = lower_register_flow(state, operations, first, join, stored_predicate, explicit_arms);
    const bool guarded = (loop.calls.empty() ? !loop.inline_labels :
        explicit_arms && loop.maximum_work.fixed <= FVM_AVM2_REGISTER_POLL_WORK) &&
        loop.borrows.empty() && loop.texts.empty() && !loop.unary && !loop.binary && !loop.maximum_work.expression;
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


#include "register_materialized_branch.inc"
#include "register_return_body.inc"
#include "register_forward_calls.inc"
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
void compile_register_regions(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                              FVM_JitCode &parent, fvm_detail::vector<RegisterLoopGate> &gates, size_t &available_actions)
{
    size_t code_left = FVM_JIT_MAX_CODE_BYTES - fvm_jit_retained_bytes(&parent);
    size_t scan_left = FVM_JIT_MAX_ACTIONS;
    fvm_detail::vector<unsigned char> entries(method.length), back_entries(method.length);
    control_entries(movie, method, operations, entries, back_entries);
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    if (emit_return_body(movie, method, operations, parent, gates, by_local, scan_left, available_actions, code_left))
    {
        return;
    }
    compile_forward_calls(movie, method, operations, parent, gates, back_entries, by_local, available_actions, code_left);
    size_t first = 0;
    while (first + 1 < method.length && available_actions && scan_left && code_left)
    {
        if (gates[first].exit)
        {
            first = gates[first].exit == method.length ? first + 1 : gates[first].exit;
            continue;
        }
        if (scan_left >= 6 && materialized_branch(operations, first, method.length - 1))
        {
            const size_t branch = first + 5;
            const bool isolated = isolated_predicate(first, entries, gates);
            size_t explicit_join = explicit_arm_join(operations, branch, method.length, scan_left, entries, gates);
            if (!explicit_join && isolated)
            {
                size_t probe_left = scan_left - 6;
                explicit_join = nested_arm_join(operations, first, method.length, probe_left, entries, gates);
                scan_left = probe_left + 6;
            }
            const size_t join = explicit_join ? explicit_join :
                branch_join(operations, branch, method.length, scan_left, entries, gates);
            if (join && join - first <= FVM_AVM2_REGISTER_POLL_WORK && join - first <= scan_left - 6 &&
                isolated)
            {
                if (explicit_join)
                {
                    /* EN: Reserve the short diamond and the predicate-only fallback.
                     * RU: Зарезервировать одну пару ветвей и выход на одно условие. */
                    const size_t reserve = join - first + 6;
                    size_t probe_left = scan_left - reserve;
                    const size_t extended = explicit_chain_end(operations, first, join, method.length,
                                                               probe_left, entries, gates);
                    const bool emitted = extended > join && extended - first <= probe_left &&
                        emit_branch_region(movie, method, operations, parent, gates[first], by_local,
                            first, extended, probe_left, available_actions, code_left, true, true);
                    scan_left = probe_left + reserve;
                    if (emitted)
                    {
                        first = extended;
                        continue;
                    }
                }
                size_t leaf_left = scan_left - 6;
                const bool emitted = emit_branch_region(movie, method, operations, parent, gates[first], by_local,
                    first, join, leaf_left, available_actions, code_left, true, explicit_join != 0);
                scan_left = leaf_left + 6;
                if (emitted)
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
        if (join && join - first <= scan_left)
        {
            /* EN: Keep enough scan budget to lower the original branch if the extension fails.
             * RU: Сохранить бюджет перевода исходной ветви на случай отказа расширения. */
            const size_t original_cost = join - first;
            size_t probe_left = scan_left - original_cost;
            const size_t extended = adjacent_branches(movie, method, operations, first, join, probe_left,
                                                      by_local, entries, gates);
            scan_left = probe_left + original_cost;
            if (extended > join && extended - first <= probe_left &&
                emit_branch_region(movie, method, operations, parent, gates[first], by_local,
                    first, extended, scan_left, available_actions, code_left))
            {
                first = extended;
                continue;
            }
            if (emit_branch_region(movie, method, operations, parent, gates[first], by_local,
                first, join, scan_left, available_actions, code_left))
            {
                first = join;
                continue;
            }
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

#include "register_region_candidates.inc"
}
#endif
