/* Copyright (c) 2026 bhgv
 * EN: Select returning AVM2 methods for one bounded forward register region.
 * RU: Выбирать методы AVM2 с возвратами для одного ограниченного прямого регистрового участка.
 */


/* EN: Compile a callback-free forward body through its returns. The normal
 * receiver scope prologue and any failed guards still use ABC dispatch.
 * RU: Скомпилировать прямое тело без обратных вызовов до возвратов включительно.
 * Ввод области получателя и отказы проверок обслуживает диспетчер ABC. */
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
    scan_left -= length;
    RegisterLoop loop = RegisterLoop();
    loop.once = loop.returns = true;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    if (lower_register_flow(state, code, first, method.length, true, true) &&
        loop.maximum_work.fixed <= FVM_AVM2_REGISTER_POLL_WORK && !loop.maximum_work.expression &&
        state.by_length.empty() && (useful_region(loop) || !loop.calls.empty()) && stable_register_inputs(state))
    {
        if (loop.blocks.size() == 1 && !loop.inline_labels)
        {
            loop.blocks.clear();
        }
        emit_register_region(state, parent, gates[first], first, method.length, actions, code_left);
    }
    reset_register_locals(loop, by_local);
    return gates[first].exit != 0;
}
