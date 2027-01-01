/* Copyright (c) 2026 bhgv
 * EN: Track definite register definitions across a bounded forward graph.
 * RU: Отслеживать обязательные определения регистров в ограниченном прямом графе.
 */

const size_t DefinitionWordBits = sizeof(size_t) * CHAR_BIT; /* Bits in a definition mask word. */


/* EN: Join one predecessor's definite definitions into the target mask.
 * The first predecessor copies its mask. Others keep the intersection.
 * RU: Перенести обязательные определения предшественника в маску цели.
 * Первый предшественник копирует маску, остальные оставляют пересечение. */
void join_register_definitions(size_t target, const size_t *defined, size_t width,
                               fvm_detail::vector<size_t> &incoming, fvm_detail::vector<unsigned char> &seen)
{
    size_t *const merge = incoming.begin() + target * width;
    if (!seen[target])
    {
        std::copy(defined, defined + width, merge);
        seen[target] = 1;
        return;
    }
    for (size_t i = 0; i < width; ++i)
    {
        merge[i] &= defined[i];
    }
}


/* EN: Track a unique writing block, using one-based ordinals. Keep a
 * separate guard if another block can also write the same local.
 * RU: Запомнить единственный пишущий блок, считая с единицы. Если
 * локальную меняют разные блоки, оставить ей собственный флаг. */
void record_register_writer(size_t &writer, size_t block)
{
    writer = !writer || writer == block + 1 ? block + 1 : NoRegisterValue;
}


/* EN: Locals defined exclusively by the same block can share one flag.
 * Other homes receive independent flags in the transfer buffer.
 * RU: Локальные, определённые только в одном общем блоке, делят один
 * флаг. Для остальных выделить независимые флаги в буфере переноса. */
void guard_register_local(RegisterLoop &loop, size_t home, size_t writer,
                          fvm_detail::vector<unsigned int> &block_flags)
{
    loop.homes[home].source = TrueLocalSource;
    if (!writer || writer == NoRegisterValue)
    {
        append_register_write_flag(loop, home);
        return;
    }
    unsigned int &flag = block_flags[writer - 1];
    if (!flag)
    {
        append_register_write_flag(loop, home);
        flag = loop.write_predicates[home];
    }
    else
    {
        loop.write_predicates[home] = flag;
    }
}


/* EN: Check definitions across forward predecessors. An entry through a
 * counted top test supplies the same initial definitions to the body.
 * The proved repetition only adds definitions. Guard each output
 * absent on any path to the exit. Locals written only by the same block
 * share an execution flag. Boolean cells encode skipped, false and true.
 * RU: Проверить определения на прямых рёбрах. Вход через верхнюю проверку
 * счётного цикла передаёт телу те же начальные определения. Повтор может
 * только добавлять определения. Отметить условные выходы. Локальные с записями
 * только в одном общем блоке делят флаг. Ячейка Boolean сама кодирует
 * пропуск, ложь и истину. */
bool classify_nested_arms(RegisterLoop &loop, const fvm_detail::vector<unsigned char> &top_entries)
{
    const size_t homes = loop.homes.size();
    if (!homes)
    {
        return loop.returns;
    }
    const size_t count = loop.blocks.size();
    const size_t width = (homes + DefinitionWordBits - 1) / DefinitionWordBits;
    fvm_detail::vector<size_t> incoming((count + 1) * width);
    fvm_detail::vector<unsigned char> seen(count + 1);
    fvm_detail::vector<size_t> writers(loop.returns ? 0 : homes); /* Zero, one-based writing block, or NoRegisterValue. */
    seen[0] = 1;
    for (size_t i = 0; i < count; ++i)
    {
        if (!seen[i])
        {
            continue;
        }
        size_t *const defined = incoming.begin() + i * width;
        const RegisterBlock &block = loop.blocks[i];
        const size_t first = i ? loop.blocks[i - 1].end : 0;
        for (size_t pc = first; pc < block.end; ++pc)
        {
            const RegisterInstruction &ins = loop.instructions[pc];
            if ((ins.opcode == RegisterRead || ins.opcode == RegisterWrite) &&
                loop.homes[ins.home].source == LocalSource)
            {
                const size_t word = ins.home / DefinitionWordBits;
                const size_t bit = static_cast<size_t>(1) << (ins.home % DefinitionWordBits);
                if (ins.opcode == RegisterWrite)
                {
                    defined[word] |= bit;
                    if (!writers.empty())
                    {
                        record_register_writer(writers[ins.home], i);
                    }
                }
                else if (!(defined[word] & bit))
                {
                    loop.homes[ins.home].read_before_write = true;
                }
            }
        }
        if (block.condition.left != NoRegisterValue || (!top_entries.empty() && top_entries[i]))
        {
            join_register_definitions(block.next, defined, width, incoming, seen);
        }
        if (block.taken > i)
        {
            join_register_definitions(block.taken, defined, width, incoming, seen);
        }
    }
    if (loop.returns || !seen[count])
    {
        return seen[count] != 0;
    }
    const size_t *const defined = incoming.begin() + count * width;
    fvm_detail::vector<unsigned int> block_flags(count);
    loop.write_predicates.resize(homes);
    for (size_t i = 0; i < homes; ++i)
    {
        RegisterHome &home = loop.homes[i];
        const size_t bit = static_cast<size_t>(1) << (i % DefinitionWordBits);
        if (home.source != LocalSource || !home.written || (defined[i / DefinitionWordBits] & bit))
        {
            continue;
        }
        guard_register_local(loop, i, writers[i], block_flags);
    }
    loop.write_predicates.resize(loop.homes.size());
    return true;
}
