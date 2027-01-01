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
const Location AccumulatorWord = {0, 0}; /* eax, word conversion input and result. */
const Location LeftWord = {10, 0};      /* r10d, left input across a second conversion. */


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
    frame_cell(bytes, reg, (load ? source.slot : target.slot) * sizeof(double));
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
    to_word(bytes, RightNumber, registers.bounded[value] != 0);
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
    const unsigned int xmm = target.reg == NoMachineRegister ? LeftNumber : target.reg;
    bytes.push_back(0xf2);
    word_operand(bytes, 0x0f2a, xmm, registers.values[value], sizeof(double)); /* cvtsi2sd xmm,r/m32 */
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
                 const RegisterLoop &loop, fvm_detail::vector<size_t> &misses)
{
    const Location left = {LeftNumber, 0}, right = {RightNumber, 0};
    if (ins.opcode == RegisterLiteral)
    {
        if (ins.output == NoRegisterValue)
        {
            return;
        }
        const Location target = registers.values[ins.output];
        if (registers.word[ins.output])
        {
            const Location reg = {target.reg == NoMachineRegister ? AccumulatorWord.reg : target.reg, 0};
            rex(bytes, 0, reg.reg);
            bytes.push_back(static_cast<unsigned char>(0xb8 + (reg.reg & 7))); /* mov r32,imm32 */
            word(bytes, static_cast<uint32_t>(static_cast<int32_t>(ins.literal)));
            move_word(bytes, target, reg, sizeof(double));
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
    if ((ins.opcode == RegisterRead || ins.opcode == RegisterWrite) &&
        loop.homes[ins.home].source == DirectFieldSource)
    {
        const bool store = ins.opcode == RegisterWrite;
        if (store)
        {
            read_number(bytes, left, registers, ins.left);
        }
        field_address(bytes, ins.home + 1);
        slot_number(bytes, store);
        if (!store)
        {
            move(bytes, registers.values[ins.output], left);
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
    if ((ins.opcode == RegisterIndexRead || ins.opcode == RegisterIndexWrite) &&
        loop.homes[ins.home].source == DenseKeySource)
    {
        const bool word = registers.word[ins.left] != 0;
        if (word)
        {
            read_word(bytes, AccumulatorWord, registers, ins.left);
        }
        else
        {
            read_number(bytes, left, registers, ins.left);
        }
        dense_address(bytes, ins.home + 1, word, misses);
        if (ins.opcode == RegisterIndexWrite)
        {
            read_number(bytes, left, registers, ins.right);
            slot_number(bytes, true);
            return;
        }
        slot_number(bytes, false);
    }
    else if (ins.opcode == RegisterIndexRead || ins.opcode == RegisterIndexWrite)
    {
        read_number(bytes, left, registers, ins.left);
        if (ins.opcode == RegisterIndexWrite)
        {
            read_number(bytes, right, registers, ins.right);
            misses.push_back(indexed_number(bytes, ins.home + 1, true));
            return;
        }
        misses.push_back(indexed_number(bytes, ins.home + 1, false));
    }
    else if (ins.opcode == RegisterAsciiChar)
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
        /* EN: System V passes Number in xmm0/xmm1 and returns in xmm0. The entry
         * pushes and these buffer/work saves preserve the 16-byte call alignment.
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
        const unsigned int arithmetic[] = {0x0f58, 0x0f5c, 0x0f59, 0x0f5e}; /* addsd, subsd, mulsd, divsd */
        Location rhs = registers.values[ins.right];
        read_number(bytes, left, registers, ins.left);
        /* EN: Read a spilled Number through the instruction itself. Keep XMM
         * inputs on the same scratch path to preserve their dependencies.
         * RU: Прочитать выгруженный Number самой арифметической командой.
         * Входы XMM оставить на прежнем пути с временными регистрами. */
        if (registers.word[ins.right] || rhs.reg != NoMachineRegister)
        {
            read_number(bytes, right, registers, ins.right);
            rhs = right;
        }
        bytes.push_back(0xf2);
        word_operand(bytes, arithmetic[ins.opcode - RegisterNumberAdd], LeftNumber, rhs, sizeof(double));
    }
    else
    {
        if (registers.word[ins.output] && registers.word[ins.left] &&
            (ins.right == NoRegisterValue || registers.word[ins.right]))
        {
            word_operation(bytes, ins, registers.values.begin(), sizeof(double));
            return;
        }
        if (ins.right != NoRegisterValue)
        {
            read_word(bytes, LeftWord, registers, ins.left);
            read_word(bytes, AccumulatorWord, registers, ins.right);
            word_arithmetic(bytes, ins.opcode);
        }
        else
        {
            read_word(bytes, AccumulatorWord, registers, ins.left);
            if (!word_unary(bytes, ins.opcode))
            {
                word_literal(bytes, ins.opcode, static_cast<uint32_t>(ins.literal));
            }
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
    if (words)
    {
        return word_condition(bytes, condition, registers.values.begin(), sizeof(double));
    }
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
    const size_t unordered = conditional(bytes, 0x8a); /* jp unordered */
    const unsigned char number_conditions[] = {0x85, 0x84, 0x82, 0x86, 0x87, 0x83, 0x84, 0x85};
    const PredicateJumps jumps = {
        conditional(bytes, number_conditions[condition.predicate]),
        unordered
    };
    return jumps;
}
}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool emit_number_loop(const RegisterLoop &loop, FVM_JitCode &child, size_t &words, size_t available_bytes)
{
    MixedRegisters registers;
    assign_mixed(loop, registers, words);
    Bytes bytes;
    const bool selective = loop.once && !loop.indexed && !loop.unary && !loop.binary && loop.texts.empty();
    const WordSaves saved(registers.values, registers.word.begin(), selective);
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    append(bytes, entry);
    saved.emit(bytes, false);
    if (!loop.texts.empty())
    {
        const unsigned char frame[] = {0x49, 0x89, 0xd7}; /* mov r15,rdx */
        append(bytes, frame);
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const Location home = registers.homes[i];
        /* EN: Re-entry also reloads the locals defined by earlier passages.
         * RU: При повторном входе загрузить также локальные из прежних проходов. */
        if (home.reg != NoMachineRegister &&
            (loop.sliced || (!loop.returns && loop.write_predicates.empty()) || loop.homes[i].read_before_write))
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
    InlineFlow inlined(bytes, loop.inline_labels);
    const size_t start = bytes.size();
    IndexExits exits(loop.index_exits);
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
            const RegisterInstruction &op = loop.instructions[cursor];
            if (op.opcode == RegisterInlineBranch)
            {
                const RegisterInlineEdge &edge = loop.inline_edges[op.home];
                inlined.branch(edge, compare(bytes, edge.condition, registers));
            }
            else if (!inlined.emit(op))
            {
                instruction(bytes, op, registers, loop, exits.branches);
                flow.record_write(op);
                exits.record(cursor);
            }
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
    inlined.finish();
    const size_t writeback = branching ? flow.finish() : bytes.size();
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const Location home = registers.homes[i];
        if (loop.homes[i].written && loop.homes[i].source != InlineSource && home.reg != NoMachineRegister &&
            (!loop.returns || loop.sliced || i + 1 == loop.return_cell))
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
    const unsigned char exit[] = {0x48, 0x89, 0xf0}; /* mov rax,rsi */
    append(bytes, exit);
    saved.emit(bytes, true);
    bytes.push_back(FVM_JIT_RET);
    exits.finish(bytes, writeback);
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
