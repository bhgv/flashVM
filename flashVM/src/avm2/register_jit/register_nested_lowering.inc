/* Copyright (c) 2027 bhgv
 * [GC:] EN: Describe a stack-neutral native exit from one long counted callee.
 * RU: Описывать выход из длинного встроенного цикла с пустым стеком операндов.
 */

namespace
{

/* EN: Allocate a private transfer cell. Only the nested exit reads it.
 * RU: Выделить временную ячейку переноса. Её читает только вложенный выход. */
size_t nested_home(RegisterLoop &loop)
{
    const RegisterHome home = {NoRegisterValue, false, false, false, NestedSource};
    loop.homes.push_back(home);
    return loop.homes.size() - 1;
}


/* EN: Test whether the counted graph can outgrow a machine passage. Dynamic
 * endpoints use the original ABC arithmetic and the emitted per-passage checks.
 * RU: Проверить, может ли счётный граф превысить квант. При переменных границах
 * сохраняется арифметика ABC и проверяется остаток работы в машинном коде. */
bool needs_nested_exit(const RegisterLowering &state, size_t start, const fvm_detail::vector<size_t> &starts,
                       const fvm_detail::vector<RegisterCountedCycle> &cycles)
{
    const RegisterInlineFrame &frame = *state.frame;
    if ((frame.parent && frame.parent->call_pc == NoRegisterValue) || state.suspend_call == NoRegisterValue || start != 2 ||
        frame.method.length > FVM_AVM2_REGISTER_POLL_WORK)
    {
        return false;
    }
    size_t available = FVM_AVM2_REGISTER_POLL_WORK - frame.method.length;
    for (size_t i = 0; i < cycles.size(); ++i)
    {
        const RegisterCountedCycle &cycle = cycles[i];
        const size_t span = starts[cycle.latch + 1] - starts[cycle.header];
        const size_t repeats = cycle.trips ? cycle.trips - 1 : 0;
        if (cycle.range.initial.local != NoRegisterValue || cycle.range.limit.local != NoRegisterValue ||
            repeats > available / span)
        {
            return true;
        }
        available -= span * repeats;
    }
    return false;
}


/* [GC:] EN: Describe a machine value as a Number or a value still rooted in the caller.
 * RU: Описать машинное значение как Number или значение, удерживаемое вызывающим. */
void transfer_nested_operand(RegisterLowering &state, const RegisterOperand &operand, size_t word)
{
    RegisterLoop &loop = state.loop;
    const bool scalar = word != NoRegisterValue;
    const size_t source = scalar ? word : operand.selector;
    RegisterNestedValue transfer = {0, operand.receiver, !scalar && source != NoRegisterValue};
    if (source != NoRegisterValue)
    {
        transfer.cell = nested_home(loop) + 1;
        register_write(state, transfer.cell - 1, source);
    }
    loop.nested_locals.push_back(transfer);
}


/* [GC:] EN: Export one frame's locals and the surviving operands in its caller.
 * RU: Выгрузить локальные кадра и оставшиеся операнды его вызывающего. */
void transfer_nested_frame(RegisterLowering &state, const RegisterInlineFrame &frame,
                           const fvm_detail::vector<RegisterOperand> &operands)
{
    for (size_t i = 0; i < frame.locals.size(); ++i)
    {
        const RegisterOperand &operand = frame.locals[i];
        const size_t home = frame.homes[i];
        const size_t word = operand.word != NoRegisterValue && home != NoRegisterValue ? register_read(state, home) : operand.word;
        transfer_nested_operand(state, operand, word);
    }
    for (size_t i = 0; i < operands.size(); ++i)
    {
        transfer_nested_operand(state, operands[i], operands[i].word);
    }
}


/* [GC:] EN: On insufficient work, export each live local without dropping
 * caller roots. Store operands beneath the call alongside the callee locals.
 * Leave the guard's immediate for the later control-flow work pass.
 * RU: При нехватке работы выгрузить живые локальные, сохранив корни
 * вызывающего. Сохранить оставшиеся операнды вместе с локальными метода.
 * Предел проверки заполнить после вычисления работы по графу.
 */
bool emit_nested_checkpoint(RegisterLowering &state, InlineBlock &block, size_t pc, size_t work_cell,
                            const fvm_detail::vector<RegisterOperand> &operands, bool discard)
{
    RegisterLoop &loop = state.loop;
    const RegisterInlineFrame &frame = *state.frame;
    const RegisterInlineFrame *const wrapper = frame.parent;
    const size_t wrappers = wrapper ? wrapper->locals.size() + wrapper->caller_operands->size() : 0;
    const size_t values = frame.locals.size() + operands.size() + wrappers;
    if (values > state.scan_left)
    {
        return false;
    }
    state.scan_left -= values;
    const size_t proceed = loop.inline_labels++;
    register_inline_control(loop, RegisterInlineBudget, proceed);
    block.checkpoint = loop.instructions.size();
    size_t parent = NoRegisterValue;
    size_t refund = 0;
    if (wrapper)
    {
        const size_t next = wrapper->call_pc + 1;
        parent = loop.nested_exits.size();
        refund = wrapper->method.length - next;
        const RegisterNestedExit pending = {static_cast<size_t>(&wrapper->method - state.movie.methods.begin()), next,
            state.suspend_call + 1, 0, loop.inline_work, 0, loop.nested_locals.size(), wrapper->caller_operands->size(),
            NoRegisterValue, 0, wrapper->discard_result};
        loop.nested_exits.push_back(pending);
        transfer_nested_frame(state, *wrapper, *wrapper->caller_operands);
    }
    const size_t id = loop.nested_exits.size();
    const RegisterNestedExit exit = {static_cast<size_t>(&frame.method - state.movie.methods.begin()), pc,
        state.suspend_call + 1, 0, loop.inline_work, work_cell, loop.nested_locals.size(), operands.size(), parent,
        refund, discard};
    loop.nested_exits.push_back(exit);
    transfer_nested_frame(state, frame, operands);
    register_inline_control(loop, RegisterInlineSuspend, id);
    register_inline_control(loop, RegisterInlineLabel, proceed);
    return true;
}


/* EN: Bound the longest path until the next check or return. A checked
 * successor reserves its own work, including any straight inlined helpers.
 * RU: Ограничить самый длинный путь до следующей проверки или возврата.
 * Проверяемый преемник резервирует свою работу вместе с прямыми вызовами. */
bool reserve_nested_passages(RegisterLoop &loop, const fvm_detail::vector<InlineBlock> &blocks, RegisterWork &entry)
{
    fvm_detail::vector<size_t> work(blocks.size() + 1);
    for (size_t i = blocks.size(); i > 0; --i)
    {
        const InlineBlock &block = blocks[i - 1];
        if (!block.live)
        {
            continue;
        }
        const size_t taken = block.taken >= i ? work[block.taken] : 0;
        const size_t path = std::max(taken, work[block.next]);
        if (block.cost.expression || block.cost.fixed > FVM_AVM2_REGISTER_POLL_WORK - path)
        {
            return false;
        }
        const size_t required = block.cost.fixed + path;
        if (block.checkpoint)
        {
            loop.instructions[block.checkpoint - 1].literal = static_cast<double>(required);
        }
        else
        {
            work[i - 1] = required;
        }
    }
    const RegisterWork prefix = {work[0], 0};
    return combine_register_work(loop, WorkAdd, entry, prefix);
}


/* EN: A previously undefined local must still be undefined at a repeat.
 * RU: Слот, не определённый при первом входе, остаётся таким при повторе. */
bool exact_nested_repeat(const RegisterInlineFrame &frame, const InlineBlock &header)
{
    for (size_t i = 0; i < frame.locals.size(); ++i)
    {
        const RegisterOperand &before = header.locals[i], &after = frame.locals[i];
        if (before.word == NoRegisterValue && before.receiver == NoRegisterValue &&
            (after.word != NoRegisterValue || after.receiver != NoRegisterValue))
        {
            return false;
        }
    }
    return true;
}

}
