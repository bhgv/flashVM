/* Copyright (c) 2027 bhgv
 * EN: Lower scalar control flow into native regions.
 * RU: Переводить скалярный граф управления в машинные участки.
 */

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
    if (loop.sliced && !repeats && !loop.indexed && !state.forward_receivers)
    {
        return false;
    }
    if (loop.sliced && repeats)
    {
        register_receiver_inputs(state, operations, first, limit);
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
    if (explicit_arms && (!stored_predicate || (!loop.once && !loop.sliced)))
    {
        return false;
    }
    bool exits = false;
    fvm_detail::vector<RegisterCountedCycle> cycles;
    if (repeats && loop.returns && !loop.sliced && !prove_counted_cycles(state, operations, leaders, labels, cycles))
    {
        return false;
    }
    fvm_detail::vector<unsigned char> top_entries(cycles.empty() ? 0 : count);
    for (size_t i = 0; i < cycles.size(); ++i)
    {
        top_entries[cycles[i].header - 1] = cycles[i].range.top_tested;
    }
    fvm_detail::vector<unsigned char> live(loop.returns || loop.sliced ? count + 1 : 0);
    if (!live.empty())
    {
        live[0] = 1;
        if (loop.sliced)
        {
            mark_sliced_blocks(operations, first, leaders, labels, live);
        }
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
        if (!live.empty() && !live[i])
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
        const size_t before_nested = loop.nested_exits.size();
        loop.routed_work = RegisterWork();
        const bool raw_conditions = loop.returns || loop.sliced || state.forward_receivers;
        const bool materialized = stored_predicate && (explicit_arms ? conditional &&
            (!raw_conditions || stored_predicate_at(operations, leaders[i], end)) : i == 0);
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
            RegisterIndexExit &site = loop.index_exits[exit];
            site.refund = end + 1 - site.pc;
            site.calls = loop.inline_work - site.calls;
        }
        for (size_t exit = before_nested; exit < loop.nested_exits.size(); ++exit)
        {
            RegisterNestedExit &site = loop.nested_exits[exit];
            site.refund = end + 1 - site.next;
            site.refund_calls = loop.inline_work - site.refund_calls;
        }
        block.end = loop.instructions.size();
        block.taken = returning ? count : branches ? labels[last.index - first] : i + 1;
        block.next = i + 1;
        block.inline_work = loop.inline_work - before_calls;
        block.work = end + 1 - leaders[i] + block.inline_work;
        block.extra_work = loop.routed_work;
        block.suspends_call = before_nested != loop.nested_exits.size();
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
    /* EN: A forward method with field effects uses one complete passage.
     * Counted methods need a new lowering with the original induction steps.
     * RU: Прямой метод с полями выполняется за один проход. Счётные циклы
     * требуют повторного перевода с исходными шагами индукции. */
    if (loop.returns && !repeats && !loop.fields.empty())
    {
        loop.sliced = true;
    }
    if (loop.sliced)
    {
        return exits && scalar_explicit_arms(state) && prepare_sliced_flow(state, leaders);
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
        if (loop.returns || state.forward_receivers || !serial_explicit_blocks(loop))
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
