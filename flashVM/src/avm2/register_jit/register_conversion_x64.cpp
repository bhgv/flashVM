/* Copyright (c) 2026 bhgv
 * EN: Emit exact Number-to-word conversions and mixed-lane word operations on AMD64.
 * RU: Выпускать точные преобразования Number в слово и операции над словами на AMD64.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../../core/numeric_words.hpp"
#include <algorithm>
namespace fvm_avm2
{
namespace register_x64
{
const unsigned int ExponentShift = 52; /* Binary64 fraction bits before the exponent. */
const uint32_t ExponentMask = 2047;    /* Width of the Binary64 biased exponent. */
const uint32_t SignedWord64Exponent = 1023 + 63; /* First number magnitude beyond signed conversion. */
const uint32_t IntegralFractionBias = 1023 + 52; /* Bias before shifting fraction bits into an integer. */
const uint32_t MaximumWordShift = 31; /* Larger shifts leave the low 32 bits zero. */


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void to_word(Bytes &bytes, unsigned int xmm, bool bounded)
{
    const unsigned char convert[] = {0xf2, 0x48, 0x0f, 0x2c}; /* cvttsd2si rax,xmm */
    if (bounded)
    {
        append(bytes, convert);
        bytes.push_back(static_cast<unsigned char>(0xc0 + xmm));
        return;
    }
    const unsigned char bits[] = {
        0x66, 0x48, 0x0f, 0x7e /* movq rax,xmm */
    };
    append(bytes, bits);
    bytes.push_back(static_cast<unsigned char>(0xc0 + xmm * 8));
    const unsigned char exponent[] = {0x48, 0x89, 0xc1, 0x48, 0xc1, 0xe9}; /* mov rcx,rax; shr rcx,imm */
    append(bytes, exponent);
    bytes.push_back(ExponentShift);
    const unsigned char mask[] = {0x81, 0xe1}; /* and ecx,imm32 */
    append(bytes, mask);
    word(bytes, ExponentMask);
    const unsigned char compare[] = {0x81, 0xf9}; /* cmp ecx,imm32 */
    append(bytes, compare);
    word(bytes, SignedWord64Exponent);
    const size_t large = conditional(bytes, 0x83); /* jae large */

    append(bytes, convert);
    bytes.push_back(static_cast<unsigned char>(0xc0 + xmm));
    const size_t complete = jump(bytes);

    relocate(bytes, large, bytes.size());
    const unsigned char shift[] = {0x81, 0xe9}; /* sub ecx,imm32 */
    append(bytes, shift);
    word(bytes, IntegralFractionBias);
    const unsigned char limit[] = {0x83, 0xf9}; /* cmp ecx,imm8 */
    append(bytes, limit);
    bytes.push_back(MaximumWordShift);
    const size_t zero = conditional(bytes, 0x87); /* ja zero, includes NaN/Inf exponent */
    const unsigned char sign[] = {0x48, 0x89, 0xc2, 0xd3, 0xe0, 0x48, 0x85, 0xd2}; /* mov rdx,rax; shl eax,cl; test rdx,rdx */
    append(bytes, sign);
    const size_t positive = conditional(bytes, 0x89); /* jns complete */
    const unsigned char negate[] = {0xf7, 0xd8}; /* neg eax */
    append(bytes, negate);
    const size_t negative = jump(bytes);
    relocate(bytes, zero, bytes.size());
    const unsigned char clear[] = {0x31, 0xc0}; /* xor eax,eax */
    append(bytes, clear);
    relocate(bytes, complete, bytes.size());
    relocate(bytes, positive, bytes.size());
    relocate(bytes, negative, bytes.size());
}

/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
bool shift_word(Bytes &bytes, RegisterOpcode opcode, int count, unsigned int target)
{
    unsigned char operand;
    switch (opcode)
    {
    case RegisterShiftLeft: operand = 0xe0; break;     /* shl eax,cl */
    case RegisterShiftRight: operand = 0xf8; break;    /* sar eax,cl */
    case RegisterShiftUnsigned: operand = 0xe8; break; /* shr eax,cl */
    default: return false;
    }
    if (count)
    {
        rex(bytes, 0, target);
        bytes.push_back(count < 0 ? 0xd3 : count == 1 ? 0xd1 : 0xc1);
        bytes.push_back(static_cast<unsigned char>(operand + (target & 7)));
        if (count > 1)
        {
            bytes.push_back(static_cast<unsigned char>(count));
        }
    }
    return true;
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
bool word_unary(Bytes &bytes, RegisterOpcode opcode, unsigned int target)
{
    if (opcode != RegisterNot && opcode != RegisterNegateWord)
    {
        return false;
    }
    rex(bytes, 0, target);
    bytes.push_back(0xf7);
    bytes.push_back(static_cast<unsigned char>((opcode == RegisterNot ? 0xd0 : 0xd8) + (target & 7)));
    return true;
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
bool word_literal(Bytes &bytes, RegisterOpcode opcode, uint32_t value, unsigned int target)
{
    if (opcode == RegisterShiftLeft || opcode == RegisterShiftRight || opcode == RegisterShiftUnsigned)
    {
        return shift_word(bytes, opcode, static_cast<int>(value), target);
    }
    const uint32_t signed_byte_max = 127; /* Largest positive value encoded by a sign-extended byte. */
    const bool short_form = value <= signed_byte_max || value >= FVM_UINT32_MASK - signed_byte_max;
    if (opcode == RegisterMultiply)
    {
        rex(bytes, target, target);
        bytes.push_back(short_form ? 0x6b : 0x69); /* imul reg,reg,imm */
        bytes.push_back(static_cast<unsigned char>(0xc0 + (target & 7) * 9));
    }
    else
    {
        unsigned char arithmetic;
        switch (opcode)
        {
        case RegisterAdd: arithmetic = 0; break;      /* add */
        case RegisterOr: arithmetic = 1; break;       /* or */
        case RegisterAnd: arithmetic = 4; break;      /* and */
        case RegisterSubtract: arithmetic = 5; break; /* sub */
        case RegisterXor: arithmetic = 6; break;      /* xor */
        default: return false;
        }
        if (short_form || target)
        {
            rex(bytes, 0, target);
            bytes.push_back(short_form ? 0x83 : 0x81);
            bytes.push_back(static_cast<unsigned char>(0xc0 + arithmetic * 8 + (target & 7)));
        }
        else
        {
            bytes.push_back(static_cast<unsigned char>(0x05 + arithmetic * 8)); /* op eax,imm32 */
        }
    }
    if (short_form)
    {
        bytes.push_back(static_cast<unsigned char>(value));
    }
    else
    {
        word(bytes, value);
    }
    return true;
}


/* EN: Emit a two-register operation whose result stays in target.
 * RU: Выпустить операцию двух регистров с результатом в target. */
void word_registers(Bytes &bytes, RegisterOpcode opcode, unsigned int target, unsigned int source)
{
    unsigned char operation;
    switch (opcode)
    {
    case RegisterAdd: operation = 0x01; break;
    case RegisterSubtract: operation = 0x29; break;
    case RegisterAnd: operation = 0x21; break;
    case RegisterOr: operation = 0x09; break;
    case RegisterXor: operation = 0x31; break;
    case RegisterMultiply:
        rex(bytes, target, source);
        bytes.push_back(0x0f);
        bytes.push_back(0xaf); /* imul reg,r/m32 */
        bytes.push_back(static_cast<unsigned char>(0xc0 + (target & 7) * 8 + (source & 7)));
        return;
    default:
        return;
    }
    rex(bytes, source, target);
    bytes.push_back(operation);
    bytes.push_back(static_cast<unsigned char>(0xc0 + (source & 7) * 8 + (target & 7)));
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void word_operation(Bytes &bytes, const RegisterInstruction &ins, const Location *values, size_t stride)
{
    const Location output = values[ins.output];
    const Location scratch = {0, 0}, count = {1, 0};
    Location dst = output.reg == NoMachineRegister ? scratch : output;
    Location lhs = values[ins.left];
    if (ins.right == NoRegisterValue)
    {
        move_word(bytes, dst, lhs, stride);
        if (!word_unary(bytes, ins.opcode, dst.reg))
        {
            word_literal(bytes, ins.opcode, static_cast<uint32_t>(ins.literal), dst.reg);
        }
    }
    else
    {
        Location rhs = values[ins.right];
        if (ins.opcode == RegisterShiftLeft || ins.opcode == RegisterShiftRight || ins.opcode == RegisterShiftUnsigned)
        {
            move_word(bytes, count, rhs, stride);
            move_word(bytes, dst, lhs, stride);
            shift_word(bytes, ins.opcode, -1, dst.reg);
        }
        else
        {
            if (dst.reg == rhs.reg && lhs.reg != rhs.reg)
            {
                if (ins.opcode == RegisterSubtract)
                {
                    dst = scratch;
                }
                else
                {
                    std::swap(lhs, rhs);
                }
            }
            if (rhs.reg == NoMachineRegister)
            {
                move_word(bytes, count, rhs, stride);
                rhs = count;
            }
            move_word(bytes, dst, lhs, stride);
            word_registers(bytes, ins.opcode, dst.reg, rhs.reg);
        }
    }
    move_word(bytes, output, dst, stride);
}


/* EN: Apply one word operator with the two operands held in r10d and eax.
 * RU: Выполнить операцию над словами, хранящимися в r10d и eax. */
void word_arithmetic(Bytes &bytes, RegisterOpcode opcode)
{
    if (opcode == RegisterShiftLeft || opcode == RegisterShiftRight || opcode == RegisterShiftUnsigned)
    {
        const unsigned char operands[] = {0x89, 0xc1, 0x44, 0x89, 0xd0}; /* mov ecx,eax; mov eax,r10d */
        append(bytes, operands);
        shift_word(bytes, opcode);
        return;
    }
    if (opcode == RegisterMultiply)
    {
        const unsigned char multiply[] = {0x41, 0x0f, 0xaf, 0xc2}; /* imul eax,r10d */
        append(bytes, multiply);
        return;
    }
    unsigned char operation = 0;
    switch (opcode)
    {
    case RegisterAdd: operation = 0x01; break;
    case RegisterSubtract: operation = 0x29; break;
    case RegisterAnd: operation = 0x21; break;
    case RegisterOr: operation = 0x09; break;
    case RegisterXor: operation = 0x31; break;
    default: return;
    }
    const unsigned char calculate[] = {0x41, operation, 0xc2, 0x44, 0x89, 0xd0}; /* op r10d,eax; mov eax,r10d */
    append(bytes, calculate);
}

}

namespace
{


/* EN: Identify word operations lowered to an AMD64 immediate.
 * RU: Определить операции над словом с непосредственным операндом AMD64. */
bool accepts_literal(RegisterOpcode opcode)
{
    return (opcode >= RegisterAdd && opcode <= RegisterShiftRight) || opcode == RegisterShiftUnsigned;
}


/* EN: Keep definitions for the two inputs when present.
 * RU: Сохранить определения двух входов при их наличии. */
void keep_inputs(fvm_detail::vector<unsigned char> &used, size_t left, size_t right)
{
    if (left != NoRegisterValue)
    {
        used[left] = 1;
    }
    if (right != NoRegisterValue)
    {
        used[right] = 1;
    }
}
}


/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
void fold_word_literals(RegisterLoop &loop)
{
    size_t first = 0;
    for (; first < loop.instructions.size() && !accepts_literal(loop.instructions[first].opcode); ++first)
    {
    }
    if (first == loop.instructions.size())
    {
        return;
    }
    fvm_detail::vector<size_t> definitions(loop.values);
    std::fill(definitions.begin(), definitions.end(), NoRegisterValue);
    fvm_detail::vector<unsigned char> used(loop.values);
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        RegisterInstruction &ins = loop.instructions[i];
        if (ins.opcode == RegisterLiteral)
        {
            definitions[ins.output] = i;
        }
        else if (accepts_literal(ins.opcode) && ins.right != NoRegisterValue && definitions[ins.right] != NoRegisterValue)
        {
            const RegisterInstruction &constant = loop.instructions[definitions[ins.right]];
            const unsigned long word = fvm_numeric_word(constant.literal);
            const bool shift = ins.opcode == RegisterShiftLeft || ins.opcode == RegisterShiftRight ||
                ins.opcode == RegisterShiftUnsigned;
            ins.literal = shift ? word & FVM_UINT32_SHIFT_MASK : word;
            ins.right = NoRegisterValue;
        }
        keep_inputs(used, ins.left, ins.right);
    }
    if (!loop.once && loop.blocks.empty())
    {
        keep_inputs(used, loop.condition.left, loop.condition.right);
    }
    for (size_t i = 0; i < loop.blocks.size(); ++i)
    {
        const RegisterCondition &condition = loop.blocks[i].condition;
        keep_inputs(used, condition.left, condition.right);
    }
    for (size_t i = 0; i < loop.values; ++i)
    {
        if (!used[i] && definitions[i] != NoRegisterValue)
        {
            loop.instructions[definitions[i]].output = NoRegisterValue;
        }
    }
}

}
#endif
