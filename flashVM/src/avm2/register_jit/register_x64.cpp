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


#include "register_mixed_locations.inc"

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
