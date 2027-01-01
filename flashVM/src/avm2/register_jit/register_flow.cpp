/* Copyright (c) 2026 bhgv
 * EN: Lower stack-neutral basic blocks and determine the maximum work on an AVM2 loop path.
 * RU: Переводить базовые блоки с нейтральным стеком и считать максимальную работу на пути цикла AVM2.
 */
#include "register_lowering.hpp"
#include "register_inline_counted.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <algorithm>
#include <climits>

namespace fvm_avm2
{
namespace
{
/* EN: Identify block boundaries inside [first, limit]. Returning regions
 * prove any back edge before lowering. Ordinary loops repeat at first.
 * RU: Найти границы блоков в [first, limit]. На участке с возвратом доказать
 * обратные переходы до перевода. Обычные циклы повторяются с first. */
bool find_leaders(const Instruction *operations, size_t first, size_t limit, const RegisterLoop &loop,
                  fvm_detail::vector<size_t> &labels, fvm_detail::vector<size_t> &leaders, bool &repeats)
{
    labels[0] = 0;
    labels[limit - first] = 0;
    for (size_t i = first; i < limit; ++i)
    {
        const Instruction &ins = operations[i];
        if (is_relative_branch(ins.opcode))
        {
            const bool back = ins.index <= i;
            if (ins.index < first || ins.index > limit ||
                (back && !loop.returns && (loop.once || ins.index != first)))
            {
                return false;
            }
            repeats = repeats || back;
            labels[ins.index - first] = 0;
            labels[i + 1 - first] = 0;
        }
        else if (loop.returns && (ins.opcode == ReturnValue || ins.opcode == ReturnVoid))
        {
            labels[i + 1 - first] = 0;
        }
    }
    for (size_t i = 0; i < labels.size(); ++i)
    {
        if (labels[i] != NoRegisterValue)
        {
            labels[i] = leaders.size();
            leaders.push_back(first + i);
        }
    }
    return true;
}

/* EN: Identify the compiler's compare, save and reload preceding a conditional edge.
 * RU: Найти сравнение, сохранение и загрузку перед условным переходом компилятора. */
bool stored_predicate_at(const Instruction *code, size_t first, size_t end)
{
    return end - first >= 5 && code[end].index == end + 2 &&
        (code[end].opcode == IfTrue || code[end].opcode == IfFalse) &&
        code[end - 2].opcode == SetLocal && code[end - 1].opcode == GetLocal &&
        code[end - 2].index == code[end - 1].index;
}


#include "register_counted_flow.inc"


/* EN: Give home a zero-initialized Boolean flag with no AVM2 frame slot.
 * RU: Выделить для home нулевой флаг Boolean без слота кадра AVM2. */
void append_register_write_flag(RegisterLoop &loop, size_t home)
{
    const RegisterHome flag = {NoRegisterValue, false, false, false, BooleanSource};
    loop.homes.push_back(flag);
    loop.write_predicates[home] = static_cast<unsigned int>(loop.homes.size());
}


/* EN: Detect a sequence of four-block compiler diamonds. The simpler
 * analysis can use the predicate itself to guard one-arm writes.
 * RU: Узнать последовательность ветвлений по четыре блока. Для записи
 * с одной ветви простой анализ может использовать само условие. */
bool serial_explicit_blocks(const RegisterLoop &loop)
{
    if (loop.blocks.size() % 4)
    {
        return false;
    }
    for (size_t i = 0; i < loop.blocks.size(); i += 4)
    {
        const RegisterBlock *const blocks = loop.blocks.begin() + i;
        if (!blocks[0].boolean_cell || blocks[0].taken != i + 2 ||
            blocks[1].boolean_cell || blocks[1].taken != i + 3 ||
            blocks[2].boolean_cell || blocks[2].taken != i + 4 ||
            blocks[3].boolean_cell || blocks[3].taken != i + 4)
        {
            return false;
        }
    }
    return true;
}


/* EN: Admit callback-free scalar paths and bounded forward typed callees.
 * Stored Booleans must occupy slots distinct from numeric locals and invariant receivers.
 * RU: Допустить скалярные пути без обратных вызовов и прямые типизированные методы.
 * Boolean хранятся отдельно от числовых локальных и неизменяемых получателей. */
bool scalar_explicit_arms(const RegisterLowering &state)
{
    const RegisterLoop &loop = state.loop;
    if (!loop.fields.empty() || !loop.borrows.empty() || !loop.texts.empty() ||
        loop.indexed || !loop.inline_cycles.empty() || loop.unary || loop.binary)
    {
        return false;
    }
    fvm_detail::vector<unsigned char> receivers(loop.calls.empty() ? 0 : state.by_local.size());
    for (size_t i = 0; i < loop.calls.size(); ++i)
    {
        receivers[loop.calls[i].receiver] = 1;
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const RegisterHome &home = loop.homes[i];
        if (home.source == BooleanSource && (state.by_local[home.slot] != NoRegisterValue ||
            (!receivers.empty() && receivers[home.slot])))
        {
            return false;
        }
    }
    return true;
}


/* EN: Nested arms merge definitions at their verified successors.
 * RU: Вложенные ветви объединяют определения в проверенных преемниках. */
#include "register_nested_flow.inc"


/* EN: Detect a supported opcode that references the local at slot directly.
 * Receivers and keys of lowered fields, calls and indices are loaded by GetLocal.
 * RU: Найти поддерживаемую команду, которая обращается к локальной slot напрямую.
 * Получатели полей и вызовов, а также индексы загружаются через GetLocal. */
bool uses_local(const Instruction &ins, size_t slot)
{
    switch (ins.opcode)
    {
    case GetLocal: case SetLocal: case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
        return ins.index == slot;
    default:
        return false;
    }
}


const unsigned char TakenWrite = 1U;       /* The conditional branch reached its target. */
const unsigned char FallthroughWrite = 2U; /* The bypass jump entered the other arm. */


/* EN: Track definite assignment and the guards of incomplete assignments.
 * RU: Хранить признак обязательной записи и условия частичных записей. */
struct ExplicitLocal
{
    bool defined;          /* Written along every path so far. */
    unsigned char writes;  /* Arms of the current diamond that have already written. */
    size_t predicate;      /* One Boolean cell, zero for none, NoRegisterValue for several. */
    RegisterSource source; /* True or false guard for the last partial write. */
};


/* EN: Process loop block accesses in order. A zero arm is a common prefix.
 * Mark entry reads absent from both the incoming definitions and this arm.
 * RU: Разобрать обращения блока по порядку. Нулевое arm означает общий префикс.
 * Отметить входные чтения без записи на предшествующих путях и в этой ветви. */
void explicit_block(RegisterLoop &loop, size_t block, unsigned char arm,
                    fvm_detail::vector<ExplicitLocal> &locals)
{
    const size_t first = block ? loop.blocks[block - 1].end : 0;
    for (size_t pc = first; pc < loop.blocks[block].end; ++pc)
    {
        const RegisterInstruction &ins = loop.instructions[pc];
        if (ins.opcode == RegisterWrite && loop.homes[ins.home].source == LocalSource)
        {
            ExplicitLocal &local = locals[ins.home];
            local.defined = local.defined || !arm;
            local.writes |= arm;
        }
        else if (ins.opcode == RegisterRead && loop.homes[ins.home].source == LocalSource)
        {
            const ExplicitLocal &local = locals[ins.home];
            if (!local.defined && !(local.writes & arm))
            {
                loop.homes[ins.home].read_before_write = true;
            }
        }
    }
}


/* EN: Carry definite definitions through successive numeric branches. A
 * local written under multiple conditions gets a scratch flag set by the
 * writing blocks. A reused Boolean local publishes only its last cell.
 * RU: Передать обязательные определения по цепочке числовых ветвлений.
 * Для записи под разными условиями использовать временный флаг,
 * выставляемый пишущими блоками. Для повторно используемой булевой
 * локальной опубликовать только последнюю ячейку. */
void classify_explicit_arms(RegisterLowering &state)
{
    RegisterLoop &loop = state.loop;
    fvm_detail::vector<unsigned char> predicates(state.by_local.size());
    for (size_t i = loop.homes.size(); i; --i)
    {
        RegisterHome &home = loop.homes[i - 1];
        if (home.source == BooleanSource)
        {
            home.written = !predicates[home.slot];
            predicates[home.slot] = 1;
        }
    }
    fvm_detail::vector<ExplicitLocal> locals(loop.homes.size());
    for (size_t block = 0; block < loop.blocks.size(); block += 4)
    {
        explicit_block(loop, block, 0, locals);
        explicit_block(loop, block + 2, TakenWrite, locals);
        explicit_block(loop, block + 3, FallthroughWrite, locals);
        const RegisterBlock &predicate = loop.blocks[block];
        const unsigned char true_arm = predicate.inverted ? FallthroughWrite : TakenWrite;
        for (size_t i = 0; i < locals.size(); ++i)
        {
            ExplicitLocal &local = locals[i];
            local.defined = local.defined || local.writes == (TakenWrite | FallthroughWrite);
            if (!local.defined && local.writes)
            {
                local.predicate = local.predicate ? NoRegisterValue : predicate.boolean_cell;
                local.source = local.writes == true_arm ? TrueLocalSource : FalseLocalSource;
            }
            local.writes = 0;
        }
    }
    loop.write_predicates.resize(loop.homes.size());
    for (size_t i = 0; i < locals.size(); ++i)
    {
        const ExplicitLocal &local = locals[i];
        if (local.defined || !local.predicate)
        {
            continue;
        }
        if (local.predicate == NoRegisterValue)
        {
            loop.homes[i].source = TrueLocalSource;
            append_register_write_flag(loop, i);
        }
        else
        {
            loop.homes[i].source = local.source;
            loop.write_predicates[i] = static_cast<unsigned int>(local.predicate);
        }
    }
    loop.write_predicates.resize(loop.homes.size());
}
}

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_stored_predicate(RegisterLowering &state, const Instruction *code, Opcode opcode, RegisterBlock &block)
{
    bool fused;
    if (!prepare_register_predicate(opcode, code[2].opcode, block.condition, fused) || !fused ||
        !lower_register_scalar(state, code[0]) || !lower_register_scalar(state, code[1]) ||
        !take_register_branch(state, block.condition))
    {
        return false;
    }
    RegisterLoop &loop = state.loop;
    const RegisterHome output = {code[3].index, false, true, false, BooleanSource};
    loop.homes.push_back(output);
    block.boolean_cell = loop.homes.size();
    block.inverted = opcode == IfFalse;
    loop.binary64 = true;
    return true;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_block(RegisterLowering &state, const Instruction *operations, size_t first, size_t end,
                          bool branch, RegisterCondition &condition, Opcode terminal, size_t step)
{
    condition.left = condition.right = NoRegisterValue;
    size_t limit = end;
    if (branch && !prepare_register_branch(operations, first, end, limit, condition))
    {
        return false;
    }
    for (size_t pc = first; pc < limit;)
    {
        /* EN: Indexed reads have their own resume rules. / RU: Для индексов есть отдельные правила возврата. */
        const size_t indexed = state.loop.returns ? 0 : lower_register_index(state, operations, pc, limit);
        if (indexed == NoRegisterValue)
        {
            return false;
        }
        const size_t consumed = indexed || state.loop.returns ? indexed :
            lower_register_text(state, operations + pc, limit - pc);
        if (!consumed)
        {
            const Instruction *operation = operations + pc;
            Instruction counted;
            if (pc == step)
            {
                counted = *operation;
                counted.opcode = register_counted_step(counted.opcode);
                operation = &counted;
            }
            if (!lower_register_operation(state, *operation))
            {
                return false;
            }
        }
        pc += consumed ? consumed : 1;
    }
    return branch ? take_register_branch(state, condition) :
        terminal == Nop ? state.stack.empty() : lower_register_return(state, terminal);
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_return(RegisterLowering &state, Opcode terminal)
{
    const Type type = state.method.result;
    if (terminal == ReturnVoid)
    {
        return state.stack.empty() && (type == AnyType || type == VoidType);
    }
    if (state.stack.size() != 1 || !register_scalar_operands(state, 1) ||
        !coerce_register_operand(state, state.stack.back(), type, state.method.result_class))
    {
        return false;
    }
    RegisterLoop &loop = state.loop;
    if (!loop.return_cell)
    {
        const RegisterHome result = {NoRegisterValue, false, false, false, LocalSource};
        loop.homes.push_back(result);
        loop.return_cell = loop.homes.size();
    }
    register_write(state, loop.return_cell - 1, state.stack.back().word);
    state.stack.clear();
    return true;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_flow(RegisterLowering &state, const Instruction *operations, size_t first, size_t limit,
                         bool stored_predicate, bool explicit_arms)
{
    fvm_detail::vector<size_t> labels(limit - first + 1);
    std::fill(labels.begin(), labels.end(), NoRegisterValue);
    fvm_detail::vector<size_t> leaders;
    RegisterLoop &loop = state.loop;
    bool repeats = false;
    if (!find_leaders(operations, first, limit, loop, labels, leaders, repeats))
    {
        return false;
    }
    if (stored_predicate && !explicit_arms)
    {
        if (!loop.once || leaders[1] != first + 6)
        {
            return false;
        }
        const size_t slot = operations[first + 3].index;
        for (size_t pc = first; pc < limit; ++pc)
        {
            if (pc != first + 3 && pc != first + 4 && uses_local(operations[pc], slot))
            {
                return false;
            }
        }
    }
    const size_t count = leaders.size() - 1;
    if (explicit_arms && (!stored_predicate || !loop.once))
    {
        return false;
    }
    bool exits = false;
    fvm_detail::vector<RegisterCountedCycle> cycles;
    if (repeats && loop.returns && !prove_counted_cycles(state, operations, leaders, labels, cycles))
    {
        return false;
    }
    fvm_detail::vector<unsigned char> top_entries(cycles.empty() ? 0 : count);
    for (size_t i = 0; i < cycles.size(); ++i)
    {
        top_entries[cycles[i].header - 1] = cycles[i].range.top_tested;
    }
    fvm_detail::vector<unsigned char> live(loop.returns ? count + 1 : 0);
    if (loop.returns)
    {
        live[0] = 1;
    }
    size_t active = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const size_t end = leaders[i + 1] - 1;
        const RegisterCountedCycle *cycle = active < cycles.size() ? &cycles[active] : 0;
        const size_t step = cycle ? cycle->step : NoRegisterValue;
        active += static_cast<size_t>(cycle && i == cycle->latch);
        const Instruction &last = operations[end];
        const bool branches = is_relative_branch(last.opcode);
        const bool conditional = branches && last.opcode != Jump;
        RegisterBlock block = RegisterBlock();
        if (loop.returns && !live[i])
        {
            block.end = loop.instructions.size();
            block.condition.left = block.condition.right = NoRegisterValue;
            block.taken = count;
            loop.blocks.push_back(block);
            continue;
        }
        const bool returning = loop.returns && (last.opcode == ReturnValue || last.opcode == ReturnVoid);
        if (returning && last.opcode != operations[limit - 1].opcode)
        {
            return false;
        }
        const size_t before_calls = loop.inline_work;
        const size_t before_exits = loop.index_exits.size();
        loop.routed_work = RegisterWork();
        const bool materialized = stored_predicate && (explicit_arms ? conditional &&
            (!loop.returns || stored_predicate_at(operations, leaders[i], end)) : i == 0);
        if (materialized && explicit_arms &&
            (end - leaders[i] < 5 || last.index != end + 2 ||
             !lower_register_block(state, operations, leaders[i], end - 5, false, block.condition, Nop, step)))
        {
            return false;
        }
        const bool lowered = materialized ? lower_stored_predicate(state, operations + end - 5, last.opcode, block) :
            lower_register_block(state, operations, leaders[i], end + (!branches && !returning),
                                 conditional, block.condition, returning ? last.opcode : Nop, step);
        if (!lowered)
        {
            return false;
        }
        /* EN: Charge only the part before the failing ABC sequence.
         * RU: Списать только команды до последовательности, не прошедшей проверку. */
        for (size_t exit = before_exits; exit < loop.index_exits.size(); ++exit)
        {
            loop.index_exits[exit].refund = end + 1 - loop.index_exits[exit].pc;
        }
        block.end = loop.instructions.size();
        block.taken = returning ? count : branches ? labels[last.index - first] : i + 1;
        block.next = i + 1;
        block.inline_work = loop.inline_work - before_calls;
        block.work = end + 1 - leaders[i] + block.inline_work;
        block.extra_work = loop.routed_work;
        if (loop.returns)
        {
            if (!returning && (block.taken == count || (conditional && block.next == count)))
            {
                return false;
            }
            live[block.taken] = 1;
            if (conditional || (!top_entries.empty() && top_entries[i]))
            {
                live[block.next] = 1;
            }
        }
        exits = exits || block.taken == count || (conditional && block.next == count);
        loop.blocks.push_back(block);
    }
    if (!exits || !maximum_work(state, cycles))
    {
        return false;
    }
    if (explicit_arms)
    {
        if (!scalar_explicit_arms(state))
        {
            return false;
        }
        if (loop.returns || !serial_explicit_blocks(loop))
        {
            return classify_nested_arms(loop, top_entries);
        }
        classify_explicit_arms(state);
        return true;
    }
    // EN: A skipped store must leave the original value available through the join and exit.
    // RU: Пропущенная запись должна сохранить исходное значение на слиянии ветвей и выходе.
    if (count > 1 || !loop.once)
    {
        for (size_t i = 0; i < loop.homes.size(); ++i)
        {
            if (loop.homes[i].source != BooleanSource)
            {
                loop.homes[i].read_before_write = true;
            }
        }
    }
    return true;
}
}
#endif
