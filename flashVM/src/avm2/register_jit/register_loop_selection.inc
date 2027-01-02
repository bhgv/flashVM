/* Copyright (c) 2027 bhgv
 * EN: Select backward targets and admit bounded x64 loop regions.
 * RU: Выбирать цели обратных переходов и допускать машинные циклы x64.
 */


/* EN: Clear only the scratch entries this candidate touched.
 * RU: Очистить только рабочие слоты, которыми пользовался участок. */
void reset_register_locals(const RegisterLoop &loop, fvm_detail::vector<size_t> &by_local)
{
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        if ((register_local_home(loop.homes[i].source) || loop.homes[i].source == ReceiverSource) &&
            loop.homes[i].slot != NoRegisterValue)
        {
            by_local[loop.homes[i].slot] = NoRegisterValue;
        }
    }
}

/* EN: Retry inner back edges and branches around field accesses or calls with
 * bounded passages. Leave linear loops on the single-reservation path.
 * RU: Повторить попытку с порциями для внутренних обратных рёбер и
 * ветвей с полями или вызовами. Линейные циклы сохраняют прежний единый резерв. */
bool sliced_loop_candidate(const Instruction *operations, size_t first, size_t last)
{
    bool member = false;
    bool branch = false;
    for (size_t pc = first; pc < last; ++pc)
    {
        const Instruction &op = operations[pc];
        if (is_relative_branch(op.opcode))
        {
            if (op.index > first && op.index <= pc)
            {
                return true;
            }
            branch = true;
        }
        else if (op.opcode == GetSlot || op.opcode == SetSlot ||
                 op.opcode == GetProperty || op.opcode == SetProperty ||
                 op.opcode == CallProperty || op.opcode == CallPropVoid)
        {
            member = true;
        }
    }
    return branch && member;
}


/* EN: Lower one candidate and keep its home ordinals through emission.
 * The caller owns scan, machine-code and action budgets across retries.
 * RU: Перевести участок и сохранить номера слотов до выпуска.
 * Бюджеты поиска, машинных байтов и действий общие для всех попыток. */
void try_register_loop(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                       FVM_JitCode &parent, RegisterLoopGate &gate, fvm_detail::vector<size_t> &by_local,
                       size_t first, size_t last, size_t &scan_left, size_t &actions, size_t &code_left,
                       bool sliced)
{
    const size_t length = last + 1 - first;
    if (length > scan_left)
    {
        return;
    }
    scan_left -= length;
    RegisterLoop loop = RegisterLoop();
    loop.sliced = sliced;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    bool accepted;
    if (sliced)
    {
        register_index_inputs(state, operations, first, last + 1);
        accepted = lower_register_flow(state, operations, first, last + 1, true, true) &&
            register_index_exits(loop) && stable_register_inputs(state);
    }
    else
    {
        accepted = body(operations, first, last, state);
    }
    if (accepted)
    {
        emit_register_region(state, parent, gate, first, last + 1, actions, code_left);
    }
    reset_register_locals(loop, by_local);
}


/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
void compile_register_loops(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                            FVM_JitCode &parent,
                            fvm_detail::vector<RegisterLoopGate> &gates, size_t &available_actions)
{
    if (!available_actions || method.length < 3)
    {
        return;
    }
    size_t scan_left = FVM_JIT_MAX_ACTIONS;
    size_t code_left = FVM_JIT_MAX_CODE_BYTES;
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    // EN: Prefer the whole loop over an earlier conditional continue to the same header.
    // RU: Предпочесть целый цикл более раннему continue к тому же заголовку.
    for (size_t branch = method.length - 2; branch && available_actions && scan_left; --branch)
    {
        const Instruction &end = operations[branch];
        const size_t first = end.index;
        if (!is_relative_branch(end.opcode) || first >= branch || gates[first].exit)
        {
            continue;
        }
        const size_t work = branch + 1 - first;
        if (work > scan_left)
        {
            continue;
        }
        try_register_loop(movie, method, operations, parent, gates[first], by_local,
            first, branch, scan_left, available_actions, code_left, false);
        if (!gates[first].exit && work <= scan_left && sliced_loop_candidate(operations, first, branch))
        {
            try_register_loop(movie, method, operations, parent, gates[first], by_local,
                first, branch, scan_left, available_actions, code_left, true);
        }
    }
}
