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


/* EN: Lower the verified suffix in caller order. Each argument remains an
 * SSA value until the called body consumes it. Collect the last numeric
 * values into ordered, unboxed cells for the consumer.
 * RU: Перевести проверенный суффикс по порядку. Аргумент остаётся значением
 * SSA до чтения внутри вызова. Передать числа потребителю в исходном порядке. */
static bool emit_invoke_chain(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                              size_t floor, size_t first, size_t end, const unsigned char *receivers,
                              size_t outputs, size_t &scan_left, register_x64::Bytes &bytes,
                              RegisterInvokeNumeric &numeric, RegisterLoop &loop)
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
    if (!loop.borrows.empty() || state.stack.size() != outputs || !register_scalar_operands(state, outputs))
    {
        return false;
    }
    loop.return_cell = loop.homes.size() + 1;
    const RegisterHome output = {NoRegisterValue, false, false, false, LocalSource};
    for (size_t i = 0; i < outputs; ++i)
    {
        const size_t home = loop.homes.size();
        loop.homes.push_back(output);
        register_write(state, home, state.stack[i].word);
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
                              RegisterDirectSite &site)
{
    const Instruction &ins = code[sink];
    fvm_pen::Operation pen = fvm_pen::None;
    const bool test = (ins.opcode == IfTrue || ins.opcode == IfFalse) &&
        ins.index > sink && ins.index < method.length;
    bool consume = false;
    size_t outputs = 1;
    if (ins.opcode == CallProperty || ins.opcode == CallPropVoid)
    {
        const Property &binding = movie.properties[ins.index];
        pen = graphics_operation(binding.member, ins.arguments, movie.swf_version);
        outputs = ins.arguments;
        consume = ins.opcode == CallProperty;
        if (pen == fvm_pen::None || !outputs || outputs > FVM_GRAPHICS_NUMERIC_SLOTS ||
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
    if (sink - floor >= FVM_JIT_POLL_MASK)
    {
        floor = sink - FVM_JIT_POLL_MASK + 1;
    }
    size_t first = sink, calls = 0;
    unsigned char receivers[FVM_JIT_POLL_MASK] = {};
    for (size_t arg = 0; arg < outputs; ++arg)
    {
        if (!chain_expression(code, floor, first, receivers, calls))
        {
            return false;
        }
    }
    const size_t exit = sink + 1 + consume;
    if (calls < 2 || (pen != fvm_pen::None && (first == floor || code[first - 1].opcode != GetLocal)))
    {
        return false;
    }
    const size_t entry = first - (pen != fvm_pen::None);
    if (exit - entry > FVM_JIT_POLL_MASK)
    {
        return false;
    }
    RegisterInvokeNumeric numeric = {};
    RegisterLoop loop = RegisterLoop();
    if (!emit_invoke_chain(movie, method, code, floor, first, sink, receivers, outputs, scan_left, bytes, numeric, loop))
    {
        return false;
    }
    site.first = entry;
    site.call = sink;
    site.exit = exit;
    site.branch = test ? ins.index : 0;
    site.pen = pen;
    const RegisterInvokeDraw plan = {static_cast<unsigned int>(entry), static_cast<unsigned int>(sink - 1),
        static_cast<unsigned int>(pen != fvm_pen::None ? sink : 0), 0, static_cast<unsigned int>(pen),
        false, false, true, 0, true};
    record_invoke(parent, group, plan, site, numeric, loop.homes, loop.calls.begin());
    return true;
}


/* EN: Give the full expression priority over individual producer/consumer
 * pairs in the gaps left by earlier Graphics and move sites.
 * RU: В промежутках между Graphics и пересылками выбрать целое выражение
 * прежде отдельных пар источника и потребителя результата. */
static void fill_invoke_chains(const FVM_AVM2Movie &movie, const Method &method, FVM_JitCode &parent,
                               FVM_JitCode *&group, register_x64::Bytes &bytes, const Instruction *code,
                               fvm_detail::vector<RegisterDirectSite> &sites, size_t &actions)
{
    fvm_detail::vector<RegisterDirectSite> result;
    size_t floor = 1, scan_left = FVM_JIT_MAX_ACTIONS;
    for (size_t i = 0; i <= sites.size(); ++i)
    {
        const size_t end = i < sites.size() ? sites[i].first : method.length - 1;
        size_t latest = 0, previous = 0;
        for (size_t sink = floor + 1; sink < end && scan_left && actions + 2 <= FVM_JIT_MAX_ACTIONS; ++sink)
        {
            RegisterDirectSite site = {};
            if (previous >= floor && sink - previous < FVM_JIT_POLL_MASK &&
                plan_invoke_chain(movie, method, code, floor, sink, end, scan_left, bytes, parent, group, site))
            {
                actions += site.routes();
                result.push_back(site);
                floor = site.exit;
                sink = floor - 1;
            }
            else if (code[sink].opcode == CallStatic || code[sink].opcode == CallProperty)
            {
                previous = latest;
                latest = sink;
            }
        }
        if (i < sites.size())
        {
            result.push_back(sites[i]);
            floor = std::max(floor, sites[i].exit);
        }
    }
    sites.swap(result);
}
