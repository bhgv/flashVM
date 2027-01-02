/* Copyright (c) 2027 bhgv
 * [GC:] EN: Reify a suspended inline frame from native cells and caller roots.
 * RU: Восстановить остановленный встроенный кадр из ячеек и корней вызывающего.
 */


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::resume_nested(Invocation &state, const FVM_JitCode &child,
                                            const RegisterLoopHeader &header, const double *words, size_t index)
try
{
    const unsigned char *const exits = child.source.begin() + header.nested_offset;
    RegisterNestedExit exit;
    std::memcpy(&exit, exits + index * sizeof(exit), sizeof(exit));
    const unsigned char *const maps = exits + header.nested_exits * sizeof(exit);
    Activation &caller = state.activation;
    const Method &method = caller.script_.movie.methods[exit.method];
    fvm_detail::vector<FVM_Value> locals(method.locals);
    for (size_t i = 0; i < method.locals; ++i)
    {
        RegisterNestedLocal transfer;
        std::memcpy(&transfer, maps + (exit.locals + i) * sizeof(transfer), sizeof(transfer));
        if (transfer.selector)
        {
            locals[i] = caller.locals_[static_cast<size_t>(words[transfer.cell]) - 1];
        }
        else if (transfer.cell)
        {
            fvm_value_number(&locals[i], words[transfer.cell]);
        }
        else if (transfer.root != NoRegisterValue)
        {
            locals[i] = caller.locals_[transfer.root];
        }
        else
        {
            fvm_value_undefined(&locals[i]);
        }
    }
    FVM_ValueVectorRootScope roots(state.context, locals);
    unsigned long spent, start;
    std::memcpy(&spent, words + header.words - sizeof(spent) / sizeof(*words), sizeof(spent));
    std::memcpy(&start, words + exit.work_cell, sizeof(start));
    const InlineContinuation resume = {locals.begin(), exit.pc, spent - start};
    FVM_Value ignored;
    const FVM_Result result = Activation::invoke(caller.script_, exit.method, locals[0], method.parameter_count,
        locals.begin() + 1, caller.available_, caller.depth_ + 1, ignored, 0, 0, &resume);
    state.condition = result == FVM_OK && state.next == header.exit && !header.returns;
    return result;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
