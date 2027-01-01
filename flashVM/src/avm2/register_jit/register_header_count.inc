/* Copyright (c) 2027 bhgv
 * EN: Prove induction in a top-tested compiler loop using the scalar register graph.
 * RU: Доказывать счётчик цикла компилятора с верхней проверкой по скалярному графу.
 */


/* EN: An exact literal, a block-entry home with an offset of zero or one, or an unknown value.
 * RU: Точный литерал, входной слот блока со смещением ноль или один либо неизвестное значение. */
struct CountValue
{
    size_t home;      /* Source home, or NoRegisterValue for a literal. */
    int32_t offset;   /* Literal value or signed displacement from home. */
    bool known;       /* The proof recognized every operation determining this value. */
};


/* EN: Trace a stack-neutral register block through scalar assignments, exact
 * literals, and a unit add whose inputs will be guarded before native entry.
 * Read the resulting local expressions in homes, or branch operands in values.
 * RU: Проследить нейтральный по стеку блок через присваивания, точные литералы
 * и прибавление единицы с проверяемыми входами. Результаты слотов лежат в homes,
 * операнды перехода в values. */
bool trace_count_block(RegisterLowering &state, size_t index, fvm_detail::vector<CountValue> &homes,
                       fvm_detail::vector<CountValue> &values)
{
    const RegisterLoop &loop = state.loop;
    const size_t first = index ? loop.blocks[index - 1].end : 0;
    const size_t end = loop.blocks[index].end;
    const size_t cost = homes.size() + values.size() + end - first;
    if (cost > state.scan_left)
    {
        return false;
    }
    state.scan_left -= cost;
    const CountValue unknown = CountValue();
    std::fill(values.begin(), values.end(), unknown);
    for (size_t i = 0; i < homes.size(); ++i)
    {
        const CountValue input = {i, 0, true};
        homes[i] = input;
    }
    for (size_t i = first; i < end; ++i)
    {
        const RegisterInstruction &ins = loop.instructions[i];
        if (ins.opcode == RegisterWrite)
        {
            homes[ins.home] = values[ins.left];
        }
        else if (ins.opcode == RegisterRead)
        {
            values[ins.output] = homes[ins.home];
        }
        else if (ins.opcode == RegisterLiteral && register_word_result(ins))
        {
            const CountValue literal = {NoRegisterValue, static_cast<int32_t>(ins.literal), true};
            values[ins.output] = literal;
        }
        else if (ins.opcode == RegisterSignedWord)
        {
            values[ins.output] = values[ins.left];
        }
        else if ((ins.opcode == RegisterNumberAdd || ins.opcode == RegisterAdd) && ins.right != NoRegisterValue)
        {
            const CountValue &left = values[ins.left];
            const CountValue &right = values[ins.right];
            if (left.known && left.home != NoRegisterValue && left.offset == 0 &&
                right.known && right.home == NoRegisterValue && right.offset == 1)
            {
                const CountValue advanced = {left.home, 1, true};
                values[ins.output] = advanced;
            }
        }
    }
    return true;
}


/* EN: Resolve an exact expression in the preheader to a constant or an
 * invariant original local guarded before the method executes.
 * RU: Разрешить точное выражение предзаголовка в константу либо исходный
 * неизменяемый слот, проверяемый до исполнения метода. */
bool header_count_input(const RegisterLoop &loop, const CountValue &value, RegisterCountInput &out)
{
    if (!value.known)
    {
        return false;
    }
    if (value.home == NoRegisterValue)
    {
        out.literal = value.offset;
        return true;
    }
    const RegisterHome &home = loop.homes[value.home];
    if (home.source != LocalSource || home.slot == NoRegisterValue || home.written || value.offset)
    {
        return false;
    }
    out.local = home.slot;
    return true;
}


/* EN: Verify a single entry through the preheader and a single repeating
 * edge from the latch. Body edges may move forward to the latch or exit
 * the cycle. The failed header test bypasses the body.
 * RU: Проверить единственный вход через предзаголовок и одно обратное
 * ребро из последнего блока. Рёбра тела идут вперёд либо покидают цикл.
 * Ложная проверка в заголовке обходит тело. */
bool header_count_edges(const RegisterLoop &loop, const RegisterCountedCycle &cycle)
{
    const size_t head = cycle.header, tail = cycle.latch;
    const fvm_detail::vector<RegisterBlock> &blocks = loop.blocks;
    if (tail < head + 2 || !blocks[head].work || !blocks[head + 1].work ||
        blocks[head].next != head + 1 || blocks[head + 1].condition.left != NoRegisterValue ||
        blocks[head].taken != head + 2 || blocks[head + 1].taken <= tail ||
        blocks[head + 1].end != blocks[head].end ||
        blocks[head - 1].condition.left != NoRegisterValue || blocks[head - 1].taken != head ||
        !blocks[tail].work || blocks[tail].condition.left != NoRegisterValue || blocks[tail].taken != head)
    {
        return false;
    }
    for (size_t i = 0; i < blocks.size(); ++i)
    {
        const RegisterBlock &block = blocks[i];
        const bool conditional = block.condition.left != NoRegisterValue;
        if (i > head + 1 && i < tail)
        {
            if (block.taken <= i || (conditional && block.next <= i))
            {
                return false;
            }
        }
        else if ((i + 1 < head || i > tail) && ((block.taken >= head && block.taken <= tail) ||
                 (conditional && block.next >= head && block.next <= tail)))
        {
            return false;
        }
    }
    return true;
}


/* EN: Make sure the body can neither change the limit nor assign the counter
 * outside its one proved update in the latch. A terminal return has no back edge.
 * RU: Убедиться, что тело сохраняет границу и пишет счётчик только при
 * доказанном шаге в последнем блоке. Возврат не создаёт обратного ребра. */
bool header_count_writes(const RegisterLoop &loop, const RegisterCountedCycle &cycle, size_t counter, size_t limit)
{
    const size_t begin = loop.blocks[cycle.header - 1].end;
    const size_t latch = loop.blocks[cycle.latch - 1].end;
    const size_t end = loop.blocks[cycle.latch].end;
    size_t writes = 0;
    for (size_t i = begin; i < end; ++i)
    {
        const RegisterInstruction &ins = loop.instructions[i];
        if (ins.opcode == RegisterWrite && ins.home == limit)
        {
            return false;
        }
        if (ins.opcode == RegisterWrite && ins.home == counter)
        {
            if (writes || i < latch)
            {
                return false;
            }
            ++writes;
        }
    }
    return writes != 0;
}


/* EN: Prove a unit ascending count using the lowered comparison, initialization
 * and update. The caller has bounded the code size; each traced block is charged
 * to state.scan_left. No guest state is evaluated during compilation.
 * RU: Доказать возрастающий счётчик с единичным шагом по переведённой проверке,
 * инициализации и обновлению. Длина кода ограничена, каждый просмотр блока
 * расходует state.scan_left. Во время компиляции гостевые значения не вычисляются. */
bool prove_header_count(RegisterLowering &state, RegisterCountedCycle &cycle)
{
    RegisterLoop &loop = state.loop;
    const RegisterCondition &test = loop.blocks[cycle.header].condition;
    const size_t scan = loop.instructions.size() + loop.blocks.size();
    if (scan > state.scan_left || !loop.calls.empty() || !loop.fields.empty() || !loop.borrows.empty() ||
        test.left == NoRegisterValue || test.right == NoRegisterValue || test.unordered ||
        (test.predicate != RegisterLess && test.predicate != RegisterLessEqual) || !header_count_edges(loop, cycle))
    {
        return false;
    }
    state.scan_left -= scan;
    fvm_detail::vector<CountValue> homes(loop.homes.size()), values(loop.values);
    if (!trace_count_block(state, cycle.header, homes, values))
    {
        return false;
    }
    const CountValue counter = values[test.left], limit = values[test.right];
    if (!counter.known || counter.home == NoRegisterValue || counter.offset || !limit.known ||
        !header_count_writes(loop, cycle, counter.home, limit.home) ||
        !trace_count_block(state, cycle.latch, homes, values))
    {
        return false;
    }
    const CountValue update = homes[counter.home];
    if (!update.known || update.home != counter.home || update.offset != 1 ||
        !trace_count_block(state, cycle.header - 1, homes, values))
    {
        return false;
    }
    RegisterCountRange &range = cycle.range;
    range.top_tested = true;
    range.test = test.predicate == RegisterLess ? CountBelow : CountThrough;
    const CountValue bound = limit.home == NoRegisterValue ? limit : homes[limit.home];
    return (!limit.offset || limit.home == NoRegisterValue) &&
        header_count_input(loop, homes[counter.home], range.initial) && header_count_input(loop, bound, range.limit) &&
        (range.initial.local != NoRegisterValue || range.limit.local != NoRegisterValue ||
         register_trip_count(range, range.initial.literal, range.limit.literal, cycle.trips));
}
