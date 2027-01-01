/* Copyright (c) 2026 bhgv
 * EN: Select returning AVM2 methods for one bounded register region.
 * RU: Выбирать методы AVM2 с возвратами для одного ограниченного регистрового участка.
 */


/* EN: Try one lowering of a scalar body. Clear its local ordinals before any retry.
 * RU: Попытаться перевести скалярное тело. Перед повтором очистить номера локальных. */
bool try_return_body(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                     FVM_JitCode &parent, RegisterLoopGate &gate, size_t first,
                     fvm_detail::vector<size_t> &by_local, size_t &scan_left,
                     size_t &actions, size_t &code_left, bool sliced)
{
    const size_t length = method.length - first;
    if (length > scan_left)
    {
        return false;
    }
    scan_left -= length;
    RegisterLoop loop = RegisterLoop();
    loop.once = loop.returns = true;
    loop.sliced = sliced;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    register_index_inputs(state, code, first, method.length);
    const bool lowered = lower_register_flow(state, code, first, method.length, true, true);
    if (lowered && loop.maximum_work.fixed <= FVM_AVM2_REGISTER_POLL_WORK &&
        state.by_length.empty() && (useful_region(loop) || !loop.calls.empty() || !loop.fields.empty()) &&
        stable_register_inputs(state))
    {
        if (loop.blocks.size() == 1 && !loop.inline_labels && !loop.sliced)
        {
            loop.blocks.clear();
        }
        emit_register_region(state, parent, gate, first, method.length, actions, code_left);
    }
    reset_register_locals(loop, by_local);
    return lowered;
}


/* EN: Give proved counts the single-reservation path. Otherwise try a bounded
 * passage from each backward target of a scalar method.
 * RU: Для доказанных циклов сохранить единое резервирование. Иначе попробовать
 * ограниченные машинные проходы от целей обратных переходов скалярного метода. */
bool emit_return_body(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                      FVM_JitCode &parent, fvm_detail::vector<RegisterLoopGate> &gates,
                      fvm_detail::vector<size_t> &by_local, size_t &scan_left, size_t &actions, size_t &code_left)
{
    const size_t first = method.length > 2 && code[0].opcode == GetLocal && !code[0].index &&
        code[1].opcode == PushScope ? 2 : 0;
    const size_t length = method.length - first;
    const Opcode terminal = code[method.length - 1].opcode;
    const Type type = method.result;
    const bool typed = terminal == ReturnValue ?
        type == AnyType || type == NumberType || type == IntType || type == UIntType :
        terminal == ReturnVoid && (type == AnyType || type == VoidType);
    if (!typed || method.handler_count || gates[first].exit || length > FVM_AVM2_REGISTER_POLL_WORK || length > scan_left)
    {
        return false;
    }
    if (!try_return_body(movie, method, code, parent, gates[first], first, by_local,
                        scan_left, actions, code_left, false) && length <= scan_left)
    {
        for (size_t pc = first; pc < method.length; ++pc)
        {
            --scan_left;
            if (is_relative_branch(code[pc].opcode) && code[pc].index <= pc)
            {
                try_return_body(movie, method, code, parent, gates[first], first, by_local,
                                scan_left, actions, code_left, true);
                /* EN: Compile smaller gates for continuation after a slice.
                 * RU: Скомпилировать меньшие входы для продолжения после порции. */
                return false;
            }
        }
    }
    return gates[first].exit != 0;
}
