/* Copyright (c) 2026 bhgv
 * EN: Lower typed dictionary lookups and numeric sequence operations in register loops.
 * RU: Переводить запросы Dictionary и операции числовых контейнеров в регистровых циклах.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
void register_index_inputs(RegisterLowering &state, const Instruction *code, size_t first, size_t last)
{
    size_t i = first;
    while (i < last && code[i].opcode != GetPublicLate && code[i].opcode != SetPublicLate)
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
        case SetPublicLate:
            state.store_receiver = first;
            break;
        case SetLocal: case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
            state.changed[code[i].index] = true;
            break;
        default:
            break;
        }
    }
}


/* [GC:] EN: A declared Number vector can use direct element addressing after an entry check.
 * RU: Для объявленного Vector чисел после проверки на входе доступна прямая адресация. */
static size_t index_home(RegisterLowering &state, size_t slot, RegisterSource source)
{
    RegisterLoop &loop = state.loop;
    const size_t index = loop.homes.size();
    if (slot && slot <= state.method.parameter_count &&
        state.movie.parameters[state.method.parameters + slot - 1].type == VectorNumberType &&
        sizeof(FVM_ValueType) == sizeof(uint32_t))
    {
        const RegisterHome base = {slot, true, false, false, DenseKeySource};
        const RegisterHome count = {slot, false, false, false, DenseSizeSource};
        loop.homes.push_back(base);
        loop.homes.push_back(count);
    }
    else
    {
        const RegisterHome home = {slot, true, false, false, source};
        loop.homes.push_back(home);
    }
    loop.indexed = true;
    return index;
}


/* EN: Hoist only when there can be no aliasing store, even through a different local.
 * RU: Выносить чтение лишь без записи в тот же объект, в том числе через другую переменную. */
static bool lower_read(RegisterLowering &state, const Instruction *code, size_t pc)
{
    const Instruction &receiver = code[pc];
    const Instruction &key = code[pc + 1];
    if (receiver.opcode != GetLocal || state.changed.find(receiver.index) != state.changed.end())
    {
        return false;
    }
    bool moving = state.store_receiver != NoRegisterValue;
    switch (key.opcode)
    {
    case GetLocal:
        moving = moving || state.changed.find(key.index) != state.changed.end();
        break;
    case PushString: case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
        break;
    default:
        return false;
    }
    RegisterLoop &loop = state.loop;
    loop.binary64 = true;
    if (!moving)
    {
        const RegisterHome home = {pc, true, false, false, FixedKeySource};
        loop.homes.push_back(home);
        state.stack.push_back(register_read(state, loop.homes.size() - 1));
        return true;
    }
    if ((loop.once && !state.stack.empty()) ||
        !lower_register_scalar(state, key) || !register_scalar_operands(state, 1))
    {
        return false;
    }
    const size_t index = index_home(state, receiver.index, MovingKeySource);
    const RegisterInstruction read = {RegisterIndexRead, loop.values++, state.stack.back().word,
                                      NoRegisterValue, index, 0};
    if (loop.once)
    {
        const RegisterIndexExit exit = {loop.instructions.size(), pc, 0};
        loop.index_exits.push_back(exit);
    }
    loop.instructions.push_back(read);
    state.stack.back().word = read.output;
    return true;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t lower_register_index(RegisterLowering &state, const Instruction *code, size_t pc, size_t limit)
{
    const Instruction &ins = code[pc];
    if (pc == state.store_receiver && ins.opcode == GetLocal && state.stack.empty() &&
        state.changed.find(ins.index) == state.changed.end())
    {
        RegisterOperand target;
        target.receiver = ins.index;
        state.stack.push_back(target);
        return 1;
    }
    if (!state.loop.once && ins.opcode == SetPublicLate && state.stack.size() == 3 &&
        state.stack[0].receiver != NoRegisterValue && register_scalar_operands(state, 2))
    {
        const size_t slot = state.stack[0].receiver;
        if (state.changed.find(slot) != state.changed.end())
        {
            return 0;
        }
        RegisterLoop &loop = state.loop;
        const size_t index = index_home(state, slot, StoreKeySource);
        const RegisterInstruction store = {RegisterIndexWrite, NoRegisterValue, state.stack[1].word,
                                           state.stack[2].word, index, 0};
        loop.instructions.push_back(store);
        loop.binary64 = true;
        state.stack.clear();
        return 1;
    }
    return limit - pc >= 3 && code[pc + 2].opcode == GetPublicLate && lower_read(state, code, pc) ? 3 : 0;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool register_index_exits(const RegisterLoop &loop)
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
        if (written && (op == RegisterIndexRead || op == RegisterIndexWrite))
        {
            return false;
        }
        written = written || op == RegisterWrite || op == RegisterIndexWrite;
    }
    return true;
}
}
#endif
