/* Copyright (c) 2027 bhgv
 * EN: Keep exact integer copies in the word lane and forward local values inside one block.
 * RU: Сохранять точные целые копии в словах и передавать локальные значения внутри блока.
 */


/* EN: One local-to-local copy in the dependency list of its source.
 * RU: Копирование локальной переменной в списке зависимостей её источника. */
struct RegisterCopyEdge
{
    size_t target; /* Destination home for the copied value. */
    size_t next;   /* Previous edge from this source, or NoRegisterValue. */
};


/* EN: Start with all eligible local homes. Remove every destination reached
 * from a possible non-word definition, including through cyclic copies. An
 * incoming int still passes the exact word guard at native entry.
 * RU: Начать со всех подходящих локальных слотов. Исключить все цели,
 * достижимые от возможных нецелых определений, включая циклические копии.
 * Входной int по-прежнему проходит проверку точности при входе. */
void propagate_sliced_words(RegisterLowering &state)
{
    RegisterLoop &loop = state.loop;
    const size_t count = loop.homes.size();
    fvm_detail::vector<size_t> first(count), from(loop.values);
    std::fill(first.begin(), first.end(), NoRegisterValue);
    fvm_detail::vector<RegisterCopyEdge> copies;
    for (size_t i = 0; i < count; ++i)
    {
        RegisterHome &home = loop.homes[i];
        if (!register_local_home(home.source) || home.slot == NoRegisterValue)
        {
            continue;
        }
        const bool input = home.slot && home.slot <= state.method.parameter_count &&
            state.movie.parameters[state.method.parameters + home.slot - 1].type == IntType;
        home.word = home.word || input || (home.written && !home.read_before_write);
    }
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        const RegisterInstruction &op = loop.instructions[i];
        if (op.output != NoRegisterValue)
        {
            /* EN: Zero means a non-word producer. Exact word results need no edge.
             * RU: Ноль означает нецелый источник. Точному слову ребро не нужно. */
            from[op.output] = op.opcode == RegisterRead ? op.home + 1 :
                register_word_result(op) ? NoRegisterValue : 0;
        }
        if (op.opcode != RegisterWrite || !loop.homes[op.home].word)
        {
            continue;
        }
        const size_t origin = from[op.left];
        if (!origin)
        {
            loop.homes[op.home].word = false;
        }
        else if (origin != NoRegisterValue)
        {
            size_t &head = first[origin - 1];
            const RegisterCopyEdge edge = {op.home, head};
            head = copies.size();
            copies.push_back(edge);
        }
    }
    fvm_detail::vector<size_t> pending;
    for (size_t i = 0; i < count; ++i)
    {
        if (!loop.homes[i].word && first[i] != NoRegisterValue)
        {
            pending.push_back(i);
        }
    }
    while (!pending.empty())
    {
        const size_t home = pending.back();
        pending.pop_back();
        for (size_t edge = first[home]; edge != NoRegisterValue; edge = copies[edge].next)
        {
            const size_t target = copies[edge].target;
            if (loop.homes[target].word)
            {
                loop.homes[target].word = false;
                pending.push_back(target);
            }
        }
    }
}


/* EN: Reuse the defining virtual value of a local within one straight
 * block. Keep writes for checkpoints. Renumber instruction positions in
 * exit descriptors as reads disappear. Inlined branches have their own
 * joins, so leave those graphs unchanged.
 * RU: Повторно использовать определение локальной внутри прямого блока.
 * Сохранить записи для контрольных точек. При удалении чтений обновить
 * номера команд в описаниях выходов. Встроенные ветвления имеют свои
 * слияния, поэтому такие графы оставить без изменений. */
void forward_sliced_locals(RegisterLoop &loop)
{
    if (loop.inline_labels)
    {
        return;
    }
    fvm_detail::vector<size_t> value(loop.homes.size()), written(loop.homes.size()), alias(loop.values);
    size_t in = 0;
    size_t out = 0;
    size_t exit = 0;
    for (size_t i = 0; i < loop.blocks.size(); ++i)
    {
        RegisterBlock &block = loop.blocks[i];
        for (; in < block.end; ++in)
        {
            RegisterInstruction op = loop.instructions[in];
            if (op.opcode == RegisterRead && written[op.home] == i + 1)
            {
                alias[op.output] = value[op.home];
                continue;
            }
            if (op.output != NoRegisterValue)
            {
                alias[op.output] = op.output;
            }
            if (op.left != NoRegisterValue)
            {
                op.left = alias[op.left];
            }
            if (op.right != NoRegisterValue)
            {
                op.right = alias[op.right];
            }
            if (op.opcode == RegisterWrite && register_local_home(loop.homes[op.home].source))
            {
                value[op.home] = op.left;
                written[op.home] = i + 1;
            }
            if (exit < loop.index_exits.size() && loop.index_exits[exit].instruction == in)
            {
                loop.index_exits[exit++].instruction = out;
            }
            loop.instructions[out++] = op;
        }
        block.end = out;
        RegisterCondition &test = block.condition;
        if (test.left != NoRegisterValue)
        {
            test.left = alias[test.left];
        }
        if (test.right != NoRegisterValue)
        {
            test.right = alias[test.right];
        }
    }
    loop.instructions.resize(out);
}
