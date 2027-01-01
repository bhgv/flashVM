/* Copyright (c) 2027 bhgv
 * [GC:] EN: Run a callback-free test on the rooted frame. Publish only
 * after all input guards have succeeded, keeping both continuation labels.
 * RU: Выполнить проверку без обратных вызовов на удерживаемом кадре.
 * Записать результаты лишь после всех проверок, сохраняя обе точки выхода.
 */


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::compare(Invocation &state, size_t offset)
{
    typedef unsigned int (*Compare)(const FVM_Value *, double *);
    const FVM_JitCode &group = *state.code->blocks.back().code;
    RegisterCompareLeaf plan;
    std::memcpy(&plan, group.source.begin() + offset, sizeof(plan));
    const RegisterDrawLeaf &values = plan.values;
    state.next = values.first;
    const size_t count = plan.exit - values.first;
    if (!direct_interval(state, count))
    {
        return FVM_OK;
    }
    Activation &activation = state.activation;
    const Instruction *code = state.operations;
    if (plan.flags & FVM_COMPARE_NULL)
    {
        const FVM_Value &other = activation.locals_[plan.input];
        if (other.metatable || (code[values.call].opcode == Equals && xml_value(state.context, other)))
        {
            return FVM_OK;
        }
    }
    const unsigned char *entry = static_cast<const unsigned char *>(group.memory) + values.entry;
    Compare evaluate = 0;
    std::memcpy(&evaluate, &entry, sizeof(evaluate));
    double outputs[FVM_DRAW_SAVED];
    const unsigned int flags = evaluate(activation.locals_.begin(), outputs);
    if (!(flags & FVM_COMPARE_ADMIT))
    {
        return FVM_OK;
    }
    const Instruction &branch = code[plan.exit - 1];
    if (state.diagnostic)
    {
        state.diagnostic->locate(branch);
    }
    const FVM_Result status = activation.script_.work.step(count);
    if (status != FVM_OK)
    {
        return status;
    }
    ++state.context->execution_mode.stats.native_entries;
    ++state.context->execution_mode.abc_register_regions;
    FVM_Value value;
    if (plan.flags & FVM_COMPARE_NULL)
    {
        fvm_value_undefined(&value);
        if (code[values.first].opcode == PushNull)
        {
            value.type = FVM_VALUE_NULL;
        }
        activation.store_local(code[values.first + 1].index, value);
    }
    for (unsigned int i = 0; i < values.stores; ++i)
    {
        fvm_value_number(&value, outputs[i]);
        activation.store_local(values.targets[i], value);
    }
    if (plan.flags & FVM_COMPARE_STORES)
    {
        state.steps += count;
        state.next = plan.exit;
        return FVM_OK;
    }
    const bool decision = (flags & FVM_COMPARE_FINAL) != 0;
    if (!(plan.flags & FVM_COMPARE_DIRECT))
    {
        size_t pc = values.call + 1;
        fvm_value_boolean(&value, flags & FVM_COMPARE_RAW);
        activation.store_local(code[pc].index, value);
        pc += 2;
        if (plan.flags & (FVM_TEST_BOOLEAN | FVM_TEST_NOT))
        {
            fvm_value_boolean(&value, decision);
            activation.store_local(code[pc + 1].index, value);
            pc += 3;
        }
        if (plan.flags & FVM_TEST_COPY)
        {
            activation.store_local(code[pc].index, value);
        }
    }
    state.steps += count;
    state.condition = decision != (branch.opcode == IfFalse);
    state.next = state.condition ? branch.index : plan.exit;
    return FVM_OK;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_compare(FVM_JitInvocation *frame, unsigned int offset)
{
    return RegisterLoopFrame::compare(*static_cast<Invocation *>(frame), offset);
}
