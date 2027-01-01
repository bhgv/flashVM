/* Copyright (c) 2027 bhgv
 * [GC:] EN: Pass live receivers and keys to shared property implementations.
 * RU: Передавать удерживаемые получатель и ключ общей реализации свойств.
 */


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::read(Invocation &state, size_t first, bool copy)
{
    state.next = first;
    const Instruction *code = state.operations + first;
    const bool indexed = code[1].opcode == GetLocal;
    const size_t loads = indexed ? 3 : 2;
    const size_t stores = copy ? 3 : 1;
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
    if (!direct_interval(state, stores))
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
        if (copy)
        {
            activation.store_local(code[loads + 2].index, value);
        }
        state.steps += stores;
        state.next += stores;
    }
    return status;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_read(FVM_JitInvocation *frame, unsigned int plan)
{
    return RegisterLoopFrame::read(*static_cast<Invocation *>(frame), plan & ~FVM_READ_COPY, (plan & FVM_READ_COPY) != 0);
}
