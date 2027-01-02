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


/* EN: A proved long self-loop has one entry and one stack-neutral resume.
 * RU: Доказанный длинный цикл с одним блоком имеет один вход и пустой стек при продолжении. */
size_t prepare_nested_exit(RegisterLowering &state, size_t start, const fvm_detail::vector<size_t> &starts,
                           const fvm_detail::vector<RegisterCountedCycle> &cycles, bool discard)
{
    const RegisterInlineFrame &frame = *state.frame;
    if (frame.parent || !discard || state.suspend_call == NoRegisterValue || start != 2 || starts.size() != 4 ||
        cycles.size() != 1 || cycles[0].header != 1 || cycles[0].latch != 1 || cycles[0].range.top_tested ||
        frame.method.length > FVM_AVM2_REGISTER_POLL_WORK ||
        cycles[0].trips <= FVM_AVM2_REGISTER_POLL_WORK / (starts[2] - starts[1]))
    {
        return NoRegisterValue;
    }
    RegisterLoop &loop = state.loop;
    const size_t id = loop.nested_exits.size();
    const size_t work = nested_home(loop) + 1;
    const RegisterNestedExit exit = {static_cast<size_t>(&frame.method - state.movie.methods.begin()), starts[1],
        state.suspend_call + 1, 0, work, 0};
    loop.nested_exits.push_back(exit);
    register_inline_control(loop, RegisterInlineMark, work);
    return id;
}


/* [GC:] EN: On insufficient work, export each live local without dropping
 * caller roots. Mutable callee locals come from their current homes.
 * RU: При нехватке работы выгрузить живые локальные, сохранив корни
 * вызывающего. Изменяемые локальные читаются из текущих ячеек.
 */
bool emit_nested_checkpoint(RegisterLowering &state, size_t id, size_t required)
{
    RegisterLoop &loop = state.loop;
    const RegisterInlineFrame &frame = *state.frame;
    if (frame.locals.size() > state.scan_left)
    {
        return false;
    }
    state.scan_left -= frame.locals.size();
    loop.nested_exits[id].locals = loop.nested_locals.size();
    const size_t proceed = loop.inline_labels++;
    const RegisterInstruction check = {RegisterInlineBudget, NoRegisterValue, NoRegisterValue, NoRegisterValue,
        proceed, static_cast<double>(required)};
    loop.instructions.push_back(check);
    for (size_t i = 0; i < frame.locals.size(); ++i)
    {
        const RegisterOperand &operand = frame.locals[i];
        const bool scalar = operand.word != NoRegisterValue;
        const size_t home = frame.homes[i];
        const size_t source = scalar ? (home == NoRegisterValue ? operand.word : register_read(state, home)) : operand.selector;
        RegisterNestedLocal transfer = {0, operand.receiver, !scalar && source != NoRegisterValue};
        if (source != NoRegisterValue)
        {
            transfer.cell = nested_home(loop) + 1;
            register_write(state, transfer.cell - 1, source);
        }
        loop.nested_locals.push_back(transfer);
    }
    register_inline_control(loop, RegisterInlineSuspend, id);
    register_inline_control(loop, RegisterInlineLabel, proceed);
    return true;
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
