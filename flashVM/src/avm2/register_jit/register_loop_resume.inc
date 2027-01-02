/* Copyright (c) 2027 bhgv
 * EN: Keep scalar cells alive across bounded passages of the same native method.
 * RU: Сохранять скалярные ячейки между порциями одного машинного метода.
 */


/* [GC:] EN: Resolve receivers and dispatch again after a host checkpoint.
 * Refresh fields and indexed views in words. Never use an address saved by
 * the previous passage. On failure dispatch resumes at the published PC.
 * RU: Заново проверить получателей и методы после контрольной точки хоста.
 * Обновить поля и контейнеры в words. Не использовать адрес предыдущего прохода.
 * При отказе управление вернётся к уже опубликованной позиции ABC. */
template <class Cell>
bool refresh_sliced_members(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
                            Cell *words, RegisterBoundField *fields)
try
{
    if ((header.fields || header.calls) && !RegisterLoopFrame::admit(state, child, header, fields))
    {
        return false;
    }
    if (header.indexed)
    {
        return RegisterLoopFrame::capture(state, child, header, words, fields, true);
    }
    const unsigned char *const homes = child.source.begin() + sizeof(header);
    if (header.forward_calls)
    {
        for (size_t i = 0; i < header.homes; ++i)
        {
            RegisterHome home;
            std::memcpy(&home, homes + i * sizeof(home), sizeof(home));
            if (home.source == BooleanSource)
            {
                words[i + 1] = 0;
            }
        }
    }
    const unsigned char *const layouts = homes + header.homes * sizeof(RegisterHome);
    for (size_t i = 0; i < header.fields; ++i)
    {
        RegisterField field;
        RegisterHome home;
        std::memcpy(&field, layouts + i * sizeof(field), sizeof(field));
        std::memcpy(&home, homes + field.home * sizeof(home), sizeof(home));
        if (!capture_register_cell(words[field.home + 1], home, *fields[i].value))
        {
            return false;
        }
    }
    return true;
}
catch (const std::bad_alloc &)
{
    return false;
}


/* [GC:] EN: Own the transfer cells until return or exact ABC fallback. Each completed
 * passage synchronizes executed stores before polling the worker, GC and
 * debugger. A failed next admission leaves the already published frame intact.
 * RU: Хранить ячейки переноса до возврата или точного перехода к ABC. Каждый
 * завершённый проход переносит исполненные записи перед опросом работника,
 * GC и отладчика. Отказ следующего прохода сохраняет опубликованный кадр. */
template <class Cell>
FVM_Result run_sliced_region(Invocation &state, const FVM_JitCode &child, const RegisterLoopHeader &header,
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
    RegisterBoundField local_fields[RegisterLoopInlineFields];
    fvm_detail::vector<RegisterBoundField> expanded_fields;
    RegisterBoundField *fields = local_fields;
    const bool members = header.fields || header.calls;
    try
    {
        if (header.words > RegisterLoopInlineWords)
        {
            expanded.resize(header.words);
        }
        if (header.fields > RegisterLoopInlineFields)
        {
            expanded_fields.resize(header.fields);
            fields = expanded_fields.begin();
        }
        if (members && !RegisterLoopFrame::admit(state, child, header, fields))
        {
            return FVM_OK;
        }
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OK;
    }
    Cell *const words = expanded.empty() ? local : expanded.begin();
    if (!RegisterLoopFrame::capture(state, child, header, words, fields))
    {
        return FVM_OK;
    }

    size_t resume = 0;
    for (;;)
    {
        const unsigned long previous = context.avm1_steps;
        const unsigned long budget = std::min(remaining, FVM_AVM2_REGISTER_POLL_WORK);
        RegisterLoopFrame::execute(state, child, header, words, fields, 0, budget, 0, resume);
        if (state.returned)
        {
            return context.worker ? register_slice_checkpoint(state, state.next, gc_frame) : FVM_OK;
        }
        if (state.condition || previous == context.avm1_steps)
        {
            return FVM_OK;
        }
        const FVM_Result status = register_slice_checkpoint(state, state.next, gc_frame);
        const unsigned char *outcome = reinterpret_cast<const unsigned char *>(words);
        const bool missed = header.indexed && outcome[RegisterLeafIndexMissOffset] == RegisterLeafIndexMiss;
        if (status != FVM_OK || missed || !register_slice_allowed(state, header, first) ||
            (header.forward_calls && (context.avm2_trace_level || fvm_sampler_active(context))))
        {
            return status;
        }
        remaining = register_work_left(context);
        if (!remaining || ((members || header.indexed) && !refresh_sliced_members(state, child, header, words, fields)))
        {
            return FVM_OK;
        }
        resume = register_leaf_resume(state.next);
    }
}
