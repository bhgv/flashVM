/* Copyright (c) 2026 bhgv
 * EN: Lower typed dictionary lookups and numeric sequence operations in register regions.
 * RU: Переводить запросы Dictionary и операции числовых контейнеров в регистровых участках.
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


/* [GC:] EN: Share an entry check across indexed sites in a forward region. A declared
 * Number vector uses one pointer and bound for both reads and writes.
 * RU: Использовать общую проверку для индексных команд прямого региона.
 * Объявленный Vector чисел использует один указатель и размер для чтения и записи. */
static size_t index_home(RegisterLowering &state, size_t slot, RegisterSource source)
{
    RegisterLoop &loop = state.loop;
    const size_t index = loop.homes.size();
    const bool dense = slot && slot <= state.method.parameter_count &&
        state.movie.parameters[state.method.parameters + slot - 1].type == VectorNumberType &&
        sizeof(FVM_ValueType) == sizeof(uint32_t);
    if (dense)
    {
        source = DenseKeySource;
    }
    for (size_t i = 0; loop.once && i < index; ++i)
    {
        const RegisterHome &home = loop.homes[i];
        if (home.slot == slot && home.source == source)
        {
            return i;
        }
    }
    const RegisterHome home = {slot, true, false, false, source};
    loop.homes.push_back(home);
    if (dense)
    {
        const RegisterHome count = {slot, false, false, false, DenseSizeSource};
        loop.homes.push_back(count);
    }
    loop.indexed = true;
    return index;
}


/* EN: Attach an exact resume point to an indexed instruction in a forward region.
 * RU: Сохранить точную точку возобновления индексной команды в прямом регионе. */
static void index_exit(RegisterLoop &loop, size_t pc)
{
    if (loop.once)
    {
        const RegisterIndexExit exit = {loop.instructions.size(), pc, 0};
        loop.index_exits.push_back(exit);
    }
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
    index_exit(loop, pc);
    loop.instructions.push_back(read);
    state.stack.back().word = read.output;
    return true;
}


/* EN: Emit a numeric store and consume its symbolic key and value.
 * RU: Выпустить числовую запись и снять со стека её ключ и значение. */
static void index_store(RegisterLowering &state, size_t receiver, size_t pc)
{
    RegisterLoop &loop = state.loop;
    const size_t index = index_home(state, receiver, StoreKeySource);
    const size_t depth = state.stack.size();
    const RegisterInstruction store = {RegisterIndexWrite, NoRegisterValue, state.stack[depth - 2].word,
                                       state.stack[depth - 1].word, index, 0};
    index_exit(loop, pc);
    loop.instructions.push_back(store);
    loop.binary64 = true;
    state.stack.clear();
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t lower_register_index(RegisterLowering &state, const Instruction *code, size_t pc, size_t limit)
{
    const Instruction &ins = code[pc];
    if (state.loop.once && ins.opcode == GetLocal && state.stack.empty() &&
        limit - pc >= 4 && code[pc + 3].opcode == SetPublicLate)
    {
        /* EN: Resume before loading the receiver, key and value if the store fails.
         * RU: При отказе записи возобновить выполнение до загрузки получателя, ключа и значения. */
        if (state.changed.find(ins.index) != state.changed.end() ||
            !lower_register_scalar(state, code[pc + 1]) || state.stack.size() != 1 ||
            !lower_register_scalar(state, code[pc + 2]) || state.stack.size() != 2 ||
            !register_scalar_operands(state, 2))
        {
            return NoRegisterValue;
        }
        index_store(state, ins.index, pc);
        return 4;
    }
    if (!state.loop.once && pc == state.store_receiver && ins.opcode == GetLocal && state.stack.empty() &&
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
        index_store(state, slot, pc);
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
