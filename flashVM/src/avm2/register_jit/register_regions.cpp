/* Copyright (c) 2026 bhgv
 * EN: Select straight-line native regions between alternate entries in one AVM2 method.
 * RU: Выбирать прямые машинные участки между альтернативными входами метода AVM2.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../core_members.hpp"
#include <algorithm>

namespace fvm_avm2
{
namespace
{


/* EN: Mark every alternate entry. The register leaf owns only the fallthrough between entries.
 * RU: Пометить все альтернативные входы. Регистровый участок выполняет только последовательный путь. */
void control_entries(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                     fvm_detail::vector<unsigned char> &entries)
{
    for (size_t i = method.handlers; i < method.handlers + method.handler_count; ++i)
    {
        entries[movie.handlers[i].target] = 1;
    }
    for (size_t i = 0; i < method.length; ++i)
    {
        const Instruction &ins = operations[i];
        if (ins.opcode == LookUpSwitch)
        {
            for (size_t j = ins.index; j < ins.index + ins.arguments; ++j)
            {
                entries[movie.switch_targets[j]] = 1;
            }
        }
        else if (is_relative_branch(ins.opcode))
        {
            entries[ins.index] = 1;
        }
    }
}

/* EN: A previous ordinary GetLex can leave Math among the rooted operands. Recheck its identity at entry.
 * RU: Предыдущая обычная GetLex может оставить Math в удерживаемых операндах. Проверить идентичность на входе. */
bool math_operand(const FVM_AVM2Movie &movie, const Instruction &previous)
{
    return previous.opcode == GetLex && core_name(movie.properties[previous.index].member, "Math");
}

/* EN: Prefer regions with arithmetic or a typed call over cheap isolated stack moves.
 * RU: Предпочитать участки с арифметикой или типизированным вызовом одиночным пересылкам стека. */
bool useful_region(const RegisterLoop &loop)
{
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        if (loop.instructions[i].opcode >= RegisterAdd)
        {
            return true;
        }
    }
    return false;
}

/* EN: Lower scalar operations and typed fields with the same checks as a register loop.
 * RU: Переводить скаляры и типизированные поля с теми же проверками, что в цикле. */
bool region_operation(RegisterLowering &state, const Instruction &ins)
{
    switch (ins.opcode)
    {
    case GetSlot: case SetSlot: case GetProperty: case SetProperty:
        return lower_register_field(state, ins);
    default:
        return lower_register_scalar(state, ins);
    }
}


/* EN: String patterns may consume three adjacent instructions inside this entry.
 * RU: Шаблон чтения строки может объединить три соседние команды внутри этого входа. */
size_t text_window(size_t first, size_t end, size_t budget,
                   const fvm_detail::vector<unsigned char> &entries,
                   const fvm_detail::vector<RegisterLoopGate> &gates)
{
    const size_t maximum = std::min(std::min(end - first, budget), static_cast<size_t>(3));
    size_t count = 1;
    for (; count < maximum; ++count)
    {
        if (entries[first + count] || gates[first + count].exit)
        {
            break;
        }
    }
    return count;
}
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
void compile_register_regions(const FVM_AVM2Movie &movie, const Method &method, const Instruction *operations,
                              FVM_JitCode &parent, fvm_detail::vector<RegisterLoopGate> &gates, size_t available_actions)
{
    size_t code_left = FVM_JIT_MAX_CODE_BYTES - fvm_jit_retained_bytes(&parent);
    size_t scan_left = FVM_JIT_MAX_ACTIONS;
    fvm_detail::vector<unsigned char> entries(method.length);
    control_entries(movie, method, operations, entries);
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    size_t first = 0;
    while (first + 1 < method.length && available_actions && scan_left && code_left)
    {
        if (gates[first].exit)
        {
            first = gates[first].exit;
            continue;
        }
        RegisterLoop loop = RegisterLoop();
        loop.once = true;
        RegisterLowering state(movie, method, loop, by_local, scan_left);
        const bool math = first && math_operand(movie, operations[first - 1]);
        if (math)
        {
            state.stack.push_back(RegisterOperand());
        }
        size_t end = first;
        for (; end + 1 < method.length && scan_left &&
             (end == first || (!entries[end] && !gates[end].exit)); ++end)
        {
            const Instruction &ins = operations[end];
            const size_t text = ins.opcode == GetLocal ? lower_register_text(state, operations + end,
                text_window(end, method.length - 1, scan_left, entries, gates)) : 0;
            if (text)
            {
                scan_left -= text;
                end += text - 1;
                continue;
            }
            --scan_left;
            if (math && !loop.unary && !loop.binary && (ins.opcode == CallProperty || ins.opcode == CallPropVoid))
            {
                if (!lower_register_math(state, ins))
                {
                    break;
                }
            }
            else if (!region_operation(state, ins))
            {
                break;
            }
        }
        const bool exit_stack = state.stack.empty() || (state.stack.size() == 1 && register_scalar_operands(state, 1));
        const bool stable = stable_register_inputs(state);
        reset_register_locals(loop, by_local);
        const bool useful = math ? loop.unary || loop.binary :
            !loop.texts.empty() || (end - first >= 3 && (!loop.fields.empty() || useful_region(loop)));
        if (stable && exit_stack && useful)
        {
            if (!state.stack.empty())
            {
                const RegisterHome output = {NoRegisterValue, false, false, false, LocalSource};
                loop.homes.push_back(output);
                register_write(state, loop.homes.size() - 1, state.stack.back().word);
            }
            loop.maximum_work.fixed = end - first;
            emit_register_region(state, parent, gates[first], first, end, available_actions, code_left);
        }
        first = end > first ? end : first + 1;
    }
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool register_region_candidate(const FVM_AVM2Movie &movie, const Instruction &ins)
{
    switch (ins.opcode)
    {
    case Add: case Subtract: case Multiply: case Divide: case Negate:
    case AddInt: case SubtractInt: case MultiplyInt: case BitAnd: case BitOr: case BitXor:
    case ShiftLeft: case ShiftRight: case ShiftUnsigned: case BitNot:
    case Increment: case Decrement: case IncrementInt: case DecrementInt:
    case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
        return true;
    case GetSlot: case SetSlot:
        return true;
    case GetProperty: case SetProperty:
        return register_public_binding(movie, movie.properties[ins.index]);
    case GetLex:
        return math_operand(movie, ins);
    case CallProperty:
        return register_char_call(movie, ins);
    default:
        return false;
    }
}
}
#endif
