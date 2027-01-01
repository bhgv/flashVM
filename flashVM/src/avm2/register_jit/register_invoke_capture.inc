/* Copyright (c) 2027 bhgv
 * EN: Check rooted inputs and call the pure SysV leaf without opening a guest frame.
 * RU: Проверить удерживаемые входы и вызвать чистый блок SysV без гостевого кадра.
 */


/* EN: Read the record in group at offset. Verify all numeric inputs, guest
 * frame bytes, logical depth and budget. A miss returns zero work and no effects.
 * RU: Прочитать запись group по offset. Проверить числа, память гостевых
 * кадров, логическую глубину и бюджет. При отказе нет работы и эффектов. */
static RegisterInvokeResult call_bounded_result(Script &script, const FVM_JitCode &group, size_t offset,
                                                 const FVM_Value *locals, size_t available, size_t depth,
                                                 unsigned long budget, RegisterDrawOutput *output = 0,
                                                 RegisterInvokeStores *stores = 0)
{
    const RegisterInvokeResult miss = {0, 0};
    const unsigned char *const source = group.source.begin() + offset;
    RegisterInvokeNumeric record;
    std::memcpy(&record, source, sizeof(record));
    if (!budget || record.bytes > available || record.depth >= FVM_AVM1_MAX_SCRIPT_DEPTH - depth ||
        !bind_register_calls(script, locals, source + sizeof(record) + record.homes * sizeof(RegisterHome), record.calls))
    {
        return miss;
    }
    double words[RegisterLoopInlineWords];
    fvm_detail::vector<double> expanded;
    double *cells = words;
    if (record.words > RegisterLoopInlineWords)
    {
        try
        {
            expanded.resize(record.words);
        }
        catch (const std::bad_alloc &)
        {
            return miss;
        }
        cells = expanded.begin();
    }
    for (size_t i = 0; i < record.homes; ++i)
    {
        RegisterHome home;
        std::memcpy(&home, source + sizeof(record) + i * sizeof(home), sizeof(home));
        if (home.source == LocalSource && home.read_before_write && !capture_number(locals[home.slot], cells[i + 1]))
        {
            return miss;
        }
    }
    typedef RegisterInvokeResult (*CallLeaf)(double *, unsigned long);
    CallLeaf leaf;
    const unsigned char *const entry = static_cast<const unsigned char *>(group.memory) + record.entry;
    std::memcpy(&leaf, &entry, sizeof(leaf));
    const RegisterInvokeResult result = leaf(cells, budget);
    if (result.work && record.outputs && output)
    {
        std::memcpy(output->arguments, cells + record.output_cell, record.outputs * sizeof(double));
        for (size_t i = 0; stores && i < record.homes; ++i)
        {
            RegisterHome home;
            std::memcpy(&home, source + sizeof(record) + i * sizeof(home), sizeof(home));
            if (home.source == LocalSource && home.written && home.slot != NoRegisterValue)
            {
                const RegisterInvokeStore written = {home.slot, cells[i + 1]};
                stores->items[stores->count++] = written;
            }
        }
    }
    return result;
}
