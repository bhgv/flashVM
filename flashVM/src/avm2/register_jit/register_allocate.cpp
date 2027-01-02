/* Copyright (c) 2027 bhgv
 * EN: Compute virtual value lifetimes and assign locations in a supplied register bank.
 * RU: Считать время жизни виртуальных значений и назначать места в заданном наборе регистров.
 */

#include "register_allocate.hpp"
#ifdef FVM_EXPERIMENTAL_AVM2_REGISTER_LOOPS
#include <algorithm>

namespace fvm_avm2
{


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
                        const RegisterLocation *homes, const unsigned char *lanes, RegisterLocation &location)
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
    if (write.opcode != RegisterWrite || write.left != op.output || homes[write.home].reg == NoAssignedRegister)
    {
        return false;
    }
    const RegisterHome &home = loop.homes[write.home];
    const bool promoted = loop.sliced && home.source == FieldSource;
    if (lanes && ((!register_local_home(home.source) && !promoted) || home.word != (lanes[op.output] != 0)))
    {
        return false;
    }
    location = homes[write.home];
    return true;
}


/* EN/RU: See register_x64.hpp. / См. register_x64.hpp. */
void allocate_register_values(const RegisterLoop &loop, const unsigned int *temporaries, size_t count,
              const RegisterLocation *homes, fvm_detail::vector<RegisterLocation> &values, size_t &words, const unsigned char *lanes,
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
            homes[ins.home].reg != NoAssignedRegister && last[ins.output].instruction <= next_write[ins.home] &&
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
        RegisterLocation &location = values[output];
        if (loop.instructions[i].opcode == RegisterRead && location.slot)
        {
            continue;
        }
        if (direct_result && result_home(loop, i, last[output], homes, lanes, location))
        {
            continue;
        }
        location.reg = NoAssignedRegister;
        for (size_t j = 0; j < count; ++j)
        {
            if (owner[j] == NoRegisterValue || last[owner[j]].instruction <= i)
            {
                location.reg = temporaries[j];
                owner[j] = output;
                break;
            }
        }
        if (location.reg == NoAssignedRegister)
        {
            location.slot = words++;
        }
    }
}



}
#endif
