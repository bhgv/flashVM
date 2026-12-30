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

/* EN: Read the element at pc. A read inside a pure store expression uses the
 * expression's earlier, stack-neutral resume point.
 * RU: Прочитать элемент в pc. Чтение внутри выражения записи возвращается
 * к началу этого выражения с пустым стеком. */
static bool lower_read(RegisterLowering &state, const Instruction *code, size_t pc, size_t resume)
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
    if ((loop.once && resume == pc && !state.stack.empty()) ||
        !lower_register_scalar(state, key) || !register_scalar_operands(state, 1))
    {
        return false;
    }
    const size_t index = index_home(state, receiver.index, MovingKeySource);
    const RegisterInstruction read = {RegisterIndexRead, loop.values++, state.stack.back().word,
                                      NoRegisterValue, index, 0};
    index_exit(loop, resume);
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


/* EN: Identify bytecode that can be replayed before the store. Its numeric
 * operands and any indexed sources still need the regular guards.
 * RU: Определить команды, которые можно выполнить повторно перед записью.
 * Числовые операнды и индексные источники проходят обычные проверки. */
bool register_index_operand(Opcode opcode)
{
    switch (opcode)
    {
    case GetLocal: case GetPublicLate:
    case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
    case Dup: case Swap: case Coerce:
    case Negate: case NegateInt: case BitNot:
    case Increment: case IncrementInt: case Decrement: case DecrementInt:
    case Add: case Subtract: case Multiply: case Divide:
    case AddInt: case SubtractInt: case MultiplyInt:
    case BitAnd: case BitOr: case BitXor: case ShiftLeft: case ShiftRight: case ShiftUnsigned:
        return true;
    default:
        return false;
    }
}


/* EN: Find a store after a pure key and value in the same basic block.
 * RU: Найти запись после чистого вычисления ключа и значения в том же блоке. */
static size_t store_end(const Instruction *code, size_t pc, size_t limit)
{
    size_t i = pc + 1;
    while (i < limit && register_index_operand(code[i].opcode))
    {
        ++i;
    }
    return i < limit && code[i].opcode == SetPublicLate ? i : NoRegisterValue;
}


/* EN: Compile a store expression in [first, last]. An index miss replays its
 * pure operands from first, so no intermediate operand needs a VM stack slot.
 * RU: Перевести выражение записи в [first, last]. При отказе проверки
 * чистые операнды вычисляются с first без выгрузки промежуточного стека. */
static bool lower_store(RegisterLowering &state, const Instruction *code, size_t first, size_t last)
{
    const size_t receiver = code[first].index;
    if (state.changed.find(receiver) != state.changed.end())
    {
        return false;
    }
    for (size_t i = first + 1; i < last;)
    {
        if (last - i >= 3 && code[i + 2].opcode == GetPublicLate && code[i].opcode == GetLocal)
        {
            if (!lower_read(state, code, i, first))
            {
                return false;
            }
            i += 3;
        }
        else
        {
            if (!lower_register_scalar(state, code[i]))
            {
                return false;
            }
            ++i;
        }
    }
    if (state.stack.size() != 2 || !register_scalar_operands(state, 2))
    {
        return false;
    }
    index_store(state, receiver, first);
    return true;
}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
size_t lower_register_index(RegisterLowering &state, const Instruction *code, size_t pc, size_t limit)
{
    const Instruction &ins = code[pc];
    if (state.loop.once && ins.opcode == GetLocal && state.stack.empty() &&
        state.store_receiver != NoRegisterValue && limit - pc >= 4)
    {
        const size_t last = store_end(code, pc, limit);
        if (last != NoRegisterValue)
        {
            return lower_store(state, code, pc, last) ? last - pc + 1 : NoRegisterValue;
        }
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
    if (limit - pc >= 3 && ins.opcode == GetLocal && code[pc + 2].opcode == GetPublicLate)
    {
        return lower_read(state, code, pc, pc) ? 3 : NoRegisterValue;
    }
    return 0;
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
