/* Copyright (c) 2027 bhgv
 * EN: Plan ordered property operations with exact fallbacks between their effects.
 * RU: Планировать операции со свойствами с точными выходами между их эффектами.
 */


/* EN: Select property operations whose result can be committed to a local.
 * RU: Выбирать операции со свойствами, результат которых можно записать в локальный слот. */
static bool property_stage(Opcode op)
{
    return op == GetProperty || op == GetPublicLate || op == CallProperty || op == CallPublicLate;
}


/* EN: Trace a call operand back through the simple stores between producers.
 * RU: Проследить операнд вызова через простые записи между источниками. */
static bool chain_uses_result(const Instruction *code, size_t first, size_t start, size_t call)
{
    for (size_t pc = start; pc < call; ++pc)
    {
        if (code[pc].opcode != GetLocal)
        {
            continue;
        }
        size_t local = code[pc].index;
        for (size_t at = start; at > first + 1;)
        {
            --at;
            if (code[at].opcode == SetLocal && code[at].index == local)
            {
                const Instruction &source = code[at - 1];
                if (source.opcode == GetLocal)
                {
                    local = source.index;
                }
                else
                {
                    if (property_stage(source.opcode))
                    {
                        return true;
                    }
                    break;
                }
            }
        }
    }
    return false;
}


/* EN: Find the next property operation after simple copies and straight
 * Number expressions. Stop at unrelated operations or the poll limit.
 * RU: Найти следующее обращение к свойству после копий и выражений Number.
 * Остановиться на другой операции или при достижении границы опроса. */
static size_t chain_access(const Instruction *code, size_t pc, size_t limit)
{
    while (pc < limit)
    {
        const Instruction &ins = code[pc];
        const Opcode op = ins.opcode;
        if (!invoke_load(op) && op != SetLocal && op != Add && op != Subtract &&
            op != Multiply && op != Divide && op != Negate && !(op == Coerce && ins.index == NumberType))
        {
            break;
        }
        ++pc;
    }
    return pc;
}


/* EN: Match a receiver, optional dynamic key and complete expressions for
 * the arguments. Require the remaining prefix to consist of complete stores.
 * RU: Найти получателя, возможный динамический ключ и полные выражения
 * аргументов. Допустить в префиксе только законченные присваивания. */
static bool chain_numeric_operands(const Instruction *code, size_t first, size_t pc, RegisterCallArguments &plan)
{
    const Opcode op = code[pc].opcode;
    const bool late = op == GetPublicLate || op == CallPublicLate || op == CallPublicLateVoid;
    size_t cursor = pc;
    if ((op != GetProperty && op != GetPublicLate && !call_arguments(code, pc, plan, cursor)) ||
        cursor < first + 1U + late || (late && !invoke_load(code[cursor - 1].opcode)))
    {
        return false;
    }
    const size_t target = cursor - 1 - late;
    if (code[target].opcode != GetLocal || (first == target && !plan.numeric))
    {
        return false;
    }
    cursor = target;
    while (cursor > first)
    {
        if (code[--cursor].opcode != SetLocal || !draw_operand_start(code, pc, fvm_pen::None, cursor, 0, true) ||
            cursor < first)
        {
            return false;
        }
    }
    plan.first = static_cast<unsigned int>(first);
    plan.target = static_cast<unsigned int>(target);
    plan.call = static_cast<unsigned int>(pc);
    return true;
}


/* EN: Plan one interval from a stored getter or method through later property
 * operations. Each numeric leaf ends before the next effect so its guards can
 * resume at the first uncommitted instruction without repeating earlier calls.
 * RU: Построить участок от сохранённого результата геттера или метода до
 * последующих обращений. Каждая числовая функция заканчивается до побочного
 * эффекта, чтобы при отказе продолжить с первой ещё не выполненной команды. */
static bool plan_property_chain(const FVM_AVM2Movie &movie, const Instruction *code, size_t pc, size_t length,
                                RegisterDirectSite &site, RegisterCallArguments &plan, RegisterPropertyStage *stages,
                                fvm_detail::vector<RegisterCallArguments> &numeric, register_x64::Bytes &bytes)
{
    size_t first;
    bool span;
    if (!property_stage(code[pc].opcode) || code[pc + 1].opcode != SetLocal ||
        !invoke_sources(code, pc, 1, first, span))
    {
        return false;
    }
    const size_t limit = std::min(length, first + FVM_JIT_POLL_MASK);
    const fvm_detail::vector<RegisterLoopGate> no_gates;
    size_t source = first;
    unsigned int operands = span ? FVM_CHAIN_SPAN : FVM_CHAIN_SCATTERED;
    while (pc + 2 < limit && code[pc + 1].opcode == SetLocal && property_stage(code[pc].opcode))
    {
        RegisterPropertyStage &stage = stages[plan.stages++];
        stage.first = static_cast<unsigned int>(source);
        stage.call = static_cast<unsigned int>(pc);
        stage.operands = operands;
        source = transfer_end(code, pc + 2, limit, no_gates);
        pc = chain_access(code, source, limit);
        if (pc >= limit || pc + 1 >= length)
        {
            return false;
        }
        const Opcode op = code[pc].opcode;
        const bool discard = op == CallPropVoid || op == CallPublicLateVoid;
        if ((!discard && !property_stage(op)) || !generic_consumer(movie, code[pc]))
        {
            return false;
        }
        RegisterCallArguments suffix = {};
        size_t simple;
        const bool numeric_operands = !invoke_sources(code, pc, source, simple, span) || simple != source;
        if (numeric_operands && (!chain_numeric_operands(code, source, pc, suffix) ||
            !emit_call_arguments(bytes, code, source, suffix)))
        {
            return false;
        }
        const bool consumer = op == CallProperty || op == CallPublicLate || discard;
        if (consumer && (!numeric.empty() || (numeric_operands && (plan.stages >= 2 || suffix.stores)) ||
            (plan.stages >= 2 && chain_uses_result(code, first, source, pc))))
        {
            const size_t exit = consumer_exit(code, pc, length, discard);
            site = RegisterDirectSite(first, pc, exit, exit == pc + 1 ? 0 : pc + 1);
            site.argument_stages = plan.stages;
            site.argument_guards = static_cast<unsigned int>(numeric.size());
            if (numeric_operands)
            {
                site.argument_resume = static_cast<unsigned int>(source);
            }
            suffix.stages = plan.stages;
            suffix.resume = static_cast<unsigned int>(source);
            if (!numeric_operands)
            {
                suffix.target = static_cast<unsigned int>(source);
                suffix.producer = span ? FVM_INVOKE_SPAN : 0U;
            }
            plan = suffix;
            return true;
        }
        if (numeric_operands)
        {
            operands = FVM_CHAIN_NUMERIC_BASE + static_cast<unsigned int>(numeric.size());
            numeric.push_back(suffix);
        }
        else
        {
            operands = span ? FVM_CHAIN_SPAN : FVM_CHAIN_SCATTERED;
        }
    }
    return false;
}
