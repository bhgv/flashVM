/* Copyright (c) 2026 bhgv
 * EN: Separate invariant Dictionary reads from numeric probes inside a register loop.
 * RU: Разделить неизменные чтения Dictionary и числовые запросы внутри регистрового цикла.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void register_dictionary_inputs(RegisterLowering &state, const Instruction *code, size_t first, size_t last)
{
    size_t i = first;
    while (i < last && code[i].opcode != GetPublicLate)
    {
        ++i;
    }
    if (i == last)
    {
        return;
    }
    for (i = first; i < last; ++i)
    {
        switch (code[i].opcode)
        {
        case SetLocal: case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
            state.changed[code[i].index] = true;
            break;
        default:
            break;
        }
    }
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_dictionary(RegisterLowering &state, const Instruction *code, size_t pc)
{
    const Instruction &receiver = code[pc];
    const Instruction &key = code[pc + 1];
    if (receiver.opcode != GetLocal || state.changed.find(receiver.index) != state.changed.end())
    {
        return false;
    }
    bool moving = false;
    switch (key.opcode)
    {
    case GetLocal:
        moving = state.changed.find(key.index) != state.changed.end();
        break;
    case PushString: case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
        break;
    default:
        return false;
    }
    RegisterLoop &loop = state.loop;
    loop.binary64 = true;
    const RegisterHome home = {pc, true, false, false, moving ? MovingKeySource : FixedKeySource};
    const size_t index = loop.homes.size();
    loop.homes.push_back(home);
    if (!moving)
    {
        state.stack.push_back(register_read(state, index));
        return true;
    }
    if (!lower_register_scalar(state, key) || !register_scalar_operands(state, 1))
    {
        return false;
    }
    loop.indexed = true;
    const RegisterInstruction read = {RegisterDictionaryRead, loop.values++, state.stack.back().word,
                                      NoRegisterValue, index, 0};
    loop.instructions.push_back(read);
    state.stack.back().word = read.output;
    return true;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool register_dictionary_exits(const RegisterLoop &loop)
{
    if (!loop.indexed)
    {
        return true;
    }
    if (!loop.blocks.empty())
    {
        return false;
    }
    bool written = false;
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        const RegisterOpcode op = loop.instructions[i].opcode;
        if (written && op == RegisterDictionaryRead)
        {
            return false;
        }
        written = written || op == RegisterWrite;
    }
    return true;
}
}
#endif
