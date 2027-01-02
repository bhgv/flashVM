/* Copyright (c) 2026 bhgv
 * EN: Lower typed dictionary lookups and numeric sequence operations in register regions.
 * RU: Переводить запросы Dictionary и операции числовых контейнеров в регистровых участках.
 */
#include "register_lowering.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{


/* EN: Walk one numeric key backwards from its read. Stop before any
 * side effect, shuffle or previous access. No two walks cross a read.
 * Record the local receiver only for a complete expression.
 * RU: Разобрать числовой ключ от чтения назад. Остановиться перед
 * побочным действием, перестановкой или предыдущим обращением. Обходы
 * не пересекают чтений. Запомнить получателя только для целого выражения. */
static void computed_key(RegisterLowering &state, const Instruction *code, size_t first, size_t read)
{
    size_t operands = 1;
    size_t pc = read;
    while (pc > first && operands)
    {
        const Opcode opcode = code[--pc].opcode;
        switch (opcode)
        {
        case GetLocal: case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
            --operands;
            break;
        case Coerce: case Negate: case NegateInt: case BitNot:
        case Increment: case IncrementInt: case Decrement: case DecrementInt:
            break;
        case Add: case Subtract: case Multiply: case Divide: case AddInt: case SubtractInt: case MultiplyInt:
        case BitAnd: case BitOr: case BitXor: case ShiftLeft: case ShiftRight: case ShiftUnsigned:
            ++operands;
            break;
        default:
            return;
        }
    }
    if (!operands && pc > first && pc + 1 < read && code[pc - 1].opcode == GetLocal)
    {
        state.computed[pc - 1] = read;
    }
}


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
    if (state.loop.returns)
    {
        state.loop.indexed = true;
        state.loop.sliced = true;
    }
    for (i = first; i < last; ++i)
    {
        switch (code[i].opcode)
        {
        case GetPublicLate:
            if (state.loop.returns)
            {
                computed_key(state, code, first, i);
            }
            break;
        case SetPublicLate:
            state.store_receiver = first;
            break;
        case SetLocal: case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
        {
            const bool multiple = state.changed.find(code[i].index) != state.changed.end();
            state.changed[code[i].index] = multiple;
            break;
        }
        default:
            break;
        }
    }
}


/* [GC:] EN: Only copies from the entry block or earlier in this same
 * block dominate a use. A changed receiver without such a copy is unsafe.
 * RU: Использование допустимо после копии во входном блоке либо ранее в
 * том же блоке. Для других изменяемых получателей нужен обычный обработчик. */
static size_t index_root(const RegisterLowering &state, size_t slot)
{
    if (state.changed.find(slot) == state.changed.end())
    {
        return slot;
    }
    const fvm_detail::map<size_t, RegisterIndexAlias>::const_iterator found = state.aliases.find(slot);
    if (found != state.aliases.end() && (!found->second.block || found->second.block == state.loop.blocks.size()))
    {
        return found->second.root;
    }
    return NoRegisterValue;
}


/* [GC:] EN: Recognize the AS3 compiler's temporary receiver copies.
 * Store the ordinal of the rooted parameter. Zero denotes a skipped
 * copy. The activation still owns the original reference at every exit.
 * RU: Узнать временные копии получателя компилятора AS3. Сохранить номер
 * параметра вместо указателя. Ноль означает пропуск. На каждом выходе
 * исходная ссылка остаётся в кадре. */
static bool copy_index_root(RegisterLowering &state, size_t source, size_t target)
{
    const size_t root = index_root(state, source);
    if (!root || root > state.method.parameter_count || target <= state.method.parameter_count ||
        state.changed[target])
    {
        return false;
    }
    const Type type = state.movie.parameters[state.method.parameters + root - 1].type;
    if (type != ArrayType && type != VectorNumberType && type != VectorIntType &&
        type != VectorUIntType && type != DictionaryType)
    {
        return false;
    }
    RegisterLoop &loop = state.loop;
    const RegisterIndexAlias alias = {root, loop.blocks.size()};
    state.aliases[target] = alias;
    const RegisterHome home = {target, false, true, false, IndexAliasSource};
    loop.homes.push_back(home);
    const RegisterInstruction ordinal = {RegisterLiteral, loop.values++, NoRegisterValue,
                                         NoRegisterValue, 0, static_cast<double>(root)};
    loop.instructions.push_back(ordinal);
    register_write(state, loop.homes.size() - 1, ordinal.output);
    return true;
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
        const RegisterIndexExit exit = {loop.instructions.size(), pc, 0, loop.inline_work};
        loop.index_exits.push_back(exit);
    }
}


/* EN: Return the span of a complete key and receiver inside this block.
 * RU: Вернуть длину обращения с полным ключом и получателем внутри блока. */
static size_t index_span(const RegisterLowering &state, const Instruction *code, size_t pc, size_t limit)
{
    if (limit - pc < 3 || code[pc].opcode != GetLocal)
    {
        return 0;
    }
    const fvm_detail::map<size_t, size_t>::const_iterator match = state.computed.find(pc);
    if (match != state.computed.end() && match->second < limit)
    {
        return match->second + 1 - pc;
    }
    return code[pc + 2].opcode == GetPublicLate ? 3 : 0;
}


/* EN: Read the element at pc. A read inside a pure store expression uses the
 * expression's earlier, stack-neutral resume point.
 * RU: Прочитать элемент в pc. Чтение внутри выражения записи возвращается
 * к началу этого выражения с пустым стеком. */
static bool lower_read(RegisterLowering &state, const Instruction *code, size_t pc, size_t span, size_t resume)
{
    const Instruction &receiver = code[pc];
    const Instruction &key = code[pc + 1];
    const size_t root = index_root(state, receiver.index);
    if (receiver.opcode != GetLocal || root == NoRegisterValue || resume == NoRegisterValue)
    {
        return false;
    }
    bool moving = state.loop.returns || state.store_receiver != NoRegisterValue;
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
    const size_t depth = state.stack.size();
    if (loop.once && resume == pc && depth)
    {
        return false;
    }
    for (size_t i = pc + 1; i < pc + span - 1; ++i)
    {
        if (!lower_register_scalar(state, code[i]))
        {
            return false;
        }
    }
    if (state.stack.size() != depth + 1 || !register_scalar_operands(state, 1))
    {
        return false;
    }
    const size_t index = index_home(state, root, MovingKeySource);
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
    const size_t receiver = index_root(state, code[first].index);
    if (receiver == NoRegisterValue)
    {
        return false;
    }
    for (size_t i = first + 1; i < last;)
    {
        const size_t span = index_span(state, code, i, last);
        if (span)
        {
            if (!lower_read(state, code, i, span, first))
            {
                return false;
            }
            i += span;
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
size_t lower_register_index(RegisterLowering &state, const Instruction *code, size_t pc, size_t limit, size_t replay)
{
    const Instruction &ins = code[pc];
    if (state.loop.returns && state.stack.empty() && ins.opcode == GetLocal && limit - pc >= 2 &&
        code[pc + 1].opcode == SetLocal && copy_index_root(state, ins.index, code[pc + 1].index))
    {
        return 2;
    }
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
        state.stack[0].receiver != NoRegisterValue && state.stack[0].selector == NoRegisterValue &&
        register_scalar_operands(state, 2))
    {
        const size_t slot = state.stack[0].receiver;
        if (state.changed.find(slot) != state.changed.end())
        {
            return 0;
        }
        index_store(state, slot, pc);
        return 1;
    }
    const size_t span = index_span(state, code, pc, limit);
    if (span)
    {
        return lower_read(state, code, pc, span, state.loop.returns ? replay : pc) ? span : NoRegisterValue;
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
