/* Copyright (c) 2026 bhgv
 * EN: Emit callback-free AMD64 Number loops with explicit conversion to machine words.
 * RU: Выпускать циклы Number для AMD64 без обратных вызовов с явным приведением к машинным словам.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include <cstddef>
#include <cstring>
#include <limits>

namespace fvm_avm2
{
namespace
{
using namespace register_x64;

const unsigned int LeftNumber = 0;    /* xmm0, arithmetic input and result. */
const unsigned int RightNumber = 1;   /* xmm1, arithmetic input or sign mask. */
const unsigned int FrameWords = 7;    /* rdi, address of the transfer buffer. */
const unsigned int FirstHome = 8;     /* xmm8 through xmm15 hold loop-carried Number values. */
const size_t HomeCount = 8;           /* Number of XMM homes crossing the back edge. */
const unsigned int Temporaries[] = {2, 3, 4, 5, 6, 7};
const unsigned int WordHomes[] = {8, 9, 11}; /* r8d, r9d, r11d retain signed locals. */
const unsigned int WordTemporaries[] = {3, 12, 13, 14, 15}; /* Callee-saved word temporaries. */
const Location AccumulatorWord = {0, 0}; /* eax, word conversion input and result. */
const Location LeftWord = {10, 0};      /* r10d, left input across a second conversion. */
const unsigned int ExponentShift = 52; /* Binary64 fraction bits before the exponent. */
const uint32_t ExponentMask = 2047;    /* Width of the Binary64 biased exponent. */
const uint32_t SignedWord64Exponent = 1023 + 63; /* First number magnitude beyond signed conversion. */
const uint32_t IntegralFractionBias = 1023 + 52; /* Bias before shifting fraction bits into an integer. */
const uint32_t MaximumWordShift = 31; /* Larger shifts leave the low 32 bits zero. */

/* EN: Track physical locations and lane membership for mixed scalar values.
 * RU: Хранить размещение и принадлежность к числовому пути для смешанных скаляров. */
struct MixedRegisters
{
    fvm_detail::vector<Location> homes;  /* Local homes in GPRs, XMM registers or memory. */
    fvm_detail::vector<Location> values; /* Compiler virtual values in the two register banks. */
    fvm_detail::vector<unsigned char> word; /* Set for virtual values whose payload is Int32. */
};

/* EN: Assign local homes and allocate independent GPR and XMM intervals.
 * RU: Назначить локальные места и независимо разместить интервалы GPR и XMM. */
void assign(const RegisterLoop &loop, MixedRegisters &registers, size_t &words)
{
    registers.homes.resize(loop.homes.size());
    registers.values.resize(loop.values);
    registers.word.resize(loop.values);
    size_t number_home = 0, word_home = 0;
    const bool calls = loop.unary || loop.binary;
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        Location &location = registers.homes[i];
        location.reg = NoMachineRegister;
        location.slot = i + 1;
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
    allocate(loop, Temporaries, calls ? 0 : sizeof(Temporaries) / sizeof(*Temporaries), registers.values,
             words, registers.word.begin(), 0);
    const size_t words_available = sizeof(WordTemporaries) / sizeof(*WordTemporaries) - !loop.texts.empty();
    allocate(loop, WordTemporaries, words_available, registers.values,
             words, registers.word.begin(), 1);
}

/* EN: Emit a scalar move with at least one XMM operand.
 * RU: Выпустить перенос скаляра с хотя бы одним операндом XMM. */
void move(Bytes &bytes, Location target, Location source)
{
    if (target.reg != NoMachineRegister && source.reg != NoMachineRegister)
    {
        if (target.reg != source.reg)
        {
            bytes.push_back(0xf2);
            rex(bytes, target.reg, source.reg);
            bytes.push_back(0x0f);
            bytes.push_back(0x10); /* movsd xmm,xmm */
            bytes.push_back(static_cast<unsigned char>(0xc0 + (target.reg & 7) * 8 + (source.reg & 7)));
        }
        return;
    }
    const bool load = target.reg != NoMachineRegister;
    const unsigned int reg = load ? target.reg : source.reg;
    bytes.push_back(0xf2);
    rex(bytes, reg, FrameWords);
    bytes.push_back(0x0f);
    bytes.push_back(load ? 0x10 : 0x11); /* movsd load or store */
    bytes.push_back(static_cast<unsigned char>(0x80 + (reg & 7) * 8 + FrameWords));
    word(bytes, static_cast<uint32_t>((load ? source.slot : target.slot) * sizeof(double)));
}

/* EN: Use a scratch XMM register for a memory-to-memory transfer.
 * RU: Использовать рабочий XMM-регистр для переноса между двумя ячейками памяти. */
void transfer(Bytes &bytes, Location target, Location source)
{
    if (target.reg == NoMachineRegister && source.reg == NoMachineRegister)
    {
        const Location scratch = {LeftNumber, 0};
        move(bytes, scratch, source);
        move(bytes, target, scratch);
        return;
    }
    move(bytes, target, source);
}

/* EN: Load the exact Binary64 bit representation from the emitted instruction stream.
 * RU: Загрузить точное битовое представление binary64 из потока машинных команд. */
void literal(Bytes &bytes, uint64_t bits, unsigned int target)
{
    const unsigned char movabs[] = {0x48, 0xb8}; /* movabs rax,imm64 */
    append(bytes, movabs);
    word(bytes, static_cast<uint32_t>(bits));
    word(bytes, static_cast<uint32_t>(bits >> 32));
    bytes.push_back(0x66);
    rex(bytes, target, 0, true);
    bytes.push_back(0x0f);
    bytes.push_back(0x6e); /* movq xmm,rax */
    bytes.push_back(static_cast<unsigned char>(0xc0 + (target & 7) * 8));
}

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

/* EN: Apply one word operator with the two operands held in r10d and eax.
 * RU: Выполнить операцию над словами, хранящимися в r10d и eax. */
void word_arithmetic(Bytes &bytes, RegisterOpcode opcode)
{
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

/* EN: Read an Int32 operand, converting from Number only at a lane boundary.
 * RU: Получить операнд Int32, приводя Number только на границе двух путей. */
void read_word(Bytes &bytes, Location target, const MixedRegisters &registers, size_t value)
{
    if (registers.word[value])
    {
        move_word(bytes, target, registers.values[value], sizeof(double));
        return;
    }
    const Location scratch = {RightNumber, 0};
    move(bytes, scratch, registers.values[value]);
    to_word(bytes, RightNumber);
    move_word(bytes, target, AccumulatorWord, sizeof(double));
}

/* EN: Read a binary64 operand, widening Int32 only when the consumer needs Number.
 * RU: Получить операнд binary64, расширяя Int32 только для команды над Number. */
void read_number(Bytes &bytes, Location target, const MixedRegisters &registers, size_t value)
{
    if (!registers.word[value])
    {
        transfer(bytes, target, registers.values[value]);
        return;
    }
    move_word(bytes, AccumulatorWord, registers.values[value], sizeof(double));
    const unsigned int xmm = target.reg == NoMachineRegister ? LeftNumber : target.reg;
    bytes.push_back(0xf2);
    rex(bytes, xmm, 0);
    bytes.push_back(0x0f);
    bytes.push_back(0x2a); /* cvtsi2sd xmm,eax */
    bytes.push_back(static_cast<unsigned char>(0xc0 + (xmm & 7) * 8));
    if (target.reg == NoMachineRegister)
    {
        const Location scratch = {xmm, 0};
        move(bytes, target, scratch);
    }
}

/* EN: Convert the index only after checking both bounds. Load one ASCII byte through r15.
 * RU: Привести индекс после проверки обеих границ. Прочитать один байт ASCII через r15. */
void ascii_character(Bytes &bytes, size_t text)
{
    const size_t offset = text * sizeof(RegisterTextView);
    const unsigned char zero[] = {0x66, 0x0f, 0x57, 0xc9};    /* xorpd xmm1,xmm1 */
    const unsigned char compare[] = {0x66, 0x0f, 0x2e, 0xc1}; /* ucomisd xmm0,xmm1 */
    append(bytes, zero);
    append(bytes, compare);
    const size_t negative = conditional(bytes, 0x82); /* jb: negative or unordered */
    const unsigned char length[] = {0x49, 0x8b, 0x87}; /* mov rax,[r15+disp32] */
    append(bytes, length);
    word(bytes, static_cast<uint32_t>(offset + offsetof(RegisterTextView, bytes)));
    const unsigned char widen[] = {0xf2, 0x48, 0x0f, 0x2a, 0xc8}; /* cvtsi2sd xmm1,rax */
    append(bytes, widen);
    append(bytes, compare);
    const size_t outside = conditional(bytes, 0x83); /* jae: index >= length */
    const unsigned char valid[] = {
        0xf2, 0x48, 0x0f, 0x2c, 0xc0, /* cvttsd2si rax,xmm0 */
        0x49, 0x8b, 0x8f              /* mov rcx,[r15+disp32] */
    };
    append(bytes, valid);
    word(bytes, static_cast<uint32_t>(offset + offsetof(RegisterTextView, data)));
    const unsigned char load[] = {
        0x0f, 0xb6, 0x04, 0x01,      /* movzx eax,byte [rcx+rax] */
        0xf2, 0x0f, 0x2a, 0xc0       /* cvtsi2sd xmm0,eax */
    };
    append(bytes, load);
    const size_t finish = jump(bytes);
    relocate(bytes, negative, bytes.size());
    relocate(bytes, outside, bytes.size());
    const double nan = std::numeric_limits<double>::quiet_NaN();
    uint64_t bits;
    std::memcpy(&bits, &nan, sizeof(bits));
    literal(bytes, bits, LeftNumber);
    relocate(bytes, finish, bytes.size());
}

/* EN: Lower one numeric instruction, preserving the original order of operands.
 * RU: Понизить одну числовую команду с сохранением исходного порядка операндов. */
void instruction(Bytes &bytes, const RegisterInstruction &ins, const MixedRegisters &registers,
                 const RegisterLoop &loop)
{
    const Location left = {LeftNumber, 0}, right = {RightNumber, 0};
    if (ins.opcode == RegisterLiteral)
    {
        const Location target = registers.values[ins.output];
        if (registers.word[ins.output])
        {
            bytes.push_back(0xb8); /* mov eax,imm32 */
            word(bytes, static_cast<uint32_t>(static_cast<int32_t>(ins.literal)));
            move_word(bytes, target, AccumulatorWord, sizeof(double));
            return;
        }
        uint64_t bits;
        std::memcpy(&bits, &ins.literal, sizeof(bits));
        literal(bytes, bits, target.reg == NoMachineRegister ? LeftNumber : target.reg);
        if (target.reg == NoMachineRegister)
        {
            move(bytes, target, left);
        }
        return;
    }
    if (ins.opcode == RegisterRead)
    {
        if (registers.word[ins.output])
        {
            move_word(bytes, registers.values[ins.output], registers.homes[ins.home], sizeof(double));
        }
        else
        {
            transfer(bytes, registers.values[ins.output], registers.homes[ins.home]);
        }
        return;
    }
    if (ins.opcode == RegisterWrite)
    {
        if (loop.homes[ins.home].word)
        {
            move_word(bytes, registers.homes[ins.home], registers.values[ins.left], sizeof(double));
        }
        else
        {
            read_number(bytes, registers.homes[ins.home], registers, ins.left);
        }
        return;
    }
    if (ins.opcode == RegisterAsciiChar)
    {
        read_number(bytes, left, registers, ins.left);
        ascii_character(bytes, ins.home);
    }
    else if (ins.opcode == RegisterMathCall)
    {
        read_number(bytes, left, registers, ins.left);
        if (loop.binary)
        {
            read_number(bytes, right, registers, ins.right);
        }
        uint64_t address;
        if (loop.binary)
        {
            std::memcpy(&address, &loop.binary, sizeof(address));
        }
        else
        {
            std::memcpy(&address, &loop.unary, sizeof(address));
        }
        /* EN: System V takes Number arguments in xmm0/xmm1 and returns in xmm0.
         * Keep buffer and work registers across the call. The five entry pushes
         * and these two saves preserve the ABI's 16-byte call alignment.
         * RU: System V принимает Number в xmm0/xmm1 и возвращает в xmm0.
         * Сохранить регистры буфера и бюджета, сохраняя выравнивание в 16 байт. */
        const unsigned char save[] = {0x57, 0x56, 0x48, 0xb8}; /* push rdi,rsi; movabs rax,imm64 */
        append(bytes, save);
        word(bytes, static_cast<uint32_t>(address));
        word(bytes, static_cast<uint32_t>(address >> 32));
        const unsigned char invoke[] = {0xff, 0xd0, 0x5e, 0x5f}; /* call rax; pop rsi,rdi */
        append(bytes, invoke);
    }
    else if (ins.opcode == RegisterNumberNegate)
    {
        read_number(bytes, left, registers, ins.left);
        literal(bytes, uint64_t(1) << 63, RightNumber);
        const unsigned char flip[] = {0x66, 0x0f, 0x57, 0xc1}; /* xorpd xmm0,xmm1 */
        append(bytes, flip);
    }
    else if (ins.opcode >= RegisterNumberAdd)
    {
        read_number(bytes, left, registers, ins.left);
        read_number(bytes, right, registers, ins.right);
        const unsigned char arithmetic[] = {0x58, 0x5c, 0x59, 0x5e}; /* addsd, subsd, mulsd, divsd */
        const unsigned char operation[] = {0xf2, 0x0f, arithmetic[ins.opcode - RegisterNumberAdd], 0xc1};
        append(bytes, operation);
    }
    else
    {
        if (ins.right != NoRegisterValue)
        {
            read_word(bytes, LeftWord, registers, ins.left);
            read_word(bytes, AccumulatorWord, registers, ins.right);
            word_arithmetic(bytes, ins.opcode);
        }
        else
        {
            read_word(bytes, AccumulatorWord, registers, ins.left);
        }
        if (registers.word[ins.output])
        {
            move_word(bytes, registers.values[ins.output], AccumulatorWord, sizeof(double));
            return;
        }
        const unsigned char convert[] = {0x89, 0xc0, 0xf2, 0x48, 0x0f, 0x2a, 0xc0}; /* zero-extend eax; cvtsi2sd xmm0,rax */
        append(bytes, convert);
    }
    move(bytes, registers.values[ins.output], left);
}

/* EN: Emit a word or Number condition without binding its destinations.
 * RU: Выпустить условие над словом или Number без привязки адресов перехода. */
PredicateJumps compare(Bytes &bytes, const RegisterCondition &condition, const MixedRegisters &registers)
{
    if (condition.left == NoRegisterValue)
    {
        const PredicateJumps absent = {NoRegisterValue, NoRegisterValue};
        return absent;
    }
    const bool binary = condition.right != NoRegisterValue;
    const bool words = registers.word[condition.left] && (!binary || registers.word[condition.right]);
    size_t unordered = NoRegisterValue;
    if (words)
    {
        read_word(bytes, LeftWord, registers, condition.left);
        if (binary)
        {
            read_word(bytes, AccumulatorWord, registers, condition.right);
            const unsigned char compare[] = {0x41, 0x39, 0xc2}; /* cmp r10d,eax */
            append(bytes, compare);
        }
        else
        {
            const unsigned char truth[] = {0x45, 0x85, 0xd2}; /* test r10d,r10d */
            append(bytes, truth);
        }
    }
    else
    {
        const Location left = {LeftNumber, 0}, right = {RightNumber, 0};
        read_number(bytes, left, registers, condition.left);
        if (binary)
        {
            read_number(bytes, right, registers, condition.right);
        }
        else
        {
            const unsigned char zero[] = {0x66, 0x0f, 0x57, 0xc9}; /* xorpd xmm1,xmm1 */
            append(bytes, zero);
        }
        const unsigned char compare[] = {0x66, 0x0f, 0x2e, 0xc1}; /* ucomisd xmm0,xmm1 */
        append(bytes, compare);
        unordered = conditional(bytes, 0x8a); /* jp unordered */
    }
    const unsigned char word_conditions[] = {0x85, 0x84, 0x8c, 0x8e, 0x8f, 0x8d, 0x84, 0x85};
    const unsigned char number_conditions[] = {0x85, 0x84, 0x82, 0x86, 0x87, 0x83, 0x84, 0x85};
    const PredicateJumps jumps = {
        conditional(bytes, words ? word_conditions[condition.predicate] : number_conditions[condition.predicate]),
        unordered
    };
    return jumps;
}
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool emit_number_loop(const RegisterLoop &loop, FVM_JitCode &child, size_t &words, size_t available_bytes)
{
    MixedRegisters registers;
    assign(loop, registers, words);
    Bytes bytes;
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3,
        0x53, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57}; /* push rbx,r12,r13,r14,r15 */
    append(bytes, entry);
    if (!loop.texts.empty())
    {
        const unsigned char frame[] = {0x49, 0x89, 0xd7}; /* mov r15,rdx */
        append(bytes, frame);
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const Location home = registers.homes[i];
        if (home.reg != NoMachineRegister)
        {
            const Location memory = {NoMachineRegister, i + 1};
            if (loop.homes[i].word)
            {
                move_word(bytes, home, memory, sizeof(double));
            }
            else
            {
                move(bytes, home, memory);
            }
        }
    }
    Flow flow(bytes, loop, words, sizeof(double));
    const size_t start = bytes.size();
    size_t cursor = 0;
    const bool branching = !loop.blocks.empty();
    const size_t blocks = branching ? loop.blocks.size() : 1;
    for (size_t i = 0; i < blocks; ++i)
    {
        if (branching)
        {
            flow.begin(i);
        }
        const size_t end = branching ? loop.blocks[i].end : loop.instructions.size();
        for (; cursor < end; ++cursor)
        {
            instruction(bytes, loop.instructions[cursor], registers, loop);
            if (bytes.size() > available_bytes)
            {
                return false;
            }
        }
        if (branching)
        {
            flow.edge(i, compare(bytes, loop.blocks[i].condition, registers));
        }
        else if (loop.once)
        {
            complete_region(bytes);
        }
        else
        {
            debit_iteration(bytes);
            linear_back_edge(bytes, loop.condition, compare(bytes, loop.condition, registers), start);
        }
    }
    if (branching)
    {
        flow.finish();
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const Location home = registers.homes[i];
        if (loop.homes[i].written && home.reg != NoMachineRegister)
        {
            const Location memory = {NoMachineRegister, i + 1};
            if (loop.homes[i].word)
            {
                move_word(bytes, memory, home, sizeof(double));
            }
            else
            {
                move(bytes, memory, home);
            }
        }
    }
    const unsigned char exit[] = {0x48, 0x89, 0xf0, /* mov rax,rsi */
        0x41, 0x5f, 0x41, 0x5e, 0x41, 0x5d, 0x41, 0x5c, 0x5b, FVM_JIT_RET};
    append(bytes, exit);
    if (bytes.size() > available_bytes ||
        fvm_port_code_create(bytes.begin(), bytes.size(), &child.memory, &child.mapped) != FVM_OK)
    {
        return false;
    }
    child.bytes = bytes.size();
    return true;
}
}
#endif
