/* Copyright (c) 2026 bhgv
 * EN: Prove counted AVM2 cycles using their counter initialization, update and test.
 * RU: Доказывать границы циклов AVM2 по инициализации, изменению и проверке счётчика.
 */
#include "register_inline_counted.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS

namespace fvm_avm2
{
namespace
{


/* EN: Trace a numeric callee input back through exact conversions to a literal or caller local.
 * RU: Проследить числовой аргумент через точные приведения к литералу либо слоту вызывающего. */
bool caller_input(RegisterLowering &state, size_t word, RegisterCountInput &input)
{
    const RegisterLoop &loop = state.loop;
    for (size_t i = loop.instructions.size(); i && state.scan_left; --i)
    {
        --state.scan_left;
        const RegisterInstruction &ins = loop.instructions[i - 1];
        if (ins.output != word)
        {
            continue;
        }
        if (ins.opcode == RegisterSignedWord || ins.opcode == RegisterUnsignedWord)
        {
            input.unsigned_conversion = input.unsigned_conversion || ins.opcode == RegisterUnsignedWord;
            word = ins.left;
        }
        else if (ins.opcode == RegisterLiteral && register_word_result(ins))
        {
            input.literal = static_cast<int32_t>(ins.literal);
            return !input.unsigned_conversion || input.literal >= 0;
        }
        else if (ins.opcode == RegisterRead && loop.homes[ins.home].source == LocalSource &&
                 !loop.homes[ins.home].written)
        {
            input.local = loop.homes[ins.home].slot;
            return true;
        }
        else
        {
            return false;
        }
    }
    return false;
}


/* EN: Read an exact literal or name a local whose value is checked at native entry.
 * Inline arguments must first be mapped to their caller's literals or locals.
 * RU: Прочитать точный литерал либо указать проверяемую на входе локальную.
 * Аргументы встроенного метода сначала связываются с литералами или слотами вызывающего. */
bool count_input(RegisterLowering &state, const Instruction &ins, RegisterCountInput &input, size_t &argument)
{
    switch (ins.opcode)
    {
    case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
        return register_word(ins.literal, input.literal);
    case GetLocal:
        argument = ins.index;
        if (!state.frame)
        {
            input.local = argument;
            return true;
        }
        return state.frame->locals[argument].word != NoRegisterValue &&
            caller_input(state, state.frame->locals[argument].word, input);
    default:
        return false;
    }
}


/* EN: Test whether the step suffix unconditionally advances the selected counter once.
 * RU: Проверить, что суффикс шага всегда меняет выбранный счётчик ровно на единицу. */
bool induction_step(const Instruction *code, size_t first, size_t last, size_t counter, bool down, size_t &operation)
{
    if (code[last].index != counter)
    {
        return false;
    }
    const Opcode op = code[last].opcode;
    if (down ? op == DecLocalInt || op == DecLocal : op == IncLocalInt || op == IncLocal)
    {
        operation = last;
        return true;
    }
    if (op != SetLocal || last - first < 2)
    {
        return false;
    }
    size_t arithmetic = last - 1;
    if (code[arithmetic].opcode == Coerce && code[arithmetic].index == IntType)
    {
        if (last - first < 3)
        {
            return false;
        }
        --arithmetic;
    }
    operation = arithmetic;
    const Opcode step = code[arithmetic].opcode;
    return code[arithmetic - 1].opcode == GetLocal && code[arithmetic - 1].index == counter &&
        (down ? step == DecrementInt || step == Decrement : step == IncrementInt || step == Increment);
}


/* EN: Locate the initialization, test and sole update of a candidate induction slot.
 * RU: Найти инициализацию, проверку и единственное изменение слота счётчика. */
bool bound(RegisterLowering &state, const Instruction *code, const fvm_detail::vector<size_t> &starts,
           RegisterCountedCycle &cycle, size_t &update, size_t &counter, size_t &initial_arg, size_t &limit_arg)
{
    const size_t entry = starts[cycle.header];
    const size_t test = starts[cycle.latch + 1] - 1;
    const Instruction &branch = code[test];
    const size_t prefix = starts[cycle.header - 1];
    size_t init = entry;
    RegisterCountRange &range = cycle.range;
    if (is_relative_branch(code[entry - 1].opcode))
    {
        if (code[entry - 1].opcode != Jump || code[entry - 1].index != starts[cycle.latch] ||
            cycle.header == cycle.latch)
        {
            return false;
        }
        range.top_tested = true;
        --init;
    }
    if (init - prefix < 2 || code[init - 1].opcode != SetLocal ||
        !count_input(state, code[init - 2], range.initial, initial_arg))
    {
        return false;
    }
    counter = code[init - 1].index;
    Opcode comparison = branch.opcode;
    size_t operands_end = test;
    const size_t test_start = starts[cycle.latch];
    if (test > test_start && comparison == IfTrue)
    {
        if (code[test - 1].opcode == LessThan)
        {
            comparison = IfLessThan;
            --operands_end;
        }
        else if (code[test - 1].opcode == LessEqual)
        {
            comparison = IfLessEqual;
            --operands_end;
        }
    }
    const bool down = comparison == IfTrue;
    if ((down && range.top_tested) || (!down && comparison != IfLessThan && comparison != IfLessEqual))
    {
        return false;
    }
    range.test = down ? CountToZero : (comparison == IfLessThan ? CountBelow : CountThrough);
    const size_t operands = down ? 1 : 2;
    if (operands_end - test_start < operands)
    {
        return false;
    }
    const size_t read = operands_end - operands;
    if (code[read].opcode != GetLocal || code[read].index != counter ||
        (!down && !count_input(state, code[read + 1], range.limit, limit_arg)))
    {
        return false;
    }
    if (range.top_tested)
    {
        for (size_t pc = test_start; pc < read; ++pc)
        {
            if (code[pc].opcode != Label && code[pc].opcode != Nop)
            {
                return false;
            }
        }
        update = test_start - 1;
        if (!induction_step(code, starts[cycle.latch - 1], update, counter, down, cycle.step))
        {
            return false;
        }
    }
    else
    {
        if (read == test_start || !induction_step(code, test_start, read - 1, counter, down, cycle.step))
        {
            return false;
        }
        update = read - 1;
    }
    return range.initial.local != NoRegisterValue || range.limit.local != NoRegisterValue ||
        register_trip_count(range, range.initial.literal, range.limit.literal, cycle.trips);
}


/* EN: Recognize every admitted opcode that can replace a local's value.
 * RU: Узнать все допустимые команды, способные заменить значение локального слота. */
bool writes_local(Opcode opcode)
{
    return opcode == SetLocal || opcode == IncLocal || opcode == DecLocal ||
        opcode == IncLocalInt || opcode == DecLocalInt;
}


/* EN: Only the preheader may enter the cycle and only its latch may repeat it.
 * Leave original arguments intact so the entry reservation applies on every trip.
 * RU: Вход возможен только из предзаголовка, повтор только с обратного перехода.
 * Сохранить исходные аргументы, чтобы входной резерв действовал на каждом проходе. */
bool closed_path(const Instruction *code, const fvm_detail::vector<size_t> &starts,
                 const RegisterCountedCycle &cycle, size_t update, size_t counter, size_t initial_arg, size_t limit_arg)
{
    const size_t begin = starts[cycle.header], end = starts[cycle.latch + 1];
    for (size_t pc = starts.front(); pc < starts.back(); ++pc)
    {
        const Instruction &ins = code[pc];
        const bool inside = pc >= begin && pc < end;
        if (writes_local(ins.opcode) &&
            (ins.index == initial_arg || ins.index == limit_arg || (inside && pc != update && ins.index == counter)))
        {
            return false;
        }
        if (is_relative_branch(ins.opcode) && ins.index >= begin && ins.index < end)
        {
            if (!inside)
            {
                if (!cycle.range.top_tested || pc != begin - 1)
                {
                    return false;
                }
            }
            else if (pc != end - 1 &&
                     (ins.index == begin || (cycle.range.top_tested && ins.index == starts[cycle.latch])))
            {
                return false;
            }
        }
    }
    return true;
}
}


/* EN/RU: See register_inline_counted.hpp. / См. register_inline_counted.hpp. */
bool prove_counted_cycles(RegisterLowering &state, const Instruction *code,
                          const fvm_detail::vector<size_t> &starts,
                          const fvm_detail::vector<size_t> &labels,
                          fvm_detail::vector<RegisterCountedCycle> &cycles)
{
    size_t previous = 0;
    for (size_t latch = 0; latch + 1 < starts.size(); ++latch)
    {
        const size_t pc = starts[latch + 1] - 1;
        const Instruction &ins = code[pc];
        if (!is_relative_branch(ins.opcode) || ins.index > pc)
        {
            continue;
        }
        const size_t header = labels[ins.index - starts.front()];
        const size_t scan = starts.back() - starts.front();
        RegisterCountedCycle cycle = RegisterCountedCycle();
        cycle.header = header;
        cycle.latch = latch;
        cycle.step = NoRegisterValue;
        cycle.range.initial.local = cycle.range.limit.local = NoRegisterValue;
        size_t update, counter, initial_arg = NoRegisterValue, limit_arg = NoRegisterValue;
        if (header <= previous || scan > state.scan_left)
        {
            return false;
        }
        state.scan_left -= scan;
        if (ins.opcode == Jump && state.loop.returns && !state.frame)
        {
            /* EN: Check a header test after its compiler temporaries become scalar IR.
             * RU: Доказать верхнюю проверку после перевода временных слотов компилятора в скалярное IR. */
            cycle.test_at_head = true;
        }
        else if (!bound(state, code, starts, cycle, update, counter, initial_arg, limit_arg) ||
                 !closed_path(code, starts, cycle, update, counter, initial_arg, limit_arg))
        {
            return false;
        }
        cycles.push_back(cycle);
        previous = latch;
    }
    return true;
}


/* EN/RU: See register_inline_counted.hpp. / См. register_inline_counted.hpp. */
Opcode register_counted_step(Opcode opcode)
{
    switch (opcode)
    {
    case IncLocal: return IncLocalInt;
    case DecLocal: return DecLocalInt;
    case Increment: return IncrementInt;
    case Decrement: return DecrementInt;
    default: return opcode;
    }
}


/* EN/RU: See register_inline_counted.hpp. / См. register_inline_counted.hpp. */
RegisterWork reserve_counted_repeats(RegisterLoop &loop, const RegisterCountedCycle &cycle)
{
    const RegisterWork fixed = {cycle.trips - (cycle.trips && !cycle.test_at_head), 0};
    return cycle.range.initial.local != NoRegisterValue || cycle.range.limit.local != NoRegisterValue ?
        reserve_register_count(loop, cycle.range, cycle.test_at_head) : fixed;
}


/* EN/RU: See register_inline_counted.hpp. / См. register_inline_counted.hpp. */
bool extend_counted_work(RegisterLoop &loop, RegisterWork &worst_case, const RegisterCountedCycle &cycle,
                         RegisterWork prefix, const RegisterWork &body, const RegisterWork &test,
                         RegisterWork repeat_body, const RegisterWork &repeats)
{
    return combine_register_work(loop, WorkMultiply, repeat_body, repeats) &&
        combine_register_work(loop, WorkAdd, prefix, body) &&
        (!cycle.range.top_tested || combine_register_work(loop, WorkAdd, prefix, test)) &&
        combine_register_work(loop, WorkAdd, prefix, repeat_body) &&
        combine_register_work(loop, WorkMaximum, worst_case, prefix);
}
}
#endif
