/* Copyright (c) 2026 bhgv
 * EN: Allocate AVM2 word values to AMD64 registers and emit a callback-free loop.
 * RU: Разместить слова AVM2 в регистрах AMD64 и выпустить цикл без обратных вызовов.
 */
#include "register_x64.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS

namespace fvm_avm2
{
namespace
{
using namespace register_x64;

/* EN: AMD64 register encodings for System V arguments, scratch, homes and temporaries.
 * RU: Коды регистров AMD64 для аргументов System V, рабочих регистров и слотов. */
enum MachineRegister
{
    Accumulator = 0, RightWord = 1, SavedTemporary = 3,
    FirstHome = 8, LastHome = 11, FirstSaved = 12, LastSaved = 15
};

const unsigned int Temporaries[] = {SavedTemporary, FirstSaved, FirstSaved + 1, LastSaved - 1, LastSaved};
const size_t HomeCount = LastHome - FirstHome + 1;

/* EN: Transfer one word using the integer tier's compact cells.
 * RU: Перенести одно слово в компактных ячейках целочисленного пути. */
void move(Bytes &bytes, Location target, Location source)
{
    move_word(bytes, target, source, sizeof(int32_t));
}

/* EN: Locate one loop-carried local. Low ordinals have dedicated physical registers.
 * RU: Найти переносимое локальное значение. Первые слоты имеют выделенные регистры. */
Location home(size_t index)
{
    const Location location = {index < HomeCount ? FirstHome + static_cast<unsigned int>(index) : NoMachineRegister,
                               index + 1};
    return location;
}

/* EN: Select the AMD64 arithmetic encoding and copy the result to its assigned location.
 * RU: Выбрать код арифметики AMD64 и поместить результат в назначенную позицию. */
void instruction(Bytes &bytes, const RegisterInstruction &ins, const fvm_detail::vector<Location> &values)
{
    const Location accumulator = {Accumulator, 0}, right = {RightWord, 0};
    switch (ins.opcode)
    {
    case RegisterLiteral:
        if (ins.output == NoRegisterValue)
        {
            return;
        }
        bytes.push_back(0xb8); /* mov eax,imm32 */
        word(bytes, static_cast<uint32_t>(static_cast<int32_t>(ins.literal)));
        move(bytes, values[ins.output], accumulator);
        return;
    case RegisterSignedWord:
        move(bytes, accumulator, values[ins.left]);
        move(bytes, values[ins.output], accumulator);
        return;
    case RegisterNot: case RegisterNegateWord:
    {
        move(bytes, accumulator, values[ins.left]);
        word_unary(bytes, ins.opcode);
        move(bytes, values[ins.output], accumulator);
        return;
    }
    case RegisterRead:
        move(bytes, accumulator, home(ins.home));
        move(bytes, values[ins.output], accumulator);
        return;
    case RegisterWrite:
        move(bytes, accumulator, values[ins.left]);
        move(bytes, home(ins.home), accumulator);
        return;
    default:
        break;
    }
    move(bytes, accumulator, values[ins.left]);
    if (ins.right == NoRegisterValue)
    {
        if (word_literal(bytes, ins.opcode, static_cast<uint32_t>(ins.literal)))
        {
            move(bytes, values[ins.output], accumulator);
        }
        return;
    }
    move(bytes, right, values[ins.right]);
    if (shift_word(bytes, ins.opcode))
    {
        move(bytes, values[ins.output], accumulator);
        return;
    }
    switch (ins.opcode)
    {
    case RegisterAdd: bytes.push_back(0x01); break;      /* add eax,ecx */
    case RegisterSubtract: bytes.push_back(0x29); break; /* sub eax,ecx */
    case RegisterMultiply:
        bytes.push_back(0x0f);
        bytes.push_back(0xaf); /* imul eax,ecx */
        bytes.push_back(0xc1);
        move(bytes, values[ins.output], accumulator);
        return;
    case RegisterAnd: bytes.push_back(0x21); break;
    case RegisterOr: bytes.push_back(0x09); break;
    case RegisterXor: bytes.push_back(0x31); break;
    default: return;
    }
    bytes.push_back(0xc8);
    move(bytes, values[ins.output], accumulator);
}

/* EN: Emit an integer condition without binding its destinations.
 * RU: Выпустить целочисленное условие без привязки адресов перехода. */
PredicateJumps compare(Bytes &bytes, const RegisterCondition &condition, const fvm_detail::vector<Location> &values)
{
    if (condition.left == NoRegisterValue)
    {
        const PredicateJumps absent = {NoRegisterValue, NoRegisterValue};
        return absent;
    }
    const Location accumulator = {Accumulator, 0}, right = {RightWord, 0};
    move(bytes, accumulator, values[condition.left]);
    if (condition.right == NoRegisterValue)
    {
        bytes.push_back(0x85); /* test eax,eax */
        bytes.push_back(0xc0);
    }
    else
    {
        move(bytes, right, values[condition.right]);
        bytes.push_back(0x39); /* cmp eax,ecx */
        bytes.push_back(0xc8);
    }
    const unsigned char conditions[] = {0x85, 0x84, 0x8c, 0x8e, 0x8f, 0x8d, 0x84, 0x85};
    const PredicateJumps jumps = {conditional(bytes, conditions[condition.predicate]), NoRegisterValue};
    return jumps;
}

}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool emit_register_loop(const RegisterLoop &loop, FVM_JitCode &child, size_t &words, size_t available_bytes)
{
    fvm_detail::vector<Location> values(loop.values);
    words = loop.homes.size() + 1;
    allocate(loop, Temporaries, sizeof(Temporaries) / sizeof(*Temporaries), values, words);
    Bytes bytes;
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3,
        0x53, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57}; /* push rbx,r12,r13,r14,r15 */
    append(bytes, entry);
    const size_t homes = loop.homes.size() < HomeCount ? loop.homes.size() : HomeCount;
    for (size_t i = 0; i < homes; ++i)
    {
        const Location memory = {NoMachineRegister, i + 1};
        move(bytes, home(i), memory);
    }
    Flow flow(bytes, loop, words, sizeof(int32_t));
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
            instruction(bytes, loop.instructions[cursor], values);
            if (bytes.size() > available_bytes)
            {
                return false;
            }
        }
        if (branching)
        {
            flow.edge(i, compare(bytes, loop.blocks[i].condition, values));
        }
        else if (loop.once)
        {
            complete_region(bytes);
        }
        else
        {
            debit_iteration(bytes);
            linear_back_edge(bytes, loop.condition, compare(bytes, loop.condition, values), start);
        }
    }
    if (branching)
    {
        flow.finish();
    }
    for (size_t i = 0; i < homes; ++i)
    {
        if (loop.homes[i].written)
        {
            const Location memory = {NoMachineRegister, i + 1};
            move(bytes, memory, home(i));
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
