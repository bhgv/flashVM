/* Copyright (c) 2027 bhgv
 * [GC:] EN: Lower a single latched loop over the live operands of a restored frame.
 * RU: Переводить цикл с одним обратным ребром над живыми операндами восстановленного кадра.
 */

/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void compile_register_stack(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                            FVM_JitCode &parent, size_t first, size_t depth, unsigned int aliases, size_t code_left)
{
    const size_t limit = std::min(method.length - 1, first + FVM_AVM2_REGISTER_POLL_WORK);
    size_t last = first;
    for (; last < limit; ++last)
    {
        const Opcode opcode = operations[last].opcode;
        if (is_relative_branch(opcode) || opcode == LookUpSwitch || opcode == ReturnVoid ||
            opcode == ReturnValue || opcode == Throw)
        {
            break;
        }
    }
    if (last == limit || last == first || !is_relative_branch(operations[last].opcode) ||
        operations[last].opcode == Jump || operations[last].index != first)
    {
        return;
    }
    size_t scan_left = FVM_JIT_MAX_ACTIONS - (last + 1 - first);
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    RegisterLoop loop = RegisterLoop();
    loop.binary64 = true;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    size_t homes[FVM_AVM2_REGISTER_STACK_LIMIT];
    std::fill(homes, homes + depth, NoRegisterValue);
    for (size_t i = 0; i < depth; ++i)
    {
        if (aliases & (1U << i))
        {
            RegisterOperand operand;
            operand.receiver = 0;
            state.stack.push_back(operand);
        }
        else
        {
            const RegisterHome home = {i, true, false, false, StackSource};
            homes[i] = loop.homes.size();
            loop.homes.push_back(home);
            state.stack.push_back(RegisterOperand(register_read(state, homes[i])));
        }
    }
    if (!lower_register_block(state, operations, first, last, true, loop.condition, Nop, NoRegisterValue, true) ||
        state.stack.size() != depth || loop.indexed || loop.unary || loop.binary || !loop.texts.empty() ||
        loop.routed_work.fixed || loop.routed_work.expression || !stable_register_inputs(state) ||
        (aliases && by_local[0] != NoRegisterValue && loop.homes[by_local[0]].written))
    {
        return;
    }
    for (size_t i = 0; i < depth; ++i)
    {
        const RegisterOperand &value = state.stack[i];
        if (homes[i] == NoRegisterValue)
        {
            if (value.receiver != 0 || value.selector != NoRegisterValue || value.word != NoRegisterValue || value.text)
            {
                return;
            }
        }
        else if (value.word != NoRegisterValue)
        {
            register_write(state, homes[i], value.word);
        }
        else
        {
            return;
        }
    }
    loop.maximum_work.fixed = last + 1 - first + loop.inline_work;
    if (loop.maximum_work.fixed <= FVM_AVM2_REGISTER_POLL_WORK)
    {
        RegisterLoopGate gate = RegisterLoopGate();
        size_t actions = 1;
        emit_register_region(state, parent, gate, first, last + 1, actions, code_left);
    }
}
