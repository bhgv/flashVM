/* Copyright (c) 2027 bhgv
 * EN: Assemble mixed numeric loops and bounded call leaves using the same scalar allocator.
 * RU: Собирать смешанные циклы и ограниченные вызовы общим размещением скаляров.
 */

/* EN: Append the leaf for loop, returning its transfer size in words. The byte
 * budget applies to the whole mapping, including earlier leaves in bytes.
 * RU: Дописать блок loop и вернуть размер буфера в words. Бюджет байтов
 * относится ко всему отображению, включая уже записанные блоки в bytes. */
static bool emit_number_body(const RegisterLoop &loop, Bytes &bytes, size_t &words, size_t available_bytes)
{
    MixedRegisters registers;
    assign_mixed(loop, registers, words);
    const bool selective = loop.once && !loop.indexed && !loop.unary && !loop.binary && loop.texts.empty();
    const WordSaves saved(registers.values, registers.word.begin(), selective);
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    append(bytes, entry);
    saved.emit(bytes, false);
    if (!loop.texts.empty())
    {
        const unsigned char frame[] = {0x49, 0x89, 0xd7}; /* mov r15,rdx */
        append(bytes, frame);
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const Location home = registers.homes[i];
        /* EN: Re-entry also reloads the locals defined by earlier passages.
         * RU: При повторном входе загрузить также локальные из прежних проходов. */
        if (home.reg != NoMachineRegister &&
            (loop.sliced || (!loop.returns && loop.write_predicates.empty()) || loop.homes[i].read_before_write))
        {
            const Location memory = {NoMachineRegister, i + 1};
            if (loop.homes[i].word)
            {
                move_word(bytes, home, memory, sizeof(double));
            }
            else
            {
                move(bytes, home, memory);
            }
        }
    }
    Flow flow(bytes, loop, words, sizeof(double));
    InlineFlow inlined(bytes, loop.inline_labels, loop.bounded_calls);
    const size_t start = bytes.size();
    IndexExits exits(loop.index_exits);
    size_t cursor = 0;
    const bool branching = !loop.blocks.empty();
    const size_t blocks = branching ? loop.blocks.size() : 1;
    for (size_t i = 0; i < blocks; ++i)
    {
        if (branching)
        {
            flow.begin(i);
        }
        const size_t end = branching ? loop.blocks[i].end : loop.instructions.size();
        for (; cursor < end; ++cursor)
        {
            const RegisterInstruction &op = loop.instructions[cursor];
            if (op.opcode == RegisterInlineBranch)
            {
                const RegisterInlineEdge &edge = loop.inline_edges[op.home];
                inlined.branch(edge, compare(bytes, edge.condition, registers));
            }
            else if (op.opcode == RegisterInlineSuspend)
            {
                flow.nested_exit(op.home);
            }
            else if (!inlined.emit(op))
            {
                instruction(bytes, op, registers, loop, exits.branches);
                flow.record_write(op);
                exits.record(cursor);
            }
            if (bytes.size() > available_bytes)
            {
                return false;
            }
        }
        if (branching)
        {
            flow.edge(i, compare(bytes, loop.blocks[i].condition, registers));
        }
        else if (loop.once)
        {
            if (!loop.bounded_calls)
            {
                complete_region(bytes);
            }
        }
        else
        {
            debit_iteration(bytes);
            linear_back_edge(bytes, loop.condition, compare(bytes, loop.condition, registers), start);
        }
    }
    inlined.finish();
    const size_t writeback = branching ? flow.finish() : bytes.size();
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const Location home = registers.homes[i];
        const RegisterHome &value = loop.homes[i];
        const bool output = i + 1 >= loop.return_cell && i + 1 - loop.return_cell < loop.result_count;
        const bool local = loop.bounded_calls && loop.result_count && value.source == LocalSource &&
            value.slot != NoRegisterValue;
        if (value.written && value.source != InlineSource && value.source != InlineReceiverSource &&
            home.reg != NoMachineRegister &&
            (!loop.returns || loop.sliced || i + 1 == loop.return_cell || output || local))
        {
            const Location memory = {NoMachineRegister, i + 1};
            if (loop.homes[i].word)
            {
                move_word(bytes, memory, home, sizeof(double));
            }
            else
            {
                move(bytes, memory, home);
            }
        }
    }
    if (loop.bounded_calls)
    {
        const Location result = {LeftNumber, 0};
        move(bytes, result, registers.homes[loop.return_cell - 1]);
        inlined.finish_bounded();
    }
    else
    {
        const unsigned char exit[] = {0x48, 0x89, 0xf0}; /* mov rax,rsi */
        append(bytes, exit);
    }
    saved.emit(bytes, true);
    bytes.push_back(FVM_JIT_RET);
    exits.finish(bytes, writeback);
    return bytes.size() <= available_bytes;
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
bool register_x64::emit_bounded_call(const RegisterLoop &loop, Bytes &bytes, size_t &words, size_t available_bytes)
{
    return emit_number_body(loop, bytes, words, available_bytes);
}


/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool emit_number_loop(const RegisterLoop &loop, FVM_JitCode &child, size_t &words, size_t available_bytes)
{
    Bytes bytes;
    if (!emit_number_body(loop, bytes, words, available_bytes) ||
        fvm_port_code_create(bytes.begin(), bytes.size(), &child.memory, &child.mapped) != FVM_OK)
    {
        return false;
    }
    child.bytes = bytes.size();
    return true;
}
