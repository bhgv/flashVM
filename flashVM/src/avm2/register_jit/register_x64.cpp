/* Copyright (c) 2026 bhgv
 * EN: Encode common AMD64 operands and allocate virtual registers by last use.
 * RU: Кодировать общие операнды AMD64 и размещать виртуальные регистры по последнему использованию.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <algorithm>
#include <cstddef>
namespace fvm_avm2
{
namespace register_x64
{
namespace
{
const unsigned int FirstHome = 8;     /* xmm8 through xmm15 hold loop-carried Number values. */
const size_t HomeCount = 8;           /* Number of XMM homes crossing the back edge. */
const unsigned int Temporaries[] = {2, 3, 4, 5, 6, 7};
const unsigned int WordHomes[] = {8, 9, 11}; /* r8d, r9d, r11d retain signed locals. */
const unsigned int WordTemporaries[] = {3, 12, 13, 14, 15}; /* Callee-saved word temporaries. */


/* EN: Write a little-endian 32-bit operand at the reserved byte offset.
 * RU: Записать 32-битный операнд в порядке little-endian по зарезервированному смещению. */
void immediate(Bytes &bytes, size_t at, uint32_t data)
{
    for (unsigned int i = 0; i < FVM_JIT_IMMEDIATE_BYTES; ++i)
    {
        bytes[at + i] = static_cast<unsigned char>(data >> (i * FVM_JIT_BYTE_BITS));
    }
}
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
size_t word(Bytes &bytes, uint32_t data)
{
    const size_t at = bytes.size();
    bytes.resize(at + FVM_JIT_IMMEDIATE_BYTES);
    immediate(bytes, at, data);
    return at;
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void rex(Bytes &bytes, unsigned int reg, unsigned int rm, bool wide)
{
    const unsigned int extra = (reg >> 3) * 4 + (rm >> 3) + (wide ? 8 : 0);
    if (extra)
    {
        bytes.push_back(static_cast<unsigned char>(0x40 + extra));
    }
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
WordSaves::WordSaves(const fvm_detail::vector<Location> &values, const unsigned char *lanes, bool selective)
    : mask_(selective ? 0U : ~0U)
{
    for (size_t i = 0; selective && i < values.size(); ++i)
    {
        if ((!lanes || lanes[i]) && values[i].reg != NoMachineRegister)
        {
            mask_ |= 1U << values[i].reg;
        }
    }
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void WordSaves::emit(Bytes &bytes, bool restore) const
{
    const size_t count = sizeof(WordTemporaries) / sizeof(*WordTemporaries);
    for (size_t i = 0; i < count; ++i)
    {
        const unsigned int reg = WordTemporaries[restore ? count - 1 - i : i];
        if (mask_ & (1U << reg))
        {
            rex(bytes, 0, reg);
            const unsigned int opcode = restore ? FVM_AVM2_X64_POP_REG_BASE : FVM_AVM2_X64_PUSH_REG_BASE;
            bytes.push_back(static_cast<unsigned char>(opcode + (reg & FVM_AVM2_X64_REG_LOW_MASK)));
        }
    }
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
size_t conditional(Bytes &bytes, unsigned char condition)
{
    bytes.push_back(0x0f);
    bytes.push_back(condition);
    return word(bytes);
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
size_t jump(Bytes &bytes)
{
    bytes.push_back(FVM_JIT_JMP);
    return word(bytes);
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void relocate(Bytes &bytes, size_t at, size_t target)
{
    immediate(bytes, at, static_cast<uint32_t>(target - (at + FVM_JIT_IMMEDIATE_BYTES)));
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void frame_cell(Bytes &bytes, unsigned int reg, size_t offset)
{
    const unsigned int operand = (reg & 7) * 8 + 7; /* rdi, no SIB byte. */
    if (!offset)
    {
        bytes.push_back(static_cast<unsigned char>(operand));
    }
    else if (offset <= 127)
    {
        bytes.push_back(static_cast<unsigned char>(0x40 + operand));
        bytes.push_back(static_cast<unsigned char>(offset));
    }
    else
    {
        bytes.push_back(static_cast<unsigned char>(0x80 + operand));
        word(bytes, static_cast<uint32_t>(offset));
    }
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void move_word(Bytes &bytes, Location target, Location source, size_t stride)
{
    const unsigned int frame = 7; /* rdi points to the transfer cells. */
    if (target.reg != NoMachineRegister && source.reg != NoMachineRegister)
    {
        if (target.reg != source.reg)
        {
            rex(bytes, source.reg, target.reg);
            bytes.push_back(0x89); /* mov r/m32,r32 */
            bytes.push_back(static_cast<unsigned char>(0xc0 + (source.reg & 7) * 8 + (target.reg & 7)));
        }
        return;
    }
    if (target.reg == NoMachineRegister && source.reg == NoMachineRegister)
    {
        const Location scratch = {0, 0}; /* eax stages a memory-to-memory transfer. */
        move_word(bytes, scratch, source, stride);
        move_word(bytes, target, scratch, stride);
        return;
    }
    const bool load = target.reg != NoMachineRegister;
    const unsigned int reg = load ? target.reg : source.reg;
    rex(bytes, reg, frame);
    bytes.push_back(load ? 0x8b : 0x89); /* mov r32,r/m32 or mov r/m32,r32 */
    frame_cell(bytes, reg, (load ? source.slot : target.slot) * stride);
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void word_operand(Bytes &bytes, unsigned int opcode, unsigned int reg, Location operand, size_t stride)
{
    const bool memory = operand.reg == NoMachineRegister;
    const unsigned int rm = memory ? 7 : operand.reg;
    rex(bytes, reg, rm);
    if (opcode > 0xff)
    {
        bytes.push_back(static_cast<unsigned char>(opcode >> 8));
    }
    bytes.push_back(static_cast<unsigned char>(opcode));
    if (memory)
    {
        frame_cell(bytes, reg, operand.slot * stride);
    }
    else
    {
        bytes.push_back(static_cast<unsigned char>(0xc0 + (reg & 7) * 8 + (rm & 7)));
    }
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
PredicateJumps word_condition(Bytes &bytes, const RegisterCondition &condition,
    const Location *values, size_t stride)
{
    if (condition.left == NoRegisterValue)
    {
        const PredicateJumps absent = {NoRegisterValue, NoRegisterValue};
        return absent;
    }
    Location left = values[condition.left];
    if (condition.right == NoRegisterValue)
    {
        if (left.reg == NoMachineRegister)
        {
            const Location accumulator = {0, 0};
            move_word(bytes, accumulator, left, stride);
            left = accumulator;
        }
        word_operand(bytes, 0x85, left.reg, left, stride); /* test r32,r32 */
    }
    else
    {
        const Location right = values[condition.right];
        if (right.reg == NoMachineRegister)
        {
            if (left.reg == NoMachineRegister)
            {
                const Location accumulator = {0, 0};
                move_word(bytes, accumulator, left, stride);
                left = accumulator;
            }
            word_operand(bytes, 0x3b, left.reg, right, stride); /* cmp r32,r/m32 */
        }
        else
        {
            word_operand(bytes, 0x39, right.reg, left, stride); /* cmp r/m32,r32 */
        }
    }
    const unsigned char branches[] = {0x85, 0x84, 0x8c, 0x8e, 0x8f, 0x8d, 0x84, 0x85};
    const PredicateJumps jumps = {conditional(bytes, branches[condition.predicate]), NoRegisterValue};
    return jumps;
}


/* EN: Track the last use of one virtual value in emission order.
 * RU: Учитывать последнее использование виртуального значения в порядке выпуска. */
struct RegisterUse
{
    size_t instruction; /* IR instruction index, or the end of a block for its predicate. */
    size_t block;       /* Last outer block using this value when block tracking is enabled. */
};


/* EN: Fill last for each virtual value in loop, including predicates and
 * repeated inlined ranges. In block_local graphs record the outer block as
 * well, so a predicate can share the next instruction's index safely.
 * RU: Заполнить last для значений loop, включая условия и повторяемые
 * встроенные участки. При block_local также учитывать внешний блок,
 * поскольку условие может иметь индекс следующей команды. */
static void last_uses(const RegisterLoop &loop, bool block_local, fvm_detail::vector<RegisterUse> &last)
{
    const size_t instructions = loop.instructions.size();
    size_t block_index = 0;
    for (size_t i = 0; i < instructions; ++i)
    {
        while (block_local && block_index + 1 < loop.blocks.size() && i >= loop.blocks[block_index].end)
        {
            ++block_index;
        }
        const RegisterInstruction &ins = loop.instructions[i];
        const RegisterUse use = {i, block_index};
        if (ins.left != NoRegisterValue)
        {
            last[ins.left] = use;
        }
        if (ins.right != NoRegisterValue)
        {
            last[ins.right] = use;
        }
    }
    if (!loop.once && loop.blocks.empty())
    {
        last[loop.condition.left].instruction = instructions;
        if (loop.condition.right != NoRegisterValue)
        {
            last[loop.condition.right].instruction = instructions;
        }
    }
    for (size_t i = 0; i < loop.blocks.size(); ++i)
    {
        const RegisterBlock &block = loop.blocks[i];
        const size_t operands[] = {block.condition.left, block.condition.right};
        for (size_t j = 0; j < sizeof(operands) / sizeof(*operands); ++j)
        {
            if (operands[j] != NoRegisterValue)
            {
                RegisterUse &use = last[operands[j]];
                use.instruction = std::max(use.instruction, block.end);
                use.block = std::max(use.block, i);
            }
        }
    }
    for (size_t i = 0; i < loop.inline_cycles.size(); ++i)
    {
        const RegisterInlineCycle &cycle = loop.inline_cycles[i];
        for (size_t j = 0; j < cycle.first; ++j)
        {
            const size_t value = loop.instructions[j].output;
            if (value != NoRegisterValue &&
                last[value].instruction >= cycle.first && last[value].instruction < cycle.back_edge)
            {
                last[value].instruction = cycle.back_edge;
            }
        }
    }
}


/* EN: Place the arithmetic result at index in its destination register when
 * the matching local write is its last use in the same block. In a mixed
 * region lanes gives the representation of each result. A write that changes
 * representation still needs separate storage. On success set location from
 * homes. Reads that survive the write already have their own locations.
 * RU: Разместить результат по индексу index в регистре назначения, если
 * следующая запись локальной завершает его жизнь в том же блоке. В смешанном
 * участке lanes задаёт представление результатов. Запись с преобразованием
 * требует отдельного места. При успехе взять location из homes. Чтения,
 * живущие после записи, уже размещены отдельно. */
static bool result_home(const RegisterLoop &loop, size_t index, const RegisterUse &last,
                        const Location *homes, const unsigned char *lanes, Location &location)
{
    const RegisterInstruction &op = loop.instructions[index];
    const bool word_op = op.opcode >= RegisterAdd && op.opcode <= RegisterSignedWord;
    const bool number_op = op.opcode >= RegisterNumberAdd && op.opcode <= RegisterNumberNegate;
    if ((!word_op && !(lanes && number_op)) ||
        index + 1 >= loop.instructions.size() || last.instruction != index + 1 ||
        (last.block && index < loop.blocks[last.block - 1].end))
    {
        return false;
    }
    const RegisterInstruction &write = loop.instructions[index + 1];
    if (write.opcode != RegisterWrite || write.left != op.output || homes[write.home].reg == NoMachineRegister)
    {
        return false;
    }
    const RegisterHome &home = loop.homes[write.home];
    if (lanes && (!register_local_home(home.source) || home.word != (lanes[op.output] != 0)))
    {
        return false;
    }
    location = homes[write.home];
    return true;
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void allocate(const RegisterLoop &loop, const unsigned int *temporaries, size_t count,
              const Location *homes, fvm_detail::vector<Location> &values, size_t &words, const unsigned char *lanes,
              unsigned char lane)
{
    const size_t instructions = loop.instructions.size();
    const bool linear = loop.blocks.empty() && loop.inline_edges.empty() && loop.inline_cycles.empty();
    const bool block_local = !loop.blocks.empty() && !loop.inline_labels &&
        loop.inline_edges.empty() && loop.inline_cycles.empty();
    const bool direct_result = (linear || block_local) && (!lanes || !loop.inline_labels);
    fvm_detail::vector<RegisterUse> last(loop.values);
    last_uses(loop, block_local, last);

    /* EN: The next write bounds a borrow within an outer block or a linear
     * passage. With nested control flow borrow only homes without writes.
     * RU: Следующая запись ограничивает заимствование внутри внешнего блока
     * или линейного прохода. Во вложенном графе заимствовать только места без записей. */
    fvm_detail::vector<size_t> next_write(loop.homes.size());
    std::fill(next_write.begin(), next_write.end(), NoRegisterValue);
    for (size_t i = 0; !linear && !block_local && i < instructions; ++i)
    {
        const RegisterInstruction &ins = loop.instructions[i];
        if (ins.opcode == RegisterWrite)
        {
            next_write[ins.home] = 0;
        }
    }
    size_t block_index = loop.blocks.size();
    for (size_t i = instructions; i; --i)
    {
        while (block_local && block_index &&
            (block_index == loop.blocks.size() || i - 1 < loop.blocks[block_index - 1].end))
        {
            --block_index;
        }
        const RegisterInstruction &ins = loop.instructions[i - 1];
        if ((linear || block_local) && ins.opcode == RegisterWrite)
        {
            next_write[ins.home] = i - 1;
        }
        if (ins.opcode == RegisterRead && (!lanes || lanes[ins.output] == lane) &&
            homes[ins.home].reg != NoMachineRegister && last[ins.output].instruction <= next_write[ins.home] &&
            (linear || !loop.homes[ins.home].written ||
             (block_local && last[ins.output].block <= block_index)))
        {
            values[ins.output] = homes[ins.home];
        }
    }
    fvm_detail::vector<size_t> owner(count);
    std::fill(owner.begin(), owner.end(), NoRegisterValue);
    for (size_t i = 0; i < instructions; ++i)
    {
        const size_t output = loop.instructions[i].output;
        if (output == NoRegisterValue || (lanes && lanes[output] != lane))
        {
            continue;
        }
        Location &location = values[output];
        if (loop.instructions[i].opcode == RegisterRead && location.slot)
        {
            continue;
        }
        if (direct_result && result_home(loop, i, last[output], homes, lanes, location))
        {
            continue;
        }
        location.reg = NoMachineRegister;
        for (size_t j = 0; j < count; ++j)
        {
            if (owner[j] == NoRegisterValue || last[owner[j]].instruction <= i)
            {
                location.reg = temporaries[j];
                owner[j] = output;
                break;
            }
        }
        if (location.reg == NoMachineRegister)
        {
            location.slot = words++;
        }
    }
}


/* EN: Assign local homes and allocate independent GPR and XMM intervals.
 * RU: Назначить локальные места и независимо разместить интервалы GPR и XMM. */
void assign_mixed(const RegisterLoop &loop, MixedRegisters &registers, size_t &words)
{
    registers.homes.resize(loop.homes.size());
    registers.values.resize(loop.values);
    registers.word.resize(loop.values);
    size_t number_home = 0, word_home = 0;
    bool calls = loop.unary || loop.binary;
    for (size_t i = 0; !calls && i < loop.homes.size(); ++i)
    {
        calls = loop.homes[i].source == MovingKeySource || loop.homes[i].source == StoreKeySource;
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        Location &location = registers.homes[i];
        location.reg = NoMachineRegister;
        location.slot = i + 1;
        if (loop.homes[i].source == DenseKeySource || loop.homes[i].source == DenseSizeSource ||
            loop.homes[i].source == DirectFieldSource || loop.homes[i].source == BooleanSource)
        {
            continue;
        }
        if (!calls && loop.homes[i].word && word_home < sizeof(WordHomes) / sizeof(*WordHomes))
        {
            location.reg = WordHomes[word_home++];
        }
        else if (!calls && !loop.homes[i].word && number_home < HomeCount)
        {
            location.reg = FirstHome + static_cast<unsigned int>(number_home++);
        }
    }
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        const RegisterInstruction &ins = loop.instructions[i];
        if (ins.output != NoRegisterValue)
        {
            registers.word[ins.output] = register_word_result(ins) ||
                (ins.opcode == RegisterRead && loop.homes[ins.home].word);
        }
    }
    words = loop.homes.size() + 1;
    allocate(loop, Temporaries, calls ? 0 : sizeof(Temporaries) / sizeof(*Temporaries), registers.homes.begin(), registers.values,
             words, registers.word.begin(), 0);
    const size_t words_available = sizeof(WordTemporaries) / sizeof(*WordTemporaries) - !loop.texts.empty();
    allocate(loop, WordTemporaries, words_available, registers.homes.begin(), registers.values,
             words, registers.word.begin(), 1);
}

/* [GC:] EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void slot_number(Bytes &bytes, bool store)
{
    const unsigned char prefix[] = {0xf2, 0x0f}; /* movsd xmm0,[rdx+number] or reverse */
    append(bytes, prefix);
    bytes.push_back(store ? 0x11 : 0x10);
    bytes.push_back(0x82);
    word(bytes, offsetof(FVM_Value, number));
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void field_address(Bytes &bytes, size_t cell)
{
    const unsigned char address[] = {0x48, 0x8b, 0x97}; /* mov rdx,[rdi+disp32] */
    append(bytes, address);
    word(bytes, static_cast<uint32_t>(cell * sizeof(double)));
}
}
}
#endif
