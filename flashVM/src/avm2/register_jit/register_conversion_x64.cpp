/* Copyright (c) 2026 bhgv
 * EN: Emit exact Number-to-word conversions and mixed-lane word operations on AMD64.
 * RU: Выпускать точные преобразования Number в слово и операции над словами на AMD64.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
namespace fvm_avm2
{
namespace register_x64
{
const unsigned int ExponentShift = 52; /* Binary64 fraction bits before the exponent. */
const uint32_t ExponentMask = 2047;    /* Width of the Binary64 biased exponent. */
const uint32_t SignedWord64Exponent = 1023 + 63; /* First number magnitude beyond signed conversion. */
const uint32_t IntegralFractionBias = 1023 + 52; /* Bias before shifting fraction bits into an integer. */
const uint32_t MaximumWordShift = 31; /* Larger shifts leave the low 32 bits zero. */

/* EN: Convert Binary64 to a modulo-2^32 word in eax, including large exponents and NaN.
 * RU: Привести binary64 в eax по модулю 2³² с учётом больших показателей и NaN. */
void to_word(Bytes &bytes, unsigned int xmm)
{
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

    const unsigned char convert[] = {0xf2, 0x48, 0x0f, 0x2c}; /* cvttsd2si rax,xmm */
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
bool shift_word(Bytes &bytes, RegisterOpcode opcode)
{
    unsigned char operand;
    switch (opcode)
    {
    case RegisterShiftLeft: operand = 0xe0; break;     /* shl eax,cl */
    case RegisterShiftRight: operand = 0xf8; break;    /* sar eax,cl */
    case RegisterShiftUnsigned: operand = 0xe8; break; /* shr eax,cl */
    default: return false;
    }
    bytes.push_back(0xd3);
    bytes.push_back(operand);
    return true;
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
}
#endif
