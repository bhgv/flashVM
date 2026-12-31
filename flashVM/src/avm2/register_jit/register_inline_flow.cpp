/* Copyright (c) 2026 bhgv
 * EN: Translate inlined methods with path-local work and joined scalar values.
 * RU: Переводить встроенные методы с учётом пути и слиянием скаляров.
 */
#include "register_inline_counted.hpp"
#include "register_budget.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <algorithm>

namespace fvm_avm2
{


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t register_inline_home(RegisterLoop &loop)
{
    const RegisterHome home = {NoRegisterValue, false, false, false, InlineSource};
    loop.homes.push_back(home);
    return loop.homes.size() - 1;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void register_inline_control(RegisterLoop &loop, RegisterOpcode opcode, size_t operand, size_t left, size_t right)
{
    const RegisterInstruction instruction = {opcode, NoRegisterValue, left, right, operand, 0};
    loop.instructions.push_back(instruction);
}


namespace
{


/* EN: One reachable block with merged locals and work until a return.
 * RU: Достижимый блок со слитыми локальными значениями и работой до возврата. */
struct InlineBlock
{
    size_t first_ir; /* IR instruction where this block starts. */
    size_t label; /* Register label emitted at the first operation. */
    RegisterWork cost; /* Original instructions plus the longest nested call paths in this block. */
    size_t taken; /* Main successor, or block count for a return. */
    size_t next;  /* Second successor, or block count for a single edge. */
    bool live;    /* A reachable predecessor has supplied locals. */
    fvm_detail::vector<RegisterOperand> locals; /* Values admitted on every predecessor. */
};


/* EN: Mark block boundaries and reject external and computed branches.
 * RU: Найти границы блоков и отклонить внешние и вычисляемые переходы. */
bool leaders(const Instruction *code, size_t first, size_t limit,
             fvm_detail::vector<size_t> &labels, fvm_detail::vector<size_t> &starts)
{
    labels[first] = 0;
    for (size_t i = first; i < limit; ++i)
    {
        const Instruction &ins = code[i];
        if (ins.opcode == LookUpSwitch)
        {
            return false;
        }
        if (is_relative_branch(ins.opcode))
        {
            if (ins.index < first || ins.index >= limit)
            {
                return false;
            }
            labels[ins.index] = 0;
            labels[i + 1] = 0;
        }
        else if (ins.opcode == ReturnValue || ins.opcode == ReturnVoid)
        {
            labels[i + 1] = 0;
        }
    }
    for (size_t i = first; i <= limit; ++i)
    {
        if (labels[i] != NoRegisterValue)
        {
            labels[i] = starts.size();
            starts.push_back(i);
        }
    }
    return starts.size() > 1 && starts.back() == limit;
}


/* EN: Track local references up to two, including whether a temporary escapes a predicate.
 * RU: Считать обращения к локальным до двух, включая чтения временного условия за его пределами. */
struct InlineLocalUse
{
    unsigned char reads;  /* Explicit GetLocal uses, capped at two. */
    unsigned char writes; /* Local definitions, including increments, capped at two. */
};


/* EN: Allocate shared homes for repeated writes and parameter updates.
 * A fresh, once-written local of a forward callee can remain an SSA value.
 * RU: Выделить общие ячейки для повторных записей и обновлений параметров.
 * В прямом методе новая локальная с одной записью остаётся значением SSA. */
void seed_homes(RegisterLowering &state, const Instruction *code, size_t start, bool cyclic,
                fvm_detail::vector<InlineLocalUse> &uses)
{
    RegisterInlineFrame &frame = *state.frame;
    frame.homes.resize(frame.locals.size());
    std::fill(frame.homes.begin(), frame.homes.end(), NoRegisterValue);
    for (size_t i = start; i < frame.method.length; ++i)
    {
        const Instruction &ins = code[i];
        if (ins.opcode == GetLocal)
        {
            uses[ins.index].reads += uses[ins.index].reads < 2;
        }
        else if (ins.opcode == SetLocal || ins.opcode == IncLocal || ins.opcode == DecLocal ||
                 ins.opcode == IncLocalInt || ins.opcode == DecLocalInt)
        {
            uses[ins.index].writes += uses[ins.index].writes < 2;
        }
    }
    for (size_t i = 0; i < uses.size(); ++i)
    {
        if (uses[i].writes && (cyclic || uses[i].writes > 1 || i <= frame.method.parameter_count))
        {
            const size_t home = register_inline_home(state.loop);
            frame.homes[i] = home;
            if (frame.locals[i].word != NoRegisterValue)
            {
                register_write(state, home, frame.locals[i].word);
            }
        }
    }
}


/* EN: Keep a local available only when every incoming path supplies a compatible value.
 * RU: Оставить слот доступным, если все входящие пути дают совместимые значения. */
bool merge(RegisterLowering &state, InlineBlock &block)
{
    const RegisterInlineFrame &frame = *state.frame;
    if (frame.locals.size() > state.scan_left)
    {
        return false;
    }
    state.scan_left -= frame.locals.size();
    if (!block.live)
    {
        block.locals = frame.locals;
        block.live = true;
        return true;
    }
    for (size_t i = 0; i < block.locals.size(); ++i)
    {
        RegisterOperand &joined = block.locals[i];
        const RegisterOperand &other = frame.locals[i];
        if (joined.word != NoRegisterValue && other.word != NoRegisterValue &&
            frame.homes[i] != NoRegisterValue)
        {
            continue;
        }
        if (joined.word != other.word || joined.receiver != other.receiver || joined.text != other.text)
        {
            joined = RegisterOperand();
        }
    }
    return true;
}


/* EN: Fold a compiler Boolean temporary into the branch when its only
 * definition and use are the adjacent store and reload in this block.
 * RU: Свернуть временный Boolean в переход, если его единственные запись
 * и чтение стоят рядом в этом блоке. */
bool inline_predicate(const Instruction *code, size_t first, size_t last,
                      const fvm_detail::vector<InlineLocalUse> &uses, size_t &end, RegisterCondition &condition)
{
    if (last - first >= 3 && code[last - 2].opcode == SetLocal && code[last - 1].opcode == GetLocal)
    {
        const size_t slot = code[last - 2].index;
        bool fused;
        if (slot && code[last - 1].index == slot && uses[slot].reads == 1 && uses[slot].writes == 1 &&
            prepare_register_predicate(code[last].opcode, code[last - 3].opcode, condition, fused) && fused)
        {
            end = last - 3;
            return true;
        }
    }
    return prepare_register_branch(code, first, last, end, condition);
}


/* EN: A repeated block must see the same local homes and borrowed roots as its first entry.
 * RU: При повторе блока нужны те же локальные ячейки и удерживаемые ссылки, что и при первом входе. */
bool repeat_locals(RegisterLowering &state, const InlineBlock &header)
{
    const RegisterInlineFrame &frame = *state.frame;
    if (!header.live || frame.locals.size() > state.scan_left || header.first_ir > state.scan_left - frame.locals.size())
    {
        return false;
    }
    state.scan_left -= frame.locals.size() + header.first_ir;
    for (size_t i = 0; i < frame.locals.size(); ++i)
    {
        const RegisterOperand &first = header.locals[i];
        const RegisterOperand &next = frame.locals[i];
        if (first.word != NoRegisterValue &&
            (next.word == NoRegisterValue || (frame.homes[i] == NoRegisterValue && next.word != first.word)))
        {
            return false;
        }
        if (first.receiver != NoRegisterValue && (first.receiver != next.receiver || first.text != next.text))
        {
            return false;
        }
    }
    return true;
}

/* EN: Reserve enough work to finish an iteration even if every admitted loop runs to its bound.
 * RU: Резервировать работу до конца итерации, даже если каждый допущенный цикл достигнет границы. */
bool inline_work(RegisterLoop &loop, const fvm_detail::vector<InlineBlock> &blocks,
                 const fvm_detail::vector<RegisterCountedCycle> &cycles, RegisterWork &result)
{
    fvm_detail::vector<RegisterWork> work(blocks.size() + 1);
    size_t remaining = cycles.size();
    for (size_t i = blocks.size(); i > 0; --i)
    {
        const size_t index = i - 1;
        const InlineBlock &block = blocks[index];
        const bool preheader = remaining && index == cycles[remaining - 1].header - 1;
        if (!block.live)
        {
            remaining -= static_cast<size_t>(preheader);
            continue;
        }
        RegisterWork next = work[block.next];
        work[index] = block.cost;
        if ((block.taken > index && !combine_register_work(loop, WorkMaximum, next, work[block.taken])) ||
            !combine_register_work(loop, WorkAdd, work[index], next))
        {
            return false;
        }
        if (preheader)
        {
            const RegisterCountedCycle &cycle = cycles[--remaining];
            const bool dynamic = cycle.range.initial.local != NoRegisterValue || cycle.range.limit.local != NoRegisterValue;
            const RegisterWork fixed = {cycle.trips ? cycle.trips - 1 : 0, 0};
            const RegisterWork repeats = dynamic ? reserve_register_count(loop, cycle.range) : fixed;
            RegisterWork extra = RegisterWork();
            if (repeats.fixed || repeats.expression)
            {
                for (size_t j = cycle.header; j <= cycle.latch; ++j)
                {
                    if (!combine_register_work(loop, WorkAdd, extra, blocks[j].cost))
                    {
                        return false;
                    }
                }
            }
            RegisterWork repeated = block.cost;
            if (!combine_register_work(loop, WorkMultiply, extra, repeats) ||
                !combine_register_work(loop, WorkAdd, repeated, work[cycle.header]) ||
                (cycle.range.top_tested && !combine_register_work(loop, WorkAdd, repeated, blocks[cycle.latch].cost)) ||
                !combine_register_work(loop, WorkAdd, repeated, extra) ||
                !combine_register_work(loop, WorkMaximum, work[index], repeated))
            {
                return false;
            }
        }
    }
    return combine_register_work(loop, WorkAdd, result, work[0]);
}

/* EN: The proof guarantees that this induction step is exactly representable as an Int32.
 * RU: Доказательство гарантирует точное представление шага счётчика как Int32. */
Opcode word_step(Opcode opcode)
{
    switch (opcode)
    {
    case IncLocal: return IncLocalInt;
    case DecLocal: return DecLocalInt;
    case Increment: return IncrementInt;
    case Decrement: return DecrementInt;
    default: return opcode;
    }
}


/* EN: Record the shared numeric or rooted result. Jump to exit unless the
 * continuation starts immediately after this block.
 * RU: Записать общий числовой результат или ссылку. Перейти на exit,
 * если продолжение не начинается сразу за этим блоком. */
bool join_return(RegisterLowering &state, Opcode terminal, bool discard, bool seen,
                 RegisterOperand &result, size_t &home, size_t exit)
{
    const Method &method = state.frame->method;
    if (terminal == ReturnVoid)
    {
        if (!discard || !state.stack.empty() || (method.result != VoidType && method.result != AnyType))
        {
            return false;
        }
    }
    else
    {
        if (state.stack.size() != 1)
        {
            return false;
        }
        RegisterOperand value = state.stack.back();
        if (!(discard && method.result == VoidType) &&
            !coerce_register_operand(state, value, method.result, method.result_class))
        {
            return false;
        }
        if (!discard)
        {
            if (!seen && value.word != NoRegisterValue)
            {
                home = register_inline_home(state.loop);
            }
            if (home != NoRegisterValue)
            {
                if (value.word == NoRegisterValue)
                {
                    return false;
                }
                register_write(state, home, value.word);
            }
            else if (!seen)
            {
                result = value;
            }
            else if (value.word != NoRegisterValue || result.receiver != value.receiver || result.text != value.text)
            {
                return false;
            }
        }
        state.stack.clear();
    }
    if (exit != NoRegisterValue)
    {
        register_inline_control(state.loop, RegisterInlineJump, exit);
    }
    return true;
}
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_inline_graph(RegisterLowering &state, const Instruction *code, size_t start,
                        bool discard, RegisterOperand &result)
{
    RegisterLoop &loop = state.loop;
    const size_t limit = state.frame->method.length;
    fvm_detail::vector<size_t> labels(limit + 1);
    std::fill(labels.begin(), labels.end(), NoRegisterValue);
    fvm_detail::vector<size_t> starts;
    if (!leaders(code, start, limit, labels, starts))
    {
        return false;
    }
    fvm_detail::vector<RegisterCountedCycle> cycles;
    if (!prove_inline_cycles(state, code, starts, labels, cycles))
    {
        return false;
    }
    loop.binary64 = true;
    fvm_detail::vector<InlineLocalUse> uses(state.frame->locals.size());
    seed_homes(state, code, start, !cycles.empty(), uses);
    const size_t count = starts.size() - 1;
    fvm_detail::vector<InlineBlock> blocks(count);
    const size_t exit = loop.inline_labels++;
    for (size_t i = 0; i < count; ++i)
    {
        blocks[i].label = loop.inline_labels++;
    }
    if (!merge(state, blocks[0]))
    {
        return false;
    }
    RegisterWork prior_work = loop.routed_work;
    size_t active = 0;
    bool returned = false;
    size_t returned_home = NoRegisterValue;
    for (size_t i = 0; i < count; ++i)
    {
        InlineBlock &block = blocks[i];
        const RegisterCountedCycle *cycle = active < cycles.size() ? &cycles[active] : 0;
        const bool latch = cycle && cycle->latch == i;
        active += static_cast<size_t>(latch);
        if (!block.live)
        {
            continue;
        }
        block.first_ir = loop.instructions.size();
        if (cycle && cycle->header == i)
        {
            state.frame->locals = block.locals;
        }
        else
        {
            state.frame->locals.swap(block.locals);
        }
        const size_t first = starts[i];
        const size_t last = starts[i + 1] - 1;
        const Instruction &terminal = code[last];
        const bool returning = terminal.opcode == ReturnValue || terminal.opcode == ReturnVoid;
        const bool branching = is_relative_branch(terminal.opcode);
        const bool conditional = branching && terminal.opcode != Jump;
        size_t body_end = returning || branching ? last : last + 1;
        RegisterCondition condition = RegisterCondition();
        if (conditional && !inline_predicate(code, first, last, uses, body_end, condition))
        {
            return false;
        }
        const size_t work = last + 1 - first + (i == 0 ? start : 0);
        loop.routed_work = RegisterWork();
        register_inline_control(loop, RegisterInlineLabel, block.label);
        register_inline_control(loop, RegisterInlineDebit, work);
        for (size_t pc = first; pc < body_end; ++pc)
        {
            const Instruction *ins = code + pc;
            Instruction step;
            if (cycle && pc == cycle->step)
            {
                step = *ins;
                step.opcode = word_step(step.opcode);
                ins = &step;
            }
            if (!lower_register_operation(state, *ins))
            {
                return false;
            }
        }
        block.cost.fixed = work;
        if (!combine_register_work(loop, WorkAdd, block.cost, loop.routed_work))
        {
            return false;
        }
        block.taken = returning ? count : (branching ? labels[terminal.index] : i + 1);
        block.next = conditional ? i + 1 : count;
        if (returning)
        {
            if (!join_return(state, terminal.opcode, discard, returned, result, returned_home,
                             i + 1 == count ? NoRegisterValue : exit))
            {
                return false;
            }
            returned = true;
        }
        else if (block.taken >= count || (conditional && (block.next >= count || !take_register_branch(state, condition))) ||
                 !state.stack.empty() ||
                 !(latch ? repeat_locals(state, blocks[block.taken]) : merge(state, blocks[block.taken])) ||
                 (cycle && cycle->range.top_tested && i + 1 == cycle->header && !merge(state, blocks[cycle->header])) ||
                 (conditional && block.taken != block.next && !merge(state, blocks[block.next])))
        {
            return false;
        }
        else if (conditional)
        {
            const RegisterInlineEdge edge = {condition, blocks[block.taken].label};
            register_inline_control(loop, RegisterInlineBranch, loop.inline_edges.size(), condition.left, condition.right);
            loop.inline_edges.push_back(edge);
            if (latch)
            {
                const RegisterInlineCycle range = {blocks[cycle->header].first_ir, loop.instructions.size() - 1};
                loop.inline_cycles.push_back(range);
            }
        }
        else if (branching)
        {
            register_inline_control(loop, RegisterInlineJump, blocks[block.taken].label);
        }
    }
    if (!returned || !inline_work(loop, blocks, cycles, prior_work))
    {
        return false;
    }
    loop.routed_work = prior_work;
    register_inline_control(loop, RegisterInlineLabel, exit);
    if (returned_home != NoRegisterValue)
    {
        result = RegisterOperand(register_read(state, returned_home));
    }
    return true;
}
}
#endif
