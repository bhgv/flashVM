/* Copyright (c) 2027 bhgv
 * [GC:] EN: Reify a suspended inline frame from native cells and caller roots.
 * RU: Восстановить остановленный встроенный кадр из ячеек и корней вызывающего.
 */


/* [GC:] EN: Read Number cells or values retained by the real caller into values.
 * RU: Прочитать в values числа из ячеек и ссылки из корней реального вызывающего. */
void read_nested_values(const FVM_Value *locals, const double *words, const unsigned char *map,
                        fvm_detail::vector<FVM_Value> &values)
{
    for (size_t i = 0; i < values.size(); ++i)
    {
        RegisterNestedValue transfer;
        std::memcpy(&transfer, map + i * sizeof(transfer), sizeof(transfer));
        if (transfer.selector)
        {
            values[i] = locals[static_cast<size_t>(words[transfer.cell]) - 1];
        }
        else if (transfer.cell)
        {
            fvm_value_number(&values[i], words[transfer.cell]);
        }
        else if (transfer.root != NoRegisterValue)
        {
            values[i] = locals[transfer.root];
        }
        else
        {
            fvm_value_undefined(&values[i]);
        }
    }
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::resume_nested(Invocation &state, const FVM_JitCode &child,
                                            const RegisterLoopHeader &header, const double *words, size_t index)
try
{
    const unsigned char *const exits = child.source.begin() + header.nested_offset;
    RegisterNestedExit exit;
    std::memcpy(&exit, exits + index * sizeof(exit), sizeof(exit));
    RegisterNestedExit outer = exit;
    const bool wrapped = exit.parent != NoRegisterValue;
    if (wrapped)
    {
        std::memcpy(&outer, exits + exit.parent * sizeof(outer), sizeof(outer));
    }
    const unsigned char *const maps = exits + header.nested_exits * sizeof(exit);
    Activation &caller = state.activation;
    const FVM_AVM2Movie &movie = caller.script_.movie;
    const Method &method = movie.methods[outer.method];
    fvm_detail::vector<FVM_Value> values(method.locals + outer.operands);
    read_nested_values(caller.locals_.begin(), words, maps + outer.locals * sizeof(RegisterNestedValue), values);
    FVM_ValueVectorRootScope roots(state.context, values);
    const size_t inner_locals = movie.methods[exit.method].locals;
    fvm_detail::vector<FVM_Value> inner_values(wrapped ? inner_locals + exit.operands : 0);
    read_nested_values(caller.locals_.begin(), words, maps + exit.locals * sizeof(RegisterNestedValue), inner_values);
    FVM_ValueVectorRootScope inner_roots(state.context, inner_values);
    for (size_t i = method.locals; i < values.size(); ++i)
    {
        caller.stack_.push_back(values[i]);
    }
    unsigned long steps;
    std::memcpy(&steps, words + exit.work_cell, sizeof(steps));
    const InlineContinuation inner = {inner_values.begin(), exit.pc, steps, 0, 0, 0, exit.method, exit.discard};
    const InlineContinuation resume = {values.begin(), outer.pc, wrapped ? outer.pc : steps,
        wrapped ? inner_values.begin() + inner_locals : 0, wrapped ? exit.operands : 0, wrapped ? &inner : 0,
        outer.method, outer.discard};
    FVM_Value returned;
    const FVM_Result result = Activation::invoke(caller.script_, outer.method, values[0], method.parameter_count,
        values.begin() + 1, caller.available_, caller.depth_ + 1, returned, 0, 0, &resume);
    if (result == FVM_OK && !outer.discard)
    {
        caller.stack_.push_back(returned);
    }
    state.condition = result == FVM_OK && state.next == header.exit && !header.returns;
    return result;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
