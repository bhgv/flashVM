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
    Accumulator = 0, ForwardTemporary = 2, SavedTemporary = 3,
    FirstHome = 8, LastHome = 11, FirstSaved = 12, LastSaved = 15
};

const unsigned int Temporaries[] = {SavedTemporary, FirstSaved, FirstSaved + 1, LastSaved - 1, LastSaved};
const unsigned int ForwardTemporaries[] = {ForwardTemporary, SavedTemporary, FirstSaved, FirstSaved + 1, LastSaved - 1, LastSaved};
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
    switch (ins.opcode)
    {
    case RegisterLiteral:
    {
        if (ins.output == NoRegisterValue)
        {
            return;
        }
        const Location output = values[ins.output];
        const Location target = {output.reg == NoMachineRegister ? Accumulator : output.reg, 0};
        rex(bytes, 0, target.reg);
        bytes.push_back(static_cast<unsigned char>(0xb8 + (target.reg & 7))); /* mov reg,imm32 */
        word(bytes, static_cast<uint32_t>(static_cast<int32_t>(ins.literal)));
        move(bytes, output, target);
        return;
    }
    case RegisterSignedWord:
        move(bytes, values[ins.output], values[ins.left]);
        return;
    case RegisterRead:
        move(bytes, values[ins.output], home(ins.home));
        return;
    case RegisterWrite:
        move(bytes, home(ins.home), values[ins.left]);
        return;
    default:
        word_operation(bytes, ins, values.begin(), sizeof(int32_t));
    }
}

/* EN: Emit an integer condition without binding its destinations.
 * RU: Выпустить целочисленное условие без привязки адресов перехода. */
PredicateJumps compare(Bytes &bytes, const RegisterCondition &condition, const fvm_detail::vector<Location> &values)
{
    return word_condition(bytes, condition, values.begin(), sizeof(int32_t));
}

}

/* EN/RU: See register_loop.hpp. / См. register_loop.hpp. */
bool emit_register_loop(const RegisterLoop &loop, FVM_JitCode &child, size_t &words, size_t available_bytes)
{
    fvm_detail::vector<Location> values(loop.values);
    fvm_detail::vector<Location> locations(loop.homes.size());
    words = loop.homes.size() + 1;
    for (size_t i = 0; i < locations.size(); ++i)
    {
        locations[i] = home(i);
    }
    /* EN: A forward word passage has no helper or back-edge budget code that
     * reserves edx. Prefer it so small passages can avoid callee-saved registers.
     * RU: Прямой целочисленный проход не использует edx для вызова или проверки
     * бюджета на обратном переходе. Использовать его первым в коротких участках. */
    const unsigned int *temporaries = loop.once ? ForwardTemporaries : Temporaries;
    const size_t count = loop.once ? sizeof(ForwardTemporaries) / sizeof(*ForwardTemporaries) :
        sizeof(Temporaries) / sizeof(*Temporaries);
    allocate_register_values(loop, temporaries, count, locations.begin(), values, words);
    Bytes bytes;
    const WordSaves saved(values, 0, loop.once);
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    append(bytes, entry);
    saved.emit(bytes, false);
    const size_t homes = loop.homes.size() < HomeCount ? loop.homes.size() : HomeCount;
    for (size_t i = 0; i < homes; ++i)
    {
        if (loop.sliced || !loop.returns || loop.homes[i].read_before_write)
        {
            const Location memory = {NoMachineRegister, i + 1};
            move(bytes, home(i), memory);
        }
    }
    Flow flow(bytes, loop, words, sizeof(int32_t));
    if (!loop.blocks.empty() && !loop.once)
    {
        const size_t boundary = 32; /* AMD64 instruction fetch alignment for repeated branches. */
        while (bytes.size() % boundary)
        {
            bytes.push_back(0x90); /* nop: reached only on entry from the prologue. */
        }
    }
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
        if (loop.homes[i].written && (!loop.returns || loop.sliced || i + 1 == loop.return_cell))
        {
            const Location memory = {NoMachineRegister, i + 1};
            move(bytes, memory, home(i));
        }
    }
    const unsigned char exit[] = {0x48, 0x89, 0xf0}; /* mov rax,rsi */
    append(bytes, exit);
    saved.emit(bytes, true);
    bytes.push_back(FVM_JIT_RET);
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
