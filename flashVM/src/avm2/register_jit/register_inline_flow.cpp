/* Copyright (c) 2026 bhgv
 * EN: Translate inlined methods with path-local work and joined scalar values.
 * RU: Переводить встроенные методы с учётом пути и слиянием скаляров.
 */
#include "register_inline_counted.hpp"
#include "register_budget.hpp"
#include "register_checkpoint.hpp"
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


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void register_inline_branch(RegisterLoop &loop, const RegisterCondition &condition, size_t target)
{
    const RegisterInlineEdge edge = {condition, target};
    register_inline_control(loop, RegisterInlineBranch, loop.inline_edges.size(), condition.left, condition.right);
    loop.inline_edges.push_back(edge);
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void register_inline_receiver_guard(RegisterLoop &loop, size_t selector, size_t root, size_t skip)
{
    const RegisterInstruction ordinal = {RegisterLiteral, loop.values++, NoRegisterValue, NoRegisterValue,
        0, static_cast<double>(root + 1)};
    loop.instructions.push_back(ordinal);
    const RegisterCondition condition = {selector, ordinal.output, RegisterNotEqual, false};
    register_inline_branch(loop, condition, skip);
}


namespace
{


/* EN: One reachable block with merged locals and work until a return.
 * RU: Достижимый блок со слитыми локальными значениями и работой до возврата. */
struct InlineBlock
{
    size_t first_ir; /* IR instruction where this block starts. */
    size_t label; /* Register label emitted at the first operation. */
    size_t checkpoint; /* One-based IR index of the budget check, or zero. */
    RegisterWork cost; /* Original instructions plus the longest nested call paths in this block. */
    size_t taken; /* Main successor, or block count for a return. */
    size_t next;  /* Second successor, or block count for a single edge. */
    bool live;    /* A reachable predecessor has supplied locals. */
    bool after_call; /* A predecessor can finish a resumable call before taking this edge. */
    bool stack_known; /* A predecessor supplied the verified operand types. */
    fvm_detail::vector<RegisterOperand> locals; /* Values admitted on every predecessor. */
    fvm_detail::vector<RegisterOperand> stack; /* Numeric lanes or invariant roots at entry. */
    fvm_detail::vector<size_t> stack_homes; /* Shared Number homes for incoming numeric lanes. */
};


/* EN: Mark block boundaries and reject external and computed branches.
 * RU: Найти границы блоков и отклонить внешние и вычисляемые переходы. */
bool leaders(const Instruction *code, size_t first, size_t limit,
             fvm_detail::vector<size_t> &labels, fvm_detail::vector<size_t> &starts, bool split_calls)
{
    labels[0] = 0;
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
            labels[ins.index - first] = 0;
            labels[i + 1 - first] = 0;
        }
        else if (ins.opcode == ReturnValue || ins.opcode == ReturnVoid || (split_calls && register_wrapper_call(ins.opcode)))
        {
            labels[i + 1 - first] = 0;
        }
    }
    for (size_t i = first; i <= limit; ++i)
    {
        if (labels[i - first] != NoRegisterValue)
        {
            labels[i - first] = starts.size();
            starts.push_back(i);
        }
    }
    return starts.size() > 1 && starts.back() == limit;
}


/* [GC:] EN: Join the incoming stack into block and emit copies to its Number
 * homes. A carried reference must keep the same rooted identity on every edge.
 * RU: Слить входной стек block и записать числа в общие ячейки. Каждый
 * переносимый ссылочный операнд сохраняет один удерживаемый источник. */
bool join_inline_stack(RegisterLowering &state, InlineBlock &block, bool preserve_stack)
{
    if (!preserve_stack)
    {
        return state.stack.empty();
    }
    if (state.stack.size() > state.scan_left || (block.stack_known && state.stack.size() != block.stack.size()))
    {
        return false;
    }
    state.scan_left -= state.stack.size();
    if (!block.stack_known)
    {
        block.stack = state.stack;
        block.stack_known = true;
        for (size_t i = 0; i < state.stack.size(); ++i)
        {
            const size_t home = state.stack[i].word == NoRegisterValue ? NoRegisterValue : register_inline_home(state.loop);
            block.stack_homes.push_back(home);
        }
    }
    for (size_t i = 0; i < state.stack.size(); ++i)
    {
        const RegisterOperand &source = state.stack[i];
        const RegisterOperand &entry = block.stack[i];
        const size_t home = block.stack_homes[i];
        if (home != NoRegisterValue && source.word != NoRegisterValue)
        {
            register_write(state, home, source.word);
        }
        else if (home != NoRegisterValue || source.word != NoRegisterValue || source.receiver == NoRegisterValue ||
                 source.receiver != entry.receiver || source.selector != entry.selector || source.text != entry.text)
        {
            return false;
        }
    }
    return true;
}


/* EN: Reload block's admitted operand stack into SSA values before its checkpoint.
 * RU: Прочитать входной стек блока в значения SSA до его контрольной точки. */
void enter_inline_stack(RegisterLowering &state, const InlineBlock &block)
{
    state.stack = block.stack;
    for (size_t i = 0; i < block.stack.size(); ++i)
    {
        if (block.stack_homes[i] != NoRegisterValue)
        {
            state.stack[i].word = register_read(state, block.stack_homes[i]);
        }
    }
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
bool merge(RegisterLowering &state, InlineBlock &block, bool exact)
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
        if (joined.word != other.word || joined.receiver != other.receiver || joined.selector != other.selector ||
            joined.text != other.text)
        {
            if (exact)
            {
                return false;
            }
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
        if (first.receiver != NoRegisterValue && (first.receiver != next.receiver ||
            first.selector != next.selector || first.text != next.text))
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
            const RegisterWork repeats = reserve_counted_repeats(loop, cycle);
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
            if (!extend_counted_work(loop, work[index], cycle, block.cost, work[cycle.header],
                                     blocks[cycle.latch].cost, extra, repeats))
            {
                return false;
            }
        }
    }
    return combine_register_work(loop, WorkAdd, result, work[0]);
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
            if (state.loop.sliced)
            {
                if (!join_register_result(state, value, home, result))
                {
                    return false;
                }
            }
            else if (value.word != NoRegisterValue && (!seen || home != NoRegisterValue))
            {
                if (!seen)
                {
                    home = register_inline_home(state.loop);
                }
                register_write(state, home, value.word);
            }
            else if (!seen)
            {
                result = value;
            }
            else if (home != NoRegisterValue || value.word != NoRegisterValue || result.receiver != value.receiver ||
                     result.selector != value.selector || result.text != value.text)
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


#include "register_inline_graph.inc"

}
#endif
