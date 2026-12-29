/* Copyright (c) 2026 bhgv
 * EN: Encode common AMD64 operands and allocate virtual registers by last use.
 * RU: Кодировать общие операнды AMD64 и размещать виртуальные регистры по последнему использованию.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <algorithm>
namespace fvm_avm2
{
namespace register_x64
{
namespace
{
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
    bytes.push_back(static_cast<unsigned char>(0x80 + (reg & 7) * 8 + frame));
    word(bytes, static_cast<uint32_t>((load ? source.slot : target.slot) * stride));
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void allocate(const RegisterLoop &loop, const unsigned int *temporaries, size_t count,
              fvm_detail::vector<Location> &values, size_t &words, const unsigned char *lanes,
              unsigned char lane)
{
    fvm_detail::vector<size_t> last(loop.values);
    const size_t instructions = loop.instructions.size();
    for (size_t i = 0; i < instructions; ++i)
    {
        const RegisterInstruction &ins = loop.instructions[i];
        if (ins.left != NoRegisterValue)
        {
            last[ins.left] = i;
        }
        if (ins.right != NoRegisterValue)
        {
            last[ins.right] = i;
        }
    }
    if (!loop.once && loop.blocks.empty())
    {
        last[loop.condition.left] = instructions;
        if (loop.condition.right != NoRegisterValue)
        {
            last[loop.condition.right] = instructions;
        }
    }
    for (size_t i = 0; i < loop.blocks.size(); ++i)
    {
        const RegisterBlock &block = loop.blocks[i];
        if (block.condition.left != NoRegisterValue)
        {
            last[block.condition.left] = block.end;
        }
        if (block.condition.right != NoRegisterValue)
        {
            last[block.condition.right] = block.end;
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
        location.reg = NoMachineRegister;
        for (size_t j = 0; j < count; ++j)
        {
            if (owner[j] == NoRegisterValue || last[owner[j]] <= i)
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
}
}
#endif
