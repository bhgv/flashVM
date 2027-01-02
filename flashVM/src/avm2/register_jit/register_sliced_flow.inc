/* Copyright (c) 2027 bhgv
 * EN: Verify bounded native passages in scalar methods with arbitrary back edges.
 * RU: Проверять машинные порции скалярных методов с произвольными обратными рёбрами.
 */

namespace
{

/* EN: Discover reachable blocks, including blocks entered only by a back edge.
 * RU: Найти достижимые блоки, включая входы только через обратный переход. */
void mark_sliced_blocks(const Instruction *code, size_t first,
                        const fvm_detail::vector<size_t> &leaders,
                        const fvm_detail::vector<size_t> &labels,
                        fvm_detail::vector<unsigned char> &live)
{
    const size_t count = leaders.size() - 1;
    fvm_detail::vector<size_t> pending(1);
    while (!pending.empty())
    {
        const size_t index = pending.back();
        pending.pop_back();
        const Instruction &last = code[leaders[index + 1] - 1];
        if (last.opcode == ReturnValue || last.opcode == ReturnVoid)
        {
            continue;
        }
        const size_t taken = is_relative_branch(last.opcode) ? labels[last.index - first] : index + 1;
        const size_t next = last.opcode == Jump ? taken : index + 1;
        const size_t targets[] = {taken, next};
        for (size_t edge = 0; edge < 2; ++edge)
        {
            const size_t target = targets[edge];
            if (target < count && !live[target])
            {
                live[target] = 1;
                pending.push_back(target);
            }
        }
    }
}


/* EN: Join one path's definitions and enqueue changed successors once.
 * RU: Пересечь определения пути и один раз поставить изменившуюся цель в очередь. */
void queue_sliced_definitions(size_t target, const size_t *defined, size_t width,
                              fvm_detail::vector<size_t> &incoming, fvm_detail::vector<unsigned char> &seen,
                              fvm_detail::vector<unsigned char> &queued, fvm_detail::vector<size_t> &pending)
{
    size_t *const merge = incoming.begin() + target * width;
    bool changed = !seen[target];
    for (size_t i = 0; i < width; ++i)
    {
        const size_t common = seen[target] ? merge[i] & defined[i] : defined[i];
        changed = changed || common != merge[i];
        merge[i] = common;
    }
    seen[target] = 1;
    if (changed && !queued[target])
    {
        queued[target] = 1;
        pending.push_back(target);
    }
}


/* EN: Record local reads that need an entry value and mark the writing
 * blocks. On entry, defined contains the intersection from all predecessors.
 * RU: Отметить читаемые входные слоты и блоки записей. В defined приходит
 * пересечение определений от предшественников. */
bool scan_sliced_locals(RegisterLowering &state, size_t index, size_t width, size_t *defined,
                        fvm_detail::vector<size_t> &writers)
{
    RegisterLoop &loop = state.loop;
    const RegisterBlock &block = loop.blocks[index];
    const size_t start = index ? loop.blocks[index - 1].end : 0;
    const size_t scan = 3 * width + block.end - start;
    if (scan > state.scan_left)
    {
        return false;
    }
    state.scan_left -= scan;
    for (size_t i = start; i < block.end; ++i)
    {
        const RegisterInstruction &op = loop.instructions[i];
        if ((op.opcode == RegisterRead || op.opcode == RegisterWrite) &&
            (loop.homes[op.home].source == LocalSource || loop.homes[op.home].source == ReceiverSource))
        {
            size_t &bits = defined[op.home / DefinitionWordBits];
            const size_t bit = static_cast<size_t>(1) << (op.home % DefinitionWordBits);
            if (op.opcode == RegisterWrite)
            {
                bits |= bit;
                record_register_writer(writers[op.home], index);
            }
            else if (!(bits & bit))
            {
                loop.homes[op.home].read_before_write = true;
            }
        }
    }
    return true;
}


/* EN: Visit closed forward blocks in bytecode order after all their
 * predecessors have contributed definitions.
 * RU: Обойти прямые блоки по порядку ABC после учёта всех предшественников. */
bool sliced_forward_inputs(RegisterLowering &state, size_t width, fvm_detail::vector<size_t> &incoming,
                            fvm_detail::vector<unsigned char> &seen, fvm_detail::vector<size_t> &writers)
{
    const RegisterLoop &loop = state.loop;
    const size_t count = loop.blocks.size();
    seen[0] = 1;
    for (size_t i = 0; i < count; ++i)
    {
        if (!seen[i])
        {
            continue;
        }
        size_t *const defined = incoming.begin() + i * width;
        const RegisterBlock &block = loop.blocks[i];
        if (block.taken <= i || !scan_sliced_locals(state, i, width, defined, writers))
        {
            return false;
        }
        if (block.taken < count)
        {
            join_register_definitions(block.taken, defined, width, incoming, seen);
        }
        if (block.condition.left != NoRegisterValue && block.next < count)
        {
            join_register_definitions(block.next, defined, width, incoming, seen);
        }
    }
    return true;
}


/* EN: Find entry inputs by intersecting the definitions on executed paths.
 * A backwards edge can remove a definition and reopen an earlier block.
 * RU: Найти входные значения по пересечению определений путей. Обратное
 * ребро может убрать определение и снова открыть ранний блок. */
bool sliced_inputs(RegisterLowering &state, fvm_detail::vector<size_t> &writers)
{
    RegisterLoop &loop = state.loop;
    const size_t count = loop.blocks.size(), homes = loop.homes.size();
    const size_t width = (homes + DefinitionWordBits - 1) / DefinitionWordBits;
    if (!width || width > state.scan_left / count)
    {
        return false;
    }
    state.scan_left -= width * count;
    for (size_t home = 0; home < homes; ++home)
    {
        if (loop.homes[home].source == LocalSource)
        {
            loop.homes[home].read_before_write = false;
        }
    }
    fvm_detail::vector<size_t> incoming(count * width);
    fvm_detail::vector<unsigned char> seen(count);
    if (state.forward_receivers)
    {
        return sliced_forward_inputs(state, width, incoming, seen, writers);
    }
    fvm_detail::vector<size_t> defined(width), pending(1);
    fvm_detail::vector<unsigned char> queued(count);
    seen[0] = queued[0] = 1;
    while (!pending.empty())
    {
        const size_t index = pending.back();
        pending.pop_back();
        queued[index] = 0;
        const RegisterBlock &block = loop.blocks[index];
        const size_t *const input = incoming.begin() + index * width;
        std::copy(input, input + width, defined.begin());
        if (!scan_sliced_locals(state, index, width, defined.begin(), writers))
        {
            return false;
        }
        if (block.taken < count)
        {
            queue_sliced_definitions(block.taken, defined.begin(), width, incoming, seen, queued, pending);
        }
        if (block.condition.left != NoRegisterValue && block.next < count)
        {
            queue_sliced_definitions(block.next, defined.begin(), width, incoming, seen, queued, pending);
        }
    }
    return true;
}


/* EN: Retain the last executed Boolean store and guard each numeric writeback.
 * RU: Сохранять последнюю исполненную запись Boolean и охранять перенос чисел. */
void sliced_writes(RegisterLowering &state, const fvm_detail::vector<size_t> &writers)
{
    RegisterLoop &loop = state.loop;
    fvm_detail::vector<size_t> booleans(state.by_local.size());
    for (size_t i = 0; i < loop.blocks.size(); ++i)
    {
        size_t &cell = loop.blocks[i].boolean_cell;
        if (cell)
        {
            RegisterHome &home = loop.homes[cell - 1];
            size_t &common = booleans[home.slot];
            if (common)
            {
                home.written = false;
                cell = common;
            }
            else
            {
                common = cell;
            }
        }
    }
    /* EN: Aliasing slots use load/store in execution order. Only promoted
     * fields need a publication flag and an entry value on a skipped path.
     * RU: При возможном совпадении слотов обращаться к ним в порядке команд.
     * Только полям в регистрах нужны флаг записи и значение для обходного пути. */
    prepare_register_fields(loop);
    fvm_detail::vector<unsigned int> block_flags(loop.blocks.size());
    const size_t homes = loop.homes.size();
    loop.write_predicates.resize(homes);
    for (size_t i = 0; i < homes; ++i)
    {
        RegisterHome &home = loop.homes[i];
        if (home.source == FieldSource)
        {
            home.read_before_write = true;
            if (home.written)
            {
                append_register_write_flag(loop, i);
            }
        }
        else if (home.source == ReceiverSource && home.written)
        {
            append_register_write_flag(loop, i);
        }
        else if (home.source == LocalSource && home.slot != NoRegisterValue && home.written)
        {
            /* EN: A guard miss can split two stores in the same block.
             * RU: Отказ проверки может разделить две записи одного блока. */
            guard_register_local(loop, i, loop.indexed || !loop.nested_exits.empty() ? NoRegisterValue : writers[i], block_flags);
        }
    }
    loop.write_predicates.resize(loop.homes.size());
}


/* EN: Mark successors that need a new reservation after a call used more
 * than the minimum work reserved at its parent's entry.
 * RU: Отметить преемников для нового резерва после вызова, который мог
 * израсходовать больше минимальной работы, учтённой на входе. */
void mark_call_successors(RegisterLoop &loop, const fvm_detail::vector<size_t> &leaders)
{
    const size_t count = loop.blocks.size();
    for (size_t i = 0; i < count; ++i)
    {
        const RegisterBlock &block = loop.blocks[i];
        if (!block.suspends_call)
        {
            continue;
        }
        const size_t targets[] = {block.taken, block.condition.left != NoRegisterValue ? block.next : count};
        for (size_t edge = 0; edge < 2; ++edge)
        {
            const size_t target = targets[edge];
            if (target < count)
            {
                loop.slices[target].pc = static_cast<unsigned int>(leaders[target]);
                loop.slices[target].work = 1;
            }
        }
    }
}


/* EN: Put a checkpoint at a forward successor whose longest remaining
 * passage would exceed the native work quantum. Later checkpoints may
 * shorten a reservation already computed for another predecessor. Backward
 * edges always check the reserve at their destination.
 * RU: Поставить контрольную точку на прямом преемнике, если оставшийся
 * проход не помещается в квант. Поздняя отметка может укоротить уже
 * рассчитанный резерв другого предшественника. Обратные рёбра всегда
 * проверяют резерв в своей цели. */
bool reserve_fixed_passages(RegisterLoop &loop, const fvm_detail::vector<size_t> &leaders, bool backward)
{
    const size_t count = loop.blocks.size();
    fvm_detail::vector<size_t> forward(count + 1);
    loop.slices.clear();
    loop.slices.resize(count);
    mark_call_successors(loop, leaders);
    for (size_t i = count; i; --i)
    {
        const size_t index = i - 1;
        const RegisterBlock &block = loop.blocks[index];
        if (!block.work)
        {
            continue;
        }
        if ((!backward && block.taken <= index) || block.extra_work.expression ||
            block.work > FVM_AVM2_REGISTER_POLL_WORK ||
            block.extra_work.fixed > FVM_AVM2_REGISTER_POLL_WORK - block.work)
        {
            return false;
        }
        if (block.taken <= index)
        {
            RegisterSlice &header = loop.slices[block.taken];
            header.pc = static_cast<unsigned int>(leaders[block.taken]);
            header.work = 1;
        }
        const size_t work = block.work + block.extra_work.fixed;
        const size_t room = FVM_AVM2_REGISTER_POLL_WORK - work;
        const size_t targets[] = {block.taken, block.condition.left != NoRegisterValue ? block.next : count};
        size_t tail = 0;
        for (size_t edge = 0; edge < 2; ++edge)
        {
            const size_t target = targets[edge];
            if (target == count || target <= index)
            {
                continue;
            }
            RegisterSlice &slice = loop.slices[target];
            if (forward[target] > room)
            {
                slice.pc = static_cast<unsigned int>(leaders[target]);
                slice.work = forward[target];
            }
            if (!slice.work)
            {
                tail = std::max(tail, forward[target]);
            }
        }
        forward[index] = work + tail;
        if (loop.slices[index].work)
        {
            loop.slices[index].work = forward[index];
        }
    }
    loop.maximum_work.fixed = forward[0];
    return loop.maximum_work.fixed != 0;
}


/* EN: Compute the longest forward passage from each backwards destination.
 * RU: Вычислить самый длинный прямой проход от каждой цели обратного перехода. */
bool prepare_sliced_flow(RegisterLowering &state, const fvm_detail::vector<size_t> &leaders)
{
    RegisterLoop &loop = state.loop;
    fvm_detail::vector<size_t> writers(loop.homes.size());
    if (!sliced_inputs(state, writers))
    {
        return false;
    }
    /* [GC:] EN: No selector enters from an unverified ABC local. A resumed
     * passage only sees ordinals proved and stored by an earlier passage.
     * RU: Селектор не поступает из непроверенного слота ABC. При продолжении
     * используются только номера, доказанные и записанные предыдущей порцией. */
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        if (loop.homes[i].source == ReceiverSource && loop.homes[i].read_before_write)
        {
            return false;
        }
    }
    if (state.forward_receivers)
    {
        if (!reserve_fixed_passages(loop, leaders, false))
        {
            return false;
        }
        sliced_writes(state, writers);
        return true;
    }
    const size_t count = loop.blocks.size();
    fvm_detail::vector<RegisterWork> forward(count + 1);
    loop.slices.resize(count);
    mark_call_successors(loop, leaders);
    bool cyclic = false;
    for (size_t i = count; i; --i)
    {
        const size_t index = i - 1;
        const RegisterBlock &block = loop.blocks[index];
        if (!block.work)
        {
            continue;
        }
        if (block.taken <= index)
        {
            cyclic = true;
            loop.slices[block.taken].pc = static_cast<unsigned int>(leaders[block.taken]);
            loop.slices[block.taken].work = 1;
        }
        RegisterWork &work = forward[index];
        if (block.taken > index)
        {
            work = forward[block.taken];
        }
        /* EN: Include the longest inlined path before admitting a passage.
         * The leaf debits only the callee blocks actually executed.
         * RU: Учитывать самый длинный встроенный путь при допуске прохода.
         * Машинный код списывает только исполненные блоки вызова. */
        const RegisterWork base = {block.work, 0};
        if ((block.condition.left != NoRegisterValue &&
             !combine_register_work(loop, WorkMaximum, work, forward[block.next])) ||
            !combine_register_work(loop, WorkAdd, work, base) ||
            !combine_register_work(loop, WorkAdd, work, block.extra_work))
        {
            return false;
        }
        if (work.fixed > FVM_AVM2_REGISTER_POLL_WORK)
        {
            if (!loop.work_expressions.empty() || !reserve_fixed_passages(loop, leaders, true))
            {
                return false;
            }
            sliced_writes(state, writers);
            return !loop.indexed || !loop.index_exits.empty();
        }
    }
    /* EN: Share one admitted bound among passages that depend on entry
     * locals. Fixed passages retain their exact immediate threshold.
     * RU: Для порций, зависящих от входных слотов, использовать общий резерв.
     * Порции постоянной длины сохраняют точный порог в машинной команде. */
    loop.maximum_work = forward[0];
    for (size_t i = 0; i < count; ++i)
    {
        RegisterSlice &slice = loop.slices[i];
        if (slice.work && forward[i].expression)
        {
            slice.dynamic = true;
            if (!combine_register_work(loop, WorkMaximum, loop.maximum_work, forward[i]))
            {
                return false;
            }
        }
        else if (slice.work)
        {
            slice.work = forward[i].fixed;
        }
    }
    sliced_writes(state, writers);
    return loop.indexed ? !loop.index_exits.empty() : cyclic || !loop.fields.empty();
}

}
