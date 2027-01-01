/* Copyright (c) 2027 bhgv
 * [GC:] EN: Pass live receivers and keys to shared property implementations.
 * RU: Передавать удерживаемые получатель и ключ общей реализации свойств.
 */


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::read(Invocation &state, size_t first, unsigned int flags)
{
    state.next = first;
    const Instruction *code = state.operations + first;
    const bool indexed = code[1].opcode == GetLocal;
    const size_t loads = indexed ? 3 : 2;
    const bool test = (flags & FVM_READ_BRANCH) != 0;
    const unsigned int tail = flags / FVM_READ_PCS;
    const bool invert = test && (tail & FVM_TEST_NOT);
    const bool convert = test && (tail & (FVM_TEST_NOT | FVM_TEST_BOOLEAN));
    const bool copy = test ? (tail & FVM_TEST_COPY) != 0 : (flags & FVM_READ_COPY) != 0;
    const size_t stores = 1 + (test ? 2 : 0) + (convert ? 3 : 0) + (copy ? 2 : 0);
    if (!direct_interval(state, loads + stores))
    {
        return FVM_OK;
    }
    Activation &activation = state.activation;
    const Instruction &access = code[loads - 1];
    if (state.diagnostic)
    {
        state.diagnostic->locate(access);
    }
    state.next += loads;
    state.steps += loads;
    FVM_Result status = activation.script_.work.step(loads);
    if (status != FVM_OK)
    {
        return status;
    }
    state.context->gc_background.frame = 0;
    const FVM_Value &receiver = activation.locals_[code[0].index];
    FVM_Value value;
    status = indexed ?
        activation.public_property(access, receiver, activation.locals_[code[1].index], 0, value) :
        activation.read_property(receiver, activation.script_.movie.properties[access.index], value);
    if (status != FVM_OK)
    {
        return status;
    }
    /* [GC:] EN: Guest code may have run. Materialize the stack only on exit
     * to the original store. No callback can separate the successful stores.
     * RU: После геттера восстановить стек только для выхода к штатной записи.
     * Между успешными записями нет обратных вызовов. */
    FVM_Value decision;
    if (test)
    {
        decision = value;
    }
    if (!direct_interval(state, stores) || (test && (decision.metatable ||
        (decision.type != FVM_VALUE_BOOLEAN && coerce(state.context, decision, BooleanType) != FVM_OK))))
    {
        activation.stack_.push_back(value);
        return FVM_OK;
    }
    if (state.diagnostic)
    {
        state.diagnostic->locate(code[loads + stores - 1]);
    }
    status = activation.script_.work.step(stores);
    if (status == FVM_OK)
    {
        activation.store_local(code[loads].index, value);
        size_t cursor = loads + 2;
        if (convert)
        {
            if (invert)
            {
                fvm_value_boolean(&decision, !decision.boolean);
            }
            activation.store_local(code[cursor + 1].index, decision);
            cursor += 3;
        }
        if (copy)
        {
            activation.store_local(code[cursor].index, convert ? decision : value);
        }
        state.steps += stores;
        state.next += stores;
        if (test)
        {
            const Instruction &branch = code[loads + stores - 1];
            state.condition = (decision.boolean != 0) == (branch.opcode == IfTrue);
            if (state.condition)
            {
                state.next = branch.index;
            }
        }
    }
    return status;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_read(FVM_JitInvocation *frame, unsigned int plan)
{
    return RegisterLoopFrame::read(*static_cast<Invocation *>(frame), plan % FVM_READ_PCS, plan & ~(FVM_READ_PCS - 1U));
}
