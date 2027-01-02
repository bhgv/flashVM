/* Copyright (c) 2026 bhgv
 * EN: Lower stack-neutral basic blocks and determine the maximum work on an AVM2 loop path.
 * RU: Переводить базовые блоки с нейтральным стеком и считать максимальную работу на пути цикла AVM2.
 */
#include "register_lowering.hpp"
#include "register_checkpoint.hpp"
#include "register_inline_counted.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <algorithm>
#include <climits>

namespace fvm_avm2
{
namespace
{
/* EN: Identify block boundaries inside [first, limit]. Returning regions
 * prove any back edge before lowering. Sliced passages can resume at
 * internal loop headers. Unsliced ordinary loops repeat at first.
 * RU: Найти границы блоков в [first, limit]. На участке с возвратом доказать
 * обратные переходы до перевода. Порции могут продолжиться с внутренних
 * заголовков. Обычные циклы без порций повторяются с first. */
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
                (back && !loop.sliced && !loop.returns && (loop.once || ins.index != first)))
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


/* EN: Admit callback-free scalar paths and typed callees. Sliced paths can
 * include a whole counted callee when its maximum work fits the passage.
 * Stored Booleans must occupy slots distinct from numeric locals and invariant receivers.
 * RU: Допустить скалярные пути без обратных вызовов и типизированные методы.
 * В порцию можно включить целый метод со счётчиком, если хватает резерва.
 * Boolean хранятся отдельно от числовых локальных и неизменяемых получателей. */
bool scalar_explicit_arms(const RegisterLowering &state)
{
    const RegisterLoop &loop = state.loop;
    if ((!loop.sliced && (!loop.fields.empty() || loop.indexed || !loop.inline_cycles.empty() || !loop.borrows.empty())) ||
        !loop.texts.empty() || loop.unary || loop.binary)
    {
        return false;
    }
    const bool uses_receivers = !loop.calls.empty() || !loop.fields.empty() || !loop.borrows.empty() ||
        !state.receiver_choices.empty();
    fvm_detail::vector<unsigned char> receivers(uses_receivers ? state.by_local.size() : 0);
    for (size_t i = 0; i < loop.fields.size(); ++i)
    {
        receivers[loop.fields[i].receiver] = 1;
    }
    for (size_t i = 0; i < loop.calls.size(); ++i)
    {
        receivers[loop.calls[i].receiver] = 1;
    }
    for (size_t i = 0; i < loop.borrows.size(); ++i)
    {
        receivers[loop.borrows[i].local] = 1;
    }
    for (fvm_detail::map<size_t, fvm_detail::vector<size_t> >::const_iterator alias = state.receiver_choices.begin();
         alias != state.receiver_choices.end(); ++alias)
    {
        for (size_t i = 0; i < alias->second.size(); ++i)
        {
            const size_t root = alias->second[i];
            const size_t home = state.by_local[root];
            if (home != NoRegisterValue && loop.homes[home].written)
            {
                return false;
            }
            receivers[root] = 1;
        }
    }
    for (fvm_detail::map<size_t, RegisterIndexAlias>::const_iterator alias = state.aliases.begin();
         alias != state.aliases.end(); ++alias)
    {
        if (state.by_local[alias->first] != NoRegisterValue)
        {
            return false;
        }
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const RegisterHome &home = loop.homes[i];
        if (home.source == BooleanSource && (state.by_local[home.slot] != NoRegisterValue ||
            state.aliases.find(home.slot) != state.aliases.end() || (!receivers.empty() && receivers[home.slot])))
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
                          bool branch, RegisterCondition &condition, Opcode terminal, size_t step, bool preserve_stack)
{
    condition.left = condition.right = NoRegisterValue;
    size_t limit = end;
    if (branch && !prepare_register_branch(operations, first, end, limit, condition))
    {
        return false;
    }
    size_t replay = first;
    for (size_t pc = first; pc < limit;)
    {
        if (state.stack.empty())
        {
            replay = pc;
        }
        const size_t indexed = state.loop.returns && !state.loop.indexed ? 0 :
            lower_register_index(state, operations, pc, limit, replay);
        if (indexed == NoRegisterValue)
        {
            return false;
        }
        const size_t consumed = indexed || state.loop.returns ? indexed :
            lower_register_text(state, operations + pc, limit - pc);
        if (!consumed)
        {
            const Instruction *operation = operations + pc;
            if (state.loop.returns && state.loop.indexed && !register_index_operand(operation->opcode))
            {
                replay = NoRegisterValue;
            }
            Instruction counted;
            if (pc == step)
            {
                counted = *operation;
                counted.opcode = register_counted_step(counted.opcode);
                operation = &counted;
            }
            if (state.forward_receivers && state.forward_receivers[pc - state.forward_first])
            {
                RegisterOperand receiver;
                receiver.receiver = operation->index;
                state.stack.push_back(receiver);
            }
            else
            {
                state.suspend_call = state.loop.sliced && !state.loop.indexed && !state.forward_receivers &&
                    (operation->opcode == CallPropVoid || operation->opcode == CallProperty || operation->opcode == GetProperty) ?
                    pc : NoRegisterValue;
                if (!lower_register_operation(state, *operation))
                {
                    return false;
                }
            }
        }
        pc += consumed ? consumed : 1;
    }
    state.suspend_call = NoRegisterValue;
    return branch ? take_register_branch(state, condition, preserve_stack) :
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


#include "register_sliced_flow.inc"
#include "register_cfg_lowering.inc"

}
#endif
