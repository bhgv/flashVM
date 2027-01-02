/* Copyright (c) 2027 bhgv
 * EN: Assign the mixed AMD64 register homes and independent value lanes.
 * RU: Назначать слоты AMD64 для смешанных участков и отдельных путей значений.
 */


/* EN: Prefer each repeated limit to locals used once before a counted loop.
 * RU: Разместить сравниваемые на каждом повторе границы раньше разовых входов цикла. */
static size_t counted_limit_homes(const RegisterLoop &loop, MixedRegisters &registers)
{
    const size_t capacity = sizeof(WordHomes) / sizeof(*WordHomes);
    size_t words = 0;
    for (size_t r = 0; r < loop.count_ranges.size() && words < capacity; ++r)
    {
        const size_t slot = loop.count_ranges[r].limit.local;
        if (slot == NoRegisterValue)
        {
            continue;
        }
        for (size_t i = 0; i < loop.homes.size(); ++i)
        {
            const RegisterHome &home = loop.homes[i];
            if (home.source == LocalSource && home.slot == slot && home.word)
            {
                Location &location = registers.homes[i];
                if (location.reg == NoMachineRegister)
                {
                    location.reg = WordHomes[words++];
                }
                break;
            }
        }
    }
    return words;
}


/* EN: Assign local homes and allocate independent GPR and XMM intervals.
 * RU: Назначить локальные места и независимо разместить интервалы GPR и XMM. */
void assign_mixed(const RegisterLoop &loop, MixedRegisters &registers, size_t &words)
{
    registers.homes.resize(loop.homes.size());
    registers.values.resize(loop.values);
    registers.word.resize(loop.values);
    registers.bounded.resize(loop.values);
    bool calls = loop.unary || loop.binary;
    for (size_t i = 0; !calls && i < loop.homes.size(); ++i)
    {
        calls = loop.homes[i].source == MovingKeySource || loop.homes[i].source == StoreKeySource;
    }
    for (size_t i = 0; i < loop.homes.size(); ++i)
    {
        const Location memory = {NoMachineRegister, i + 1};
        registers.homes[i] = memory;
    }
    size_t number_home = 0;
    const bool counted = loop.returns && !calls && !loop.count_ranges.empty();
    const size_t word_capacity = sizeof(WordHomes) / sizeof(*WordHomes);
    size_t word_home = counted ? counted_limit_homes(loop, registers) : 0;
    /* EN: Assign changing numeric fields before the compiler's short-lived
     * scratch locals. Possible aliases remain direct storage accesses.
     * RU: Назначить регистры меняющимся полям до временных локальных
     * компилятора. При возможном совпадении слотов обращаться прямо к ним. */
    for (size_t i = 0; loop.sliced && !calls && i < loop.fields.size(); ++i)
    {
        const size_t index = loop.fields[i].home;
        const RegisterHome &home = loop.homes[index];
        if (home.source != FieldSource || !home.written)
        {
            continue;
        }
        if (home.word && word_home < word_capacity)
        {
            registers.homes[index].reg = WordHomes[word_home++];
        }
        else if (!home.word && number_home < HomeCount)
        {
            registers.homes[index].reg = FirstHome + static_cast<unsigned int>(number_home++);
        }
    }
    for (size_t i = 0; !calls && i < loop.homes.size(); ++i)
    {
        Location &location = registers.homes[i];
        const RegisterHome &home = loop.homes[i];
        if (location.reg != NoMachineRegister || home.source == DenseKeySource || home.source == DenseSizeSource ||
            home.source == DirectFieldSource || home.source == BooleanSource)
        {
            continue;
        }
        if (home.word && word_home < word_capacity && (!counted || home.written))
        {
            location.reg = WordHomes[word_home++];
        }
        else if (!home.word && number_home < HomeCount)
        {
            location.reg = FirstHome + static_cast<unsigned int>(number_home++);
        }
    }
    /* EN: A one-time input must not displace a written loop value. Fill any
     * remaining word registers after allocating limits and changing locals.
     * RU: Разовый вход не должен вытеснять изменяемый слот цикла. Назначить
     * оставшиеся целочисленные регистры после границ и изменяемых локальных. */
    for (size_t i = 0; counted && i < loop.homes.size() && word_home < word_capacity; ++i)
    {
        const RegisterHome &home = loop.homes[i];
        Location &location = registers.homes[i];
        if (home.source == LocalSource && home.word && !home.written && location.reg == NoMachineRegister)
        {
            location.reg = WordHomes[word_home++];
        }
    }
    for (size_t i = 0; i < loop.instructions.size(); ++i)
    {
        const RegisterInstruction &ins = loop.instructions[i];
        if (ins.output != NoRegisterValue)
        {
            registers.word[ins.output] = register_word_result(ins) ||
                (ins.opcode == RegisterRead && loop.homes[ins.home].word);
            /* EN: A sum or difference of Int32 values needs at most 33
             * signed bits. Preserve its Number value for every other user.
             * RU: Сумма или разность Int32 помещается в 33 знаковых бита.
             * Для остальных потребителей сохранить исходный Number. */
            registers.bounded[ins.output] = (ins.opcode == RegisterNumberAdd ||
                ins.opcode == RegisterNumberSubtract) && registers.word[ins.left] && registers.word[ins.right];
        }
    }
    words = loop.homes.size() + 1;
    allocate_register_values(loop, Temporaries, calls ? 0 : sizeof(Temporaries) / sizeof(*Temporaries), registers.homes.begin(), registers.values,
             words, registers.word.begin(), 0);
    const size_t words_available = sizeof(WordTemporaries) / sizeof(*WordTemporaries) - !loop.texts.empty();
    allocate_register_values(loop, WordTemporaries, words_available, registers.homes.begin(), registers.values,
             words, registers.word.begin(), 1);
}
