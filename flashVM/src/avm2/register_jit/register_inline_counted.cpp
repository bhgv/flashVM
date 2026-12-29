/* Copyright (c) 2026 bhgv
 * EN: Prove counted AVM2 cycles using their counter initialization, update and test.
 * RU: Доказывать границы циклов AVM2 по инициализации, изменению и проверке счётчика.
 */
#include "register_inline_counted.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <limits>

namespace fvm_avm2
{
namespace
{
/* EN: Read a bytecode literal that represents exactly one signed integer.
 * RU: Прочитать литерал байткода, точно представляющий одно знаковое целое. */
bool literal(const Instruction &ins, int32_t &value)
{
    switch (ins.opcode)
    {
    case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
        return register_word(ins.literal, value);
    default:
        return false;
    }
}

/* EN: Determine the maximum number of body entries without signed wraparound.
 * RU: Определить максимальное число входов в тело без знакового переполнения. */
bool bound(const Instruction *code, const fvm_detail::vector<size_t> &starts,
           RegisterCountedCycle &cycle, size_t &update, size_t &counter)
{
    const size_t entry = starts[cycle.header];
    const size_t test = starts[cycle.latch + 1] - 1;
    const Instruction &branch = code[test];
    const size_t prefix = starts[cycle.header - 1];
    size_t init = entry;
    if (is_relative_branch(code[entry - 1].opcode))
    {
        if (code[entry - 1].opcode != Jump || code[entry - 1].index != starts[cycle.latch] ||
            cycle.header == cycle.latch)
        {
            return false;
        }
        cycle.top_tested = true;
        --init;
    }
    int32_t initial;
    if (init - prefix < 2 || code[init - 1].opcode != SetLocal || !literal(code[init - 2], initial))
    {
        return false;
    }
    counter = code[init - 1].index;

    const bool down = branch.opcode == IfTrue;
    if (!down && branch.opcode != IfLessThan && branch.opcode != IfLessEqual)
    {
        return false;
    }
    const size_t operands = down ? 1 : 2;
    const size_t test_start = starts[cycle.latch];
    if (test - test_start < operands)
    {
        return false;
    }
    const size_t read = test - operands;
    if (code[read].opcode != GetLocal || code[read].index != counter)
    {
        return false;
    }
    if (cycle.top_tested)
    {
        for (size_t pc = test_start; pc < read; ++pc)
        {
            if (code[pc].opcode != Label && code[pc].opcode != Nop)
            {
                return false;
            }
        }
        update = test_start - 1;
    }
    else
    {
        if (read == test_start)
        {
            return false;
        }
        update = read - 1;
    }
    if (code[update].opcode != (down ? DecLocalInt : IncLocalInt) || code[update].index != counter)
    {
        return false;
    }
    int64_t trips = initial;
    if (!down)
    {
        int32_t limit;
        if (!literal(code[read + 1], limit) ||
            (branch.opcode == IfLessEqual && limit == std::numeric_limits<int32_t>::max()) ||
            (!cycle.top_tested && initial == std::numeric_limits<int32_t>::max()))
        {
            return false;
        }
        trips = static_cast<int64_t>(limit) - initial + (branch.opcode == IfLessEqual ? 1 : 0);
    }
    if (trips <= 0)
    {
        return false;
    }
    cycle.trips = static_cast<size_t>(trips);
    return true;
}

/* EN: Only the preheader may enter the cycle and only its latch may repeat it.
 * RU: Вход возможен только из предзаголовка, повтор только с обратного перехода. */
bool closed_path(const Instruction *code, const fvm_detail::vector<size_t> &starts,
                 const RegisterCountedCycle &cycle, size_t update, size_t counter)
{
    const size_t begin = starts[cycle.header], end = starts[cycle.latch + 1];
    for (size_t pc = starts.front(); pc < starts.back(); ++pc)
    {
        const Instruction &ins = code[pc];
        const bool inside = pc >= begin && pc < end;
        if (inside && pc != update && ins.index == counter)
        {
            switch (ins.opcode)
            {
            case SetLocal: case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
                return false;
            default:
                break;
            }
        }
        if (is_relative_branch(ins.opcode) && ins.index >= begin && ins.index < end)
        {
            if (!inside)
            {
                if (!cycle.top_tested || pc != begin - 1)
                {
                    return false;
                }
            }
            else if (pc != end - 1 &&
                     (ins.index == begin || (cycle.top_tested && ins.index == starts[cycle.latch])))
            {
                return false;
            }
        }
    }
    return true;
}
}

/* EN/RU: See register_inline_counted.hpp. / См. register_inline_counted.hpp. */
bool prove_inline_cycles(RegisterLowering &state, const Instruction *code,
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
        const size_t header = labels[ins.index];
        const size_t scan = starts.back() - starts.front();
        RegisterCountedCycle cycle = {header, latch, 0, false};
        size_t update, counter;
        if (header <= previous || scan > state.scan_left ||
            !bound(code, starts, cycle, update, counter) || !closed_path(code, starts, cycle, update, counter))
        {
            return false;
        }
        state.scan_left -= scan;
        cycles.push_back(cycle);
        previous = latch;
    }
    return true;
}
}
#endif
