/* Copyright (c) 2027 bhgv
 * [GC:] EN: Reify a suspended inline frame from native cells and caller roots.
 * RU: Восстановить остановленный встроенный кадр из ячеек и корней вызывающего.
 */


/* [GC:] EN: Read Number cells or values retained by the real caller into values.
 * RU: Прочитать в values числа из ячеек и ссылки из корней реального вызывающего. */
void read_nested_values(const FVM_Value *locals, const double *words, const unsigned char *map,
                        FVM_Value *values, size_t count)
{
    for (size_t i = 0; i < count; ++i)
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
    const unsigned char *const maps = exits + header.nested_exits * sizeof(RegisterNestedExit);
    Activation &caller = state.activation;
    const FVM_AVM2Movie &movie = caller.script_.movie;
    fvm_detail::vector<RegisterNestedExit> chain;
    size_t cells = 0;
    while (index != NoRegisterValue)
    {
        RegisterNestedExit exit;
        std::memcpy(&exit, exits + index * sizeof(exit), sizeof(exit));
        chain.push_back(exit);
        cells += movie.methods[exit.method].locals + exit.stack + exit.operands;
        index = exit.parent;
    }
    fvm_detail::vector<FVM_Value> values(cells);
    fvm_detail::vector<InlineContinuation> continuations(chain.size());
    FVM_Value *current = values.begin();
    const FVM_Value *operands = 0;
    size_t operand_count = 0;
    for (size_t i = 0; i < chain.size(); ++i)
    {
        const RegisterNestedExit &exit = chain[i];
        const size_t locals = movie.methods[exit.method].locals;
        const size_t count = locals + exit.stack + exit.operands;
        read_nested_values(caller.locals_.begin(), words, maps + exit.locals * sizeof(RegisterNestedValue), current, count);
        unsigned long steps = exit.pc;
        if (exit.work_cell)
        {
            std::memcpy(&steps, words + exit.work_cell, sizeof(steps));
            if (i)
            {
                steps -= exit.refund_frame;
            }
        }
        const InlineContinuation resume = {current, exit.pc, steps, i ? operands : current + locals,
            i ? operand_count : exit.stack, i ? &continuations[i - 1] : 0, exit.method, exit.discard, exit.at_header};
        continuations[i] = resume;
        operands = current + locals + exit.stack;
        operand_count = exit.operands;
        current += count;
    }
    FVM_ValueVectorRootScope roots(state.context, values);
    for (size_t i = 0; i < operand_count; ++i)
    {
        caller.stack_.push_back(operands[i]);
    }
    const InlineContinuation &resume = continuations.back();
    const Method &method = movie.methods[resume.method];
    FVM_Value returned;
    const FVM_Result result = Activation::invoke(caller.script_, resume.method, resume.locals[0], method.parameter_count,
        resume.locals + 1, caller.available_, caller.depth_ + 1, returned, 0, 0, &resume);
    if (result == FVM_OK && !resume.discard)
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
