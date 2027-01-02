/* Copyright (c) 2027 bhgv
 * EN: Lower one inline graph, including resumable counted bodies.
 * RU: Переводить встроенный граф, включая возобновляемые счётные тела.
 */

#include "register_nested_lowering.inc"

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_inline_graph(RegisterLowering &state, const Instruction *code, size_t start,
                        const fvm_detail::vector<RegisterOperand> &operands, bool discard, size_t wrapper_calls,
                        RegisterOperand &result)
{
    RegisterLoop &loop = state.loop;
    const size_t limit = state.frame->method.length;
    fvm_detail::vector<size_t> labels(limit - start + 1);
    std::fill(labels.begin(), labels.end(), NoRegisterValue);
    fvm_detail::vector<size_t> starts;
    if (!leaders(code, start, limit, labels, starts, wrapper_calls > 1))
    {
        return false;
    }
    fvm_detail::vector<RegisterCountedCycle> cycles;
    if (!prove_counted_cycles(state, code, starts, labels, cycles))
    {
        if (!loop.bounded_calls)
        {
            return false;
        }
        cycles.clear();
    }
    loop.binary64 = true;
    fvm_detail::vector<InlineLocalUse> uses(state.frame->locals.size());
    const bool wrapper = wrapper_calls && cycles.empty();
    const bool resumable = wrapper || needs_nested_exit(state, start, starts, cycles);
    const bool preserve_stack = resumable || !cycles.empty();
    seed_homes(state, code, start, loop.bounded_calls || !cycles.empty(), uses);
    if (resumable && uses[0].writes)
    {
        return false;
    }
    const size_t work_cell = resumable ? nested_home(loop) + 1 : 0;
    state.frame->work_cell = work_cell;
    if (resumable)
    {
        register_inline_control(loop, RegisterInlineMark, work_cell);
    }
    const size_t count = starts.size() - 1;
    fvm_detail::vector<InlineBlock> blocks(count);
    const size_t exit = loop.inline_labels++;
    for (size_t i = 0; i < count; ++i)
    {
        blocks[i].label = loop.inline_labels++;
    }
    if (!merge(state, blocks[0], resumable) || !join_inline_stack(state, blocks[0], preserve_stack))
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
        if (conditional && !(resumable ? prepare_register_branch(code, first, last, body_end, condition) :
            inline_predicate(code, first, last, uses, body_end, condition)))
        {
            return false;
        }
        const size_t work = last + 1 - first + (i == 0 ? start : 0);
        loop.routed_work = RegisterWork();
        register_inline_control(loop, RegisterInlineLabel, block.label);
        enter_inline_stack(state, block);
        const bool at_header = resumable && cycle && cycle->header == i;
        if ((at_header || block.after_call) &&
            !emit_nested_checkpoint(state, block, first, work_cell, operands, discard, at_header))
        {
            return false;
        }
        register_inline_control(loop, RegisterInlineDebit, work);
        if (resumable)
        {
            loop.instructions.back().literal = static_cast<double>(work_cell);
        }
        const size_t prior_exits = loop.nested_exits.size();
        state.frame->call_end = last + 1;
        for (size_t pc = first; pc < body_end; ++pc)
        {
            const Instruction *ins = code + pc;
            Instruction step;
            if (cycle && !loop.bounded_calls && !resumable && pc == cycle->step)
            {
                step = *ins;
                step.opcode = register_counted_step(step.opcode);
                ins = &step;
            }
            if (wrapper)
            {
                state.frame->call_pc = pc;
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
        block.taken = returning ? count : (branching ? labels[terminal.index - start] : i + 1);
        block.next = conditional ? i + 1 : count;
        if (wrapper && prior_exits != loop.nested_exits.size())
        {
            if (block.taken < count)
            {
                blocks[block.taken].after_call = true;
            }
            if (block.next < count)
            {
                blocks[block.next].after_call = true;
            }
        }
        const bool repeat = block.taken <= i;
        if (returning)
        {
            if (!join_return(state, terminal.opcode, discard, returned, result, returned_home,
                             i + 1 == count ? NoRegisterValue : exit))
            {
                return false;
            }
            returned = true;
        }
        else if (block.taken >= count ||
                 (conditional && (block.next >= count || !take_register_branch(state, condition, preserve_stack))) ||
                 !(repeat ? repeat_locals(state, blocks[block.taken]) : merge(state, blocks[block.taken], resumable)) ||
                 !join_inline_stack(state, blocks[block.taken], preserve_stack) ||
                 (cycle && cycle->range.top_tested && i + 1 == cycle->header &&
                  (!merge(state, blocks[cycle->header], resumable) || !join_inline_stack(state, blocks[cycle->header], preserve_stack))) ||
                 (conditional && block.taken != block.next &&
                  (!merge(state, blocks[block.next], resumable) || !join_inline_stack(state, blocks[block.next], preserve_stack))))
        {
            return false;
        }
        else if (conditional)
        {
            register_inline_branch(loop, condition, blocks[block.taken].label);
        }
        else if (branching)
        {
            register_inline_control(loop, RegisterInlineJump, blocks[block.taken].label);
        }
        if (repeat)
        {
            if (resumable && !exact_nested_repeat(*state.frame, blocks[block.taken]))
            {
                return false;
            }
            const RegisterInlineCycle range = {blocks[block.taken].first_ir, loop.instructions.size() - 1};
            loop.inline_cycles.push_back(range);
        }
    }
    if (!returned || (resumable ? !reserve_nested_passages(loop, blocks, prior_work) :
        (!loop.bounded_calls && !inline_work(loop, blocks, cycles, prior_work))))
    {
        return false;
    }
    loop.routed_work = prior_work;
    register_inline_control(loop, RegisterInlineLabel, exit);
    if (returned_home != NoRegisterValue)
    {
        read_register_result(state, returned_home, result);
    }
    return true;
}
