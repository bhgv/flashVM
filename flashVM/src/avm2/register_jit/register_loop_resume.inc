/* Copyright (c) 2027 bhgv
 * EN: Keep scalar cells alive across bounded passages of the same native method.
 * RU: Сохранять скалярные ячейки между порциями одного машинного метода.
 */


/* EN: Own the transfer cells until return or exact ABC fallback. Each completed
 * passage synchronizes executed stores before polling the worker, GC and
 * debugger. A failed next admission leaves the already published frame intact.
 * RU: Хранить ячейки переноса до возврата или точного перехода к ABC. Каждый
 * завершённый проход переносит исполненные записи перед опросом работника,
 * GC и отладчика. Отказ следующего прохода сохраняет опубликованный кадр. */
template <class Cell>
FVM_Result run_sliced_return(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                             size_t first, const void *gc_frame)
{
    FVM_Context &context = *state.context;
    unsigned long remaining = register_work_left(context);
    if (remaining < header.maximum_work.fixed || !register_slice_allowed(state, header, first))
    {
        return FVM_OK;
    }

    Cell local[RegisterLoopInlineWords];
    fvm_detail::vector<Cell> expanded;
    try
    {
        if (header.words > RegisterLoopInlineWords)
        {
            expanded.resize(header.words);
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OK;
    }
    Cell *const words = expanded.empty() ? local : expanded.begin();
    if (!RegisterLoopFrame::capture(state, child, header, words, 0))
    {
        return FVM_OK;
    }

    size_t resume = 0;
    for (;;)
    {
        const unsigned long previous = context.avm1_steps;
        const unsigned long budget = std::min(remaining, FVM_AVM2_REGISTER_POLL_WORK);
        RegisterLoopFrame::execute(state, child, header, words, 0, 0, budget, 0, resume);
        if (state.returned)
        {
            return context.worker ? register_slice_checkpoint(state, state.next, gc_frame) : FVM_OK;
        }
        if (previous == context.avm1_steps)
        {
            return FVM_OK;
        }
        const FVM_Result status = register_slice_checkpoint(state, state.next, gc_frame);
        if (status != FVM_OK || !register_slice_allowed(state, header, first))
        {
            return status;
        }
        remaining = register_work_left(context);
        if (!remaining)
        {
            return FVM_OK;
        }
        resume = state.next + 2;
    }
}
