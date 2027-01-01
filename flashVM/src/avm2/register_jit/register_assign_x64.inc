/* Copyright (c) 2027 bhgv
 * EN: Keep arithmetic chains in XMM registers between existing optimized sites.
 * RU: Удерживать арифметические цепочки в XMM между готовыми участками.
 */


/* EN: Stop at a call, another entry, a poll boundary or an incomplete expression.
 * Only emit whole stores. Guard failures return to the original first load.
 * RU: Остановиться перед вызовом, другим участком, границей опроса или
 * неполным выражением. Включать только завершённые записи. При отказе
 * проверки вернуться к первой загрузке исходного кода. */
static size_t assignment_end(const Instruction *code, size_t first, size_t end,
                             const fvm_detail::vector<RegisterLoopGate> &gates)
{
    size_t live = 0, exit = first;
    bool arithmetic = false;
    for (size_t pc = first; pc < end && pc - first < FVM_JIT_POLL_MASK; ++pc)
    {
        if (!gates.empty() && gates[pc].exit)
        {
            break;
        }
        const Instruction &ins = code[pc];
        const Opcode op = ins.opcode;
        if (op == GetLocal || number_literal(op))
        {
            if (++live > FVM_DRAW_XMM_COUNT)
            {
                break;
            }
        }
        else if (live && (op == Negate || op == Increment || op == Decrement ||
                          (op == Coerce && ins.index == NumberType)))
        {
            arithmetic = true;
        }
        else if (live >= 2 && (op == Add || op == Subtract || op == Multiply || op == Divide))
        {
            --live;
            arithmetic = true;
        }
        else if (live == 1 && op == SetLocal)
        {
            live = 0;
            if (arithmetic)
            {
                exit = pc + 1;
            }
        }
        else
        {
            break;
        }
    }
    return exit;
}


/* EN: Preserve the existing loop-to-Graphics links and all interior labels.
 * Fill gaps in one ordered merge, never hiding a branch or its resumption PC.
 * RU: Сохранить связи циклов с Graphics и все внутренние метки. Заполнить
 * промежутки одним слиянием, оставляя входы переходов и возобновления. */
static void fill_assignment_gaps(FVM_JitCode &parent, FVM_JitCode *&group, register_x64::Bytes &bytes,
                                 const Instruction *code, size_t length,
                                 const fvm_detail::vector<RegisterLoopGate> &gates,
                                 fvm_detail::vector<RegisterDirectSite> &sites, size_t &actions)
{
    fvm_detail::vector<RegisterDirectSite> result;
    size_t pc = 1;
    for (size_t i = 0; i <= sites.size(); ++i)
    {
        const size_t end = i < sites.size() ? sites[i].first : length - 1;
        while (pc + 2 < end && actions < FVM_JIT_MAX_ACTIONS)
        {
            const size_t exit = assignment_end(code, pc, end, gates);
            if (exit <= pc)
            {
                ++pc;
                continue;
            }
            RegisterCompareLeaf plan = {};
            plan.flags = FVM_COMPARE_STORES;
            plan.values.first = static_cast<unsigned int>(pc);
            plan.values.receiver = plan.values.call = static_cast<unsigned int>(exit);
            RegisterDirectSite site = {pc, 0, exit, 0, 0, fvm_pen::None};
            if (append_scalar(parent, group, bytes, code, plan, site))
            {
                result.push_back(site);
                ++actions;
                pc = exit;
            }
            else
            {
                ++pc;
            }
        }
        if (i < sites.size())
        {
            result.push_back(sites[i]);
            pc = pc < sites[i].exit ? sites[i].exit : pc;
        }
    }
    sites.swap(result);
}
