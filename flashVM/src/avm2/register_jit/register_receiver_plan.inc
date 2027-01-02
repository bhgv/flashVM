/* Copyright (c) 2027 bhgv
 * EN: Keep the original entry and continuations when composing property operations.
 * RU: Сохранять исходный вход и продолжения при объединении операций со свойствами.
 */


/* EN: Trace a consumer load back through ordered local copies. A constant
 * written over the slot ends the dependency on the producer.
 * RU: Проследить загрузку потребителя через пересылки. Запись константы
 * в прослеживаемый слот обрывает зависимость от источника. */
static bool uses_call_result(const Instruction *code, size_t store, size_t start, size_t end)
{
    for (size_t pc = start; pc < end; ++pc)
    {
        if (code[pc].opcode != GetLocal)
        {
            continue;
        }
        size_t local = code[pc].index;
        for (size_t copy = start - 1; copy > store; copy -= 2)
        {
            if (code[copy].index == local)
            {
                local = code[copy - 1].opcode == GetLocal ? code[copy - 1].index : NoRegisterValue;
            }
        }
        if (local == code[store].index)
        {
            return true;
        }
    }
    return false;
}


/* EN: Match arguments backwards, preserving the type of simple operands.
 * RU: Разобрать аргументы с конца, сохраняя типы простых операндов. */
static bool call_arguments(const Instruction *code, size_t pc, RegisterCallArguments &plan, size_t &cursor)
{
    const size_t count = code[pc].arguments;
    if (count > FVM_INVOKE_SCRATCH)
    {
        return false;
    }
    cursor = pc;
    for (size_t arg = count; arg; --arg)
    {
        if (!cursor)
        {
            return false;
        }
        if (invoke_load(code[cursor - 1].opcode))
        {
            --cursor;
        }
        else
        {
            if (!draw_operand_start(code, pc, fvm_pen::None, cursor, 0, true))
            {
                return false;
            }
            plan.numeric |= 1U << (arg - 1);
        }
        plan.loads[arg - 1] = static_cast<unsigned int>(cursor);
    }
    return true;
}


/* EN: Leave known Graphics and pane operations to their typed entries.
 * RU: Оставить известные операции Graphics и панелей их типизированным входам. */
static bool generic_consumer(const FVM_AVM2Movie &movie, const Instruction &access)
{
    if (access.opcode != CallProperty && access.opcode != CallPropVoid)
    {
        return true;
    }
    const FVM_Value &name = movie.properties[access.index].member;
    return graphics_operation(name, access.arguments, movie.swf_version) == fvm_pen::None &&
        !core_name(name, "repaintCameraPane") && !core_name(name, "repaintRetainedPanes") &&
        !core_name(name, "stampProjectRows") && !core_name(name, "stampSourceGutter");
}


/* EN: Keep the ordinary continuation if the result cannot be consumed directly.
 * RU: Сохранить штатную позицию после вызова, если объединить результат нельзя. */
static size_t consumer_exit(const Instruction *code, size_t call, size_t length, bool discard)
{
    const Opcode sink = code[call + 1].opcode;
    const size_t returned = discard ? 0 : call_return_pc(code, call + 1, length);
    const bool consume = !discard && call + 2 < length && (sink == SetLocal || sink == Pop);
    return returned ? returned + 1 : call + 1 + consume;
}


/* EN: Encode the producer, consumer distance and contiguous argument spans.
 * RU: Закодировать источник, расстояние до потребителя и диапазоны аргументов. */
static unsigned int receiver_operand(const RegisterDirectSite &site)
{
    return static_cast<unsigned int>(site.branch - 1) |
        (static_cast<unsigned int>(site.call + 1 - site.branch) * FVM_READ_PCS) |
        (site.leaf & (FVM_INVOKE_SPAN | FVM_INVOKE_SOURCE_SPAN));
}


/* EN: Match a property result used as a receiver, key or argument, with
 * optional temporary copies. Leave drawing and pane consumers to their gates.
 * RU: Найти результат свойства в получателе, ключе или аргументе,
 * допуская временные копии. Графику и панели оставить их участкам. */
static bool plan_receiver_call(const FVM_AVM2Movie &movie, const Instruction *code, size_t pc,
                               size_t length, const fvm_detail::vector<RegisterLoopGate> &gates,
                               RegisterDirectSite &site, RegisterCallArguments &arguments)
{
    const Opcode op = code[pc].opcode;
    if (op != GetProperty && op != GetPublicLate && op != CallProperty && op != CallPublicLate)
    {
        return false;
    }
    size_t first;
    bool source_span;
    if (!invoke_sources(code, pc, 1, first, source_span))
    {
        return false;
    }
    const size_t after = pc + 1;
    const bool stored = code[after].opcode == SetLocal;
    const size_t start = stored ? transfer_end(code, after + 1, length, gates) : after;
    size_t tail = start;
    while (tail + 1 < length && tail - first < FVM_JIT_POLL_MASK)
    {
        const Instruction &ins = code[tail];
        const Opcode op = ins.opcode;
        if (!invoke_load(op) && op != Add && op != Subtract && op != Multiply && op != Divide &&
            op != Negate && !(op == Coerce && ins.index == NumberType))
        {
            break;
        }
        ++tail;
    }
    if (tail + 1 >= length || tail - first >= FVM_JIT_POLL_MASK)
    {
        return false;
    }
    const Instruction &access = code[tail];
    const Opcode next = access.opcode;
    const bool read = next == GetProperty || next == GetPublicLate;
    const bool late = next == GetPublicLate || next == CallPublicLate || next == CallPublicLateVoid;
    const bool discard = next == CallPropVoid || next == CallPublicLateVoid;
    if (!read && !discard && next != CallProperty && next != CallPublicLate)
    {
        return false;
    }
    const size_t count = read ? 0 : access.arguments;
    bool span = false;
    size_t operands = tail;
    const bool simple = tail - start == count + late + stored && invoke_actuals(code, tail - count, tail, span);
    if ((!simple && (read || !call_arguments(code, tail, arguments, operands) || !arguments.numeric ||
            operands != start + late + stored)) ||
        (late && !invoke_load(code[start + stored].opcode)) ||
        !generic_consumer(movie, access) ||
        (stored && (code[start].opcode != GetLocal || !uses_call_result(code, after, start, tail))))
    {
        return false;
    }
    const unsigned int flags = FVM_INVOKE_LOCAL | FVM_INVOKE_RECEIVER |
        (span ? FVM_INVOKE_SPAN : 0U) | (source_span ? FVM_INVOKE_SOURCE_SPAN : 0U);
    site = RegisterDirectSite(first, tail, consumer_exit(code, tail, length, discard),
        after, flags | static_cast<unsigned int>(tail + 1));
    if (!simple)
    {
        arguments.producer = receiver_operand(site);
        arguments.target = static_cast<unsigned int>(start);
        site.argument_resume = stored ? arguments.target : 0;
    }
    return true;
}


/* EN: Include closed numeric assignments that feed at least one operand.
 * RU: Включить завершённые числовые присваивания, используемые операндами. */
static size_t call_temporary_start(const Instruction *code, size_t target, size_t call)
{
    size_t cursor = target, first = target;
    bool used = false;
    while (cursor > 2 && code[cursor - 1].opcode == SetLocal)
    {
        const size_t store = cursor - 1;
        cursor = store;
        if (!draw_operand_start(code, call, fvm_pen::None, cursor, 0, true) ||
            cursor == 0 || call + 1 - cursor > FVM_JIT_POLL_MASK)
        {
            break;
        }
        for (size_t pc = target; !used && pc < call; ++pc)
        {
            used = code[pc].opcode == GetLocal && code[pc].index == code[store].index;
        }
        if (used && cursor + 1 < store)
        {
            first = cursor;
        }
    }
    return first;
}


/* EN: Use the same numeric argument leaf with a receiver loaded from a local.
 * RU: Использовать ту же числовую функцию аргументов с локальным получателем. */
static bool plan_local_arguments(const FVM_AVM2Movie &movie, const Instruction *code, size_t pc, size_t length,
                                 RegisterDirectSite &site, RegisterCallArguments &arguments)
{
    const Instruction &ins = code[pc];
    const Opcode op = ins.opcode;
    const bool late = op == CallPublicLate || op == CallPublicLateVoid;
    const bool discard = op == CallPropVoid || op == CallPublicLateVoid;
    if (!ins.arguments || (!late && !discard && op != CallProperty))
    {
        return false;
    }
    size_t cursor;
    if (!call_arguments(code, pc, arguments, cursor) || cursor <= 1U + late ||
        pc + 1 - (cursor - 1 - late) > FVM_JIT_POLL_MASK ||
        (late && !invoke_load(code[cursor - 1].opcode)) || !generic_consumer(movie, ins))
    {
        return false;
    }
    const size_t target = cursor - 1 - late;
    if (code[target].opcode != GetLocal)
    {
        return false;
    }
    const size_t first = call_temporary_start(code, target, pc);
    if (first == target && !arguments.numeric)
    {
        return false;
    }
    arguments.target = static_cast<unsigned int>(target);
    const size_t exit = consumer_exit(code, pc, length, discard);
    site = RegisterDirectSite(first, pc, exit, exit == pc + 1 ? 0 : pc + 1);
    return true;
}


#include "register_receiver_arguments.inc"
#include "register_property_chain.inc"


/* EN: Extend an ordinary call to include preceding compiler temporaries.
 * Each pair has zero net stack effect. Apply pairs in original order.
 * RU: Присоединить к обычному вызову предыдущие записи временных слотов.
 * Пары не меняют глубину стека и выполняются в исходном порядке. */
static size_t invoke_prefix(const Instruction *code, const RegisterDirectSite &site)
{
    size_t first = site.first;
    while (first > 2 && site.call + 3 - first <= FVM_JIT_POLL_MASK &&
           code[first - 1].opcode == SetLocal && code[first - 2].opcode != PushNaN &&
           invoke_load(code[first - 2].opcode))
    {
        first -= 2;
    }
    return first;
}


/* EN: A numeric argument leaf can cover an existing scalar region wholly
 * inside its operands. The original entry still serves jumps and guard exits.
 * RU: Числовая функция может включить участок целиком внутри операндов.
 * Исходный вход остаётся доступен переходам и при отказе проверки. */
static bool invoke_keeps_gates(const fvm_detail::vector<RegisterLoopGate> &gates, size_t first, size_t exit,
                               size_t operand = 0, size_t consumer = 0)
{
    if (!gates.empty())
    {
        for (size_t pc = first + 1; pc < exit; ++pc)
        {
            if (gates[pc].exit && (!operand || pc < operand || gates[pc].exit > consumer))
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Add longer alternatives in front of ordinary invocation sites. A
 * rejected region leaves all short entries and original ABC labels available.
 * RU: Добавить длинные варианты перед обычными вызовами. При отказе
 * доступны короткие участки и все исходные метки ABC. */
static void fill_receiver_calls(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                                const fvm_detail::vector<RegisterLoopGate> &gates,
                                fvm_detail::vector<RegisterDirectSite> &sites, size_t &actions,
                                FVM_JitCode &parent, FVM_JitCode *&group, register_x64::Bytes &bytes)
{
    fvm_detail::vector<RegisterDirectSite> longer;
    for (size_t pc = 2; pc + 1 < method.length && actions < FVM_JIT_MAX_ACTIONS; ++pc)
    {
        const Opcode op = code[pc].opcode;
        if (op != GetProperty && op != GetPublicLate && op != CallProperty && op != CallPublicLate &&
            op != CallPropVoid && op != CallPublicLateVoid)
        {
            continue;
        }
        RegisterDirectSite site;
        RegisterCallArguments arguments = {};
        RegisterPropertyStage stages[FVM_JIT_POLL_MASK];
        fvm_detail::vector<RegisterCallArguments> numeric;
        const size_t leaf_start = bytes.size();
        if (plan_property_chain(movie, code, pc, method.length, site, arguments, stages, numeric, bytes) &&
            site.routes() <= FVM_JIT_MAX_ACTIONS - actions &&
            invoke_keeps_gates(gates, site.first, site.exit, site.first, site.call))
        {
            save_call_arguments(parent, group, site, arguments, stages, numeric.begin(), numeric.size());
            actions += site.routes();
            longer.push_back(site);
            continue;
        }
        bytes.resize(leaf_start);
        const RegisterCallArguments fresh = {};
        arguments = fresh;
        bool numeric_leaf = false;
        if (plan_receiver_call(movie, code, pc, method.length, gates, site, arguments))
        {
            numeric_leaf = arguments.numeric != 0;
        }
        else
        {
            arguments = fresh;
            if (!plan_local_arguments(movie, code, pc, method.length, site, arguments))
            {
                continue;
            }
            numeric_leaf = true;
        }
        const size_t operand = numeric_leaf ? (arguments.producer ? arguments.loads[0] : site.first) : 0;
        if (invoke_keeps_gates(gates, site.first, site.exit, operand, site.call) &&
            site.routes() <= FVM_JIT_MAX_ACTIONS - actions &&
            (!numeric_leaf || record_call_arguments(parent, group, bytes, code, site, arguments)))
        {
            actions += site.routes();
            longer.push_back(site);
        }
    }
    for (size_t i = 0; i < sites.size() && actions < FVM_JIT_MAX_ACTIONS; ++i)
    {
        const RegisterDirectSite &site = sites[i];
        if (!site.call || !(site.leaf & FVM_INVOKE_LOCAL) || (site.leaf & FVM_INVOKE_PLAN) ||
            site.routes() > FVM_JIT_MAX_ACTIONS - actions)
        {
            continue;
        }
        const size_t first = invoke_prefix(code, site);
        if (first < site.first && invoke_keeps_gates(gates, first, site.exit))
        {
            RegisterDirectSite joined = site;
            joined.first = first;
            joined.leaf |= FVM_INVOKE_PREFIX | static_cast<unsigned int>(site.first - first) * FVM_READ_PCS;
            actions += joined.routes();
            longer.push_back(joined);
        }
    }
    if (!longer.empty())
    {
        std::stable_sort(longer.begin(), longer.end(), starts_before);
        fvm_detail::vector<RegisterDirectSite> merged(longer.size() + sites.size());
        std::merge(longer.begin(), longer.end(), sites.begin(), sites.end(), merged.begin(), starts_before);
        sites.swap(merged);
    }
}
