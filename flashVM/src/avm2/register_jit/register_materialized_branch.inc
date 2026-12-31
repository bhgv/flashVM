/* Copyright (c) 2026 bhgv
 * EN: Recognize and emit forward branches with materialized Boolean conditions.
 * RU: Распознавать и выпускать прямые ветвления с сохраняемыми условиями Boolean.
 */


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


/* EN: Find the join of the compiler's conditional bypass and two explicit
 * jumps. Every instruction between branch and join must belong to this
 * diamond. Stop at existing native gates, external entries or scan_left.
 * RU: Найти слияние в схеме компилятора с условным обходом и двумя явными
 * переходами. Все операции между branch и слиянием принадлежат ветвлению.
 * Учесть машинные входы, внешние переходы и бюджет scan_left. */
size_t explicit_arm_join(const Instruction *code, size_t branch, size_t length, size_t scan_left,
                         const fvm_detail::vector<unsigned char> &entries,
                         const fvm_detail::vector<RegisterLoopGate> &gates)
{
    const size_t bypass = branch + 1;
    const size_t taken = code[branch].index;
    if (taken != bypass + 1 || taken >= length || code[bypass].opcode != Jump)
    {
        return 0;
    }
    const size_t other = code[bypass].index;
    if (other <= taken || other >= length || code[other - 1].opcode != Jump)
    {
        return 0;
    }
    const size_t join = code[other - 1].index;
    if (join <= other || join >= length || join - branch > scan_left ||
        code[join - 1].opcode != Jump || code[join - 1].index != join)
    {
        return 0;
    }
    for (size_t pc = bypass; pc < join; ++pc)
    {
        const Opcode opcode = code[pc].opcode;
        const bool arm_jump = pc == bypass || pc == other - 1 || pc == join - 1;
        if (entries[pc] != static_cast<unsigned int>(pc == taken || pc == other) || gates[pc].exit ||
            (!arm_jump && (is_relative_branch(opcode) || opcode == LookUpSwitch)))
        {
            return 0;
        }
    }
    return join;
}


/* EN: Require an unoccupied entry and no alternate control entry inside
 * the already matched six-opcode predicate at first.
 * RU: Для уже найденного условия из шести команд в first проверить
 * отсутствие машинного входа и внутренних целей переходов. */
bool isolated_predicate(size_t first, const fvm_detail::vector<unsigned char> &entries,
                        const fvm_detail::vector<RegisterLoopGate> &gates)
{
    for (size_t pc = first + 1; pc < first + 6; ++pc)
    {
        if (entries[pc] || gates[pc].exit)
        {
            return false;
        }
    }
    return true;
}


/* EN: Extend an explicit diamond through straight prefixes and further
 * diamonds. Only the two proven terminal jumps may enter a shared join.
 * Charge scan_left for inspected bytecode, within the observed-work quantum.
 * RU: Продлить ветвление через прямые префиксы и следующие ветвления.
 * К слиянию допускаются только два проверенных перехода из ветвей.
 * Списать просмотр из scan_left и соблюдать квант работы. */
size_t explicit_chain_end(const Instruction *code, size_t first, size_t join, size_t length,
                          size_t &scan_left, const fvm_detail::vector<unsigned char> &entries,
                          const fvm_detail::vector<RegisterLoopGate> &gates)
{
    while (entries[join] == 2 && !gates[join].exit)
    {
        size_t next = 0;
        for (size_t pc = join; scan_left >= 6 && pc + 6 < length &&
             pc - first < FVM_AVM2_REGISTER_POLL_WORK; ++pc)
        {
            if (gates[pc].exit || (pc != join && entries[pc]))
            {
                break;
            }
            if (materialized_branch(code, pc, length - 1))
            {
                if (isolated_predicate(pc, entries, gates))
                {
                    next = explicit_arm_join(code, pc + 5, length, scan_left - 5, entries, gates);
                }
                if (next && next - first <= FVM_AVM2_REGISTER_POLL_WORK)
                {
                    scan_left -= next - pc;
                    break;
                }
                next = 0;
                break;
            }
            --scan_left;
            const Opcode opcode = code[pc].opcode;
            if (is_relative_branch(opcode) || opcode == LookUpSwitch ||
                opcode == ReturnValue || opcode == ReturnVoid || opcode == Throw)
            {
                break;
            }
        }
        if (!next)
        {
            break;
        }
        join = next;
    }
    return join;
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
