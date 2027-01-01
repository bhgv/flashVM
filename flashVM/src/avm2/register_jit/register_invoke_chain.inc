/* Copyright (c) 2027 bhgv
 * EN: Lower all numerical arguments of a consumer, including dependent AVM2 calls.
 * RU: Переводить все числовые аргументы потребителя, включая зависимые вызовы AVM2.
 */


/* EN: Identify one postfix expression ending at cursor. Record the rooted
 * receiver loads separately from numeric inputs. Each recursive step consumes
 * an instruction inside the caller's existing poll interval.
 * RU: Найти постфиксное выражение до cursor. Отметить загрузки удерживаемых
 * получателей отдельно от чисел. Каждый шаг расходует команду в интервале опроса. */
static bool chain_expression(const Instruction *code, size_t floor, size_t &cursor,
                             unsigned char *receivers, size_t &calls)
{
    if (cursor == floor)
    {
        return false;
    }
    const Instruction &ins = code[--cursor];
    if (ins.opcode == GetLocal || number_literal(ins.opcode))
    {
        return true;
    }
    switch (ins.opcode)
    {
    case Coerce:
        if (ins.index != NumberType && ins.index != IntType && ins.index != UIntType)
        {
            return false;
        }
        /* fall through */
    case Negate: case NegateInt: case Increment: case Decrement: case IncrementInt: case DecrementInt:
        return chain_expression(code, floor, cursor, receivers, calls);
    case Add: case Subtract: case Multiply: case Divide:
    case AddInt: case SubtractInt: case MultiplyInt:
        return chain_expression(code, floor, cursor, receivers, calls) &&
            chain_expression(code, floor, cursor, receivers, calls);
    case CallStatic: case CallProperty:
        if (ins.arguments >= cursor - floor)
        {
            return false;
        }
        for (size_t i = 0; i < ins.arguments; ++i)
        {
            if (!chain_expression(code, floor, cursor, receivers, calls))
            {
                return false;
            }
        }
        if (cursor == floor || code[--cursor].opcode != GetLocal)
        {
            return false;
        }
        receivers[cursor - floor] = 1;
        ++calls;
        return true;
    default:
        return false;
    }
}


/* EN: Materialize the exact taken flag using the scalar emitter's Number
 * predicates. Both arms define the output cell before one shared exit.
 * RU: Сохранить результат перехода через числовое сравнение генератора.
 * Обе ветви заполняют выходную ячейку и сходятся к общему выходу. */
static bool chain_branch(RegisterLowering &state, RegisterCondition &condition, size_t output)
{
    if (!take_register_branch(state, condition))
    {
        return false;
    }
    RegisterLoop &loop = state.loop;
    const size_t taken = loop.inline_labels++;
    const size_t done = loop.inline_labels++;
    const RegisterInlineEdge edge = {condition, taken};
    register_inline_control(loop, RegisterInlineBranch, loop.inline_edges.size(), condition.left, condition.right);
    loop.inline_edges.push_back(edge);
    const RegisterInstruction no = {RegisterLiteral, loop.values++, NoRegisterValue, NoRegisterValue, 0, 0};
    loop.instructions.push_back(no);
    register_write(state, output, no.output);
    register_inline_control(loop, RegisterInlineJump, done);
    register_inline_control(loop, RegisterInlineLabel, taken);
    const RegisterInstruction yes = {RegisterLiteral, loop.values++, NoRegisterValue, NoRegisterValue, 0, 1};
    loop.instructions.push_back(yes);
    register_write(state, output, yes.output);
    register_inline_control(loop, RegisterInlineLabel, done);
    return true;
}


/* EN: Lower the scalar statements and consumer operands in guest order. The
 * original receiver locals remain invariant, and the leaf keeps numeric writes
 * private until the complete expression and consumer pass their guards.
 * RU: Перевести присваивания и операнды по порядку. Исходные получатели
 * неизменны, а записи чисел видны кадру только после проверки всего участка. */
static bool emit_invoke_chain(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                              size_t floor, size_t first, size_t end, const unsigned char *receivers,
                              size_t pen_receiver, size_t outputs, RegisterCondition *branch, size_t &scan_left,
                              register_x64::Bytes &bytes, RegisterInvokeNumeric &numeric, RegisterLoop &loop)
{
    if (method.locals >= scan_left || end - first > scan_left - method.locals)
    {
        return false;
    }
    scan_left -= method.locals + end - first;
    fvm_detail::vector<size_t> by_local(method.locals);
    std::fill(by_local.begin(), by_local.end(), NoRegisterValue);
    loop.once = loop.returns = loop.binary64 = loop.bounded_calls = true;
    loop.result_count = outputs;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    for (size_t i = first; i < end; ++i)
    {
        if (i == pen_receiver)
        {
            continue;
        }
        if (receivers[i - floor])
        {
            RegisterOperand operand;
            operand.receiver = code[i].index;
            state.stack.push_back(operand);
        }
        else if (!lower_register_operation(state, code[i]))
        {
            return false;
        }
    }
    if (!loop.borrows.empty() || !stable_register_inputs(state) ||
        (pen_receiver != NoRegisterValue && by_local[code[pen_receiver].index] != NoRegisterValue &&
            loop.homes[by_local[code[pen_receiver].index]].written))
    {
        return false;
    }
    loop.return_cell = loop.homes.size() + 1;
    const RegisterHome output = {NoRegisterValue, false, false, false, LocalSource};
    if (branch)
    {
        loop.homes.push_back(output);
        if (!chain_branch(state, *branch, loop.return_cell - 1))
        {
            return false;
        }
    }
    else
    {
        if (state.stack.size() != outputs || !register_scalar_operands(state, outputs))
        {
            return false;
        }
        for (size_t i = 0; i < outputs; ++i)
        {
            const size_t home = loop.homes.size();
            loop.homes.push_back(output);
            register_write(state, home, state.stack[i].word);
        }
    }
    fold_word_literals(loop);
    size_t words = 0;
    const size_t start = bytes.size();
    if (!register_x64::emit_bounded_call(loop, bytes, words, FVM_JIT_MAX_CODE_BYTES))
    {
        bytes.resize(start);
        return false;
    }
    const RegisterInvokeNumeric record = {start, words, loop.homes.size(), loop.inline_depth, loop.inline_bytes,
        loop.calls.size(), outputs, loop.return_cell};
    numeric = record;
    return true;
}


/* EN: Select a scalar consumer or a numeric Graphics operation with several
 * call results in its arguments. Keep all original labels and the original
 * entry for budget, dispatch or type misses.
 * RU: Выбрать скалярный потребитель либо Graphics с несколькими результатами
 * вызовов в аргументах. Сохранить исходные метки и вход при отказе проверок. */
static bool plan_invoke_chain(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                              size_t floor, size_t sink, size_t end, size_t &scan_left,
                              register_x64::Bytes &bytes, FVM_JitCode &parent, FVM_JitCode *&group,
                              RegisterDirectSite &site, bool extend)
{
    const Instruction &ins = code[sink];
    fvm_pen::Operation pen = fvm_pen::None;
    if (sink - floor >= FVM_JIT_POLL_MASK)
    {
        floor = sink - FVM_JIT_POLL_MASK + 1;
    }
    size_t operand_end = sink;
    RegisterCondition condition = {};
    const bool test = ins.index > sink && ins.index < method.length &&
        prepare_register_branch(code, floor, sink, operand_end, condition);
    bool consume = false;
    size_t operands = test && condition.predicate != RegisterNonzero && condition.predicate != RegisterZero ? 2 : 1;
    if (ins.opcode == CallProperty || ins.opcode == CallPropVoid)
    {
        const Property &binding = movie.properties[ins.index];
        pen = graphics_operation(binding.member, ins.arguments, movie.swf_version);
        operands = ins.arguments;
        consume = ins.opcode == CallProperty;
        if (pen == fvm_pen::None || !operands || operands > FVM_GRAPHICS_NUMERIC_SLOTS ||
            !register_public_binding(movie, binding) || (consume && (sink + 1 >= end ||
                (code[sink + 1].opcode != SetLocal && code[sink + 1].opcode != Pop))))
        {
            return false;
        }
    }
    else if (!test && ins.opcode != SetLocal && ins.opcode != Pop)
    {
        return false;
    }
    size_t first = operand_end, calls = 0;
    unsigned char receivers[FVM_JIT_POLL_MASK] = {};
    for (size_t arg = 0; arg < operands; ++arg)
    {
        if (!chain_expression(code, floor, first, receivers, calls))
        {
            return false;
        }
    }
    const size_t exit = sink + 1 + consume;
    if (pen != fvm_pen::None && (first == floor || code[first - 1].opcode != GetLocal))
    {
        return false;
    }
    const size_t pen_receiver = pen == fvm_pen::None ? NoRegisterValue : --first;
    const size_t consumer = first;
    while (extend && first > floor && code[first - 1].opcode == SetLocal)
    {
        size_t prior = first - 1, total = calls;
        if (!chain_expression(code, floor, prior, receivers, total) || exit - prior > FVM_JIT_POLL_MASK)
        {
            break;
        }
        first = prior;
        calls = total;
    }
    if (calls < 2 || (extend && first == consumer) || exit - first > FVM_JIT_POLL_MASK)
    {
        return false;
    }
    RegisterInvokeNumeric numeric = {};
    RegisterLoop loop = RegisterLoop();
    if (!emit_invoke_chain(movie, method, code, floor, first, operand_end, receivers, pen_receiver,
            test ? 1 : operands, test ? &condition : 0, scan_left, bytes, numeric, loop))
    {
        return false;
    }
    site.first = first;
    site.call = sink;
    site.exit = exit;
    site.branch = test ? ins.index : 0;
    site.pen = pen;
    const RegisterInvokeDraw plan = {static_cast<unsigned int>(first), static_cast<unsigned int>(sink - 1),
        static_cast<unsigned int>(pen != fvm_pen::None ? sink : 0),
        static_cast<unsigned int>(consumer), static_cast<unsigned int>(pen),
        false, false, true, 0, true};
    record_invoke(parent, group, plan, site, numeric, loop.homes, loop.calls.begin());
    return true;
}


/* EN: Find the nearest possible numeric call before end in this gap.
 * RU: Найти в промежутке ближайший возможный числовой вызов перед end. */
static size_t previous_invoke(const Instruction *code, size_t floor, size_t end)
{
    for (size_t pc = end; pc > floor;)
    {
        const Opcode op = code[--pc].opcode;
        if (op == CallStatic || op == CallProperty)
        {
            return pc;
        }
    }
    return 0;
}


/* EN: Select the last complete consumer first so a local assignment does not
 * cut off a later dependent call. Restore ABC order before merging each gap.
 * RU: Сначала выбрать последнего полного потребителя. Тогда присваивание
 * не подрежет зависимый вызов. Перед слиянием восстановить порядок ABC. */
static void fill_invoke_chains(const FVM_AVM2Movie &movie, const Method &method, FVM_JitCode &parent,
                               FVM_JitCode *&group, register_x64::Bytes &bytes, const Instruction *code,
                               const fvm_detail::vector<RegisterDirectSite> &sites,
                               fvm_detail::vector<RegisterDirectSite> &result, size_t &actions, bool extend)
{
    size_t floor = 1, scan_left = FVM_JIT_MAX_ACTIONS;
    for (size_t i = 0; i <= sites.size(); ++i)
    {
        size_t end = i < sites.size() ? sites[i].first : method.length - 1;
        const size_t offset = result.size();
        size_t latest = previous_invoke(code, floor, end);
        size_t previous = previous_invoke(code, floor, latest);
        for (size_t sink = end; sink > floor + 1 && scan_left && actions + 2 <= FVM_JIT_MAX_ACTIONS;)
        {
            --sink;
            while (latest && latest >= sink)
            {
                latest = previous;
                previous = previous_invoke(code, floor, latest);
            }
            RegisterDirectSite site = {};
            if (previous && sink - previous < FVM_JIT_POLL_MASK &&
                plan_invoke_chain(movie, method, code, floor, sink, end, scan_left, bytes, parent, group, site, extend))
            {
                actions += site.routes();
                result.push_back(site);
                end = sink = site.first;
            }
        }
        if (offset != result.size())
        {
            std::reverse(result.begin() + offset, result.end());
        }
        if (i < sites.size())
        {
            if (!extend)
            {
                result.push_back(sites[i]);
            }
            floor = std::max(floor, sites[i].exit);
        }
    }
}
