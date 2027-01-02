/* Copyright (c) 2027 bhgv
 * EN: Keep the original entry and continuations when composing property operations.
 * RU: Сохранять исходный вход и продолжения при объединении операций со свойствами.
 */


/* EN: Match a receiver producer, its optional local alias, and a consumer with
 * simple operands. Leave specialized drawing and pane consumers to their gates.
 * RU: Найти источник получателя, необязательную локальную копию и потребителя
 * с простыми операндами. Графику и операции с панелями оставить их участкам. */
static bool plan_receiver_call(const FVM_AVM2Movie &movie, const Instruction *code, size_t pc,
                               size_t length, RegisterDirectSite &site)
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
    size_t start = pc + 1;
    if (code[start].opcode == SetLocal)
    {
        if (start + 2 >= length || code[start + 1].opcode != GetLocal ||
            code[start + 1].index != code[start].index)
        {
            return false;
        }
        start += 2;
    }
    size_t tail = start;
    while (tail + 1 < length && tail - first < FVM_JIT_POLL_MASK && invoke_load(code[tail].opcode))
    {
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
    bool span;
    if (tail - start != count + late || !invoke_actuals(code, start + late, tail, span))
    {
        return false;
    }
    if (next == CallProperty || next == CallPropVoid)
    {
        const FVM_Value &name = movie.properties[access.index].member;
        if (graphics_operation(name, count, movie.swf_version) != fvm_pen::None ||
            core_name(name, "repaintCameraPane") || core_name(name, "repaintRetainedPanes") ||
            core_name(name, "stampProjectRows") || core_name(name, "stampSourceGutter"))
        {
            return false;
        }
    }
    const Opcode sink = code[tail + 1].opcode;
    const size_t returned = discard ? 0 : call_return_pc(code, tail + 1, length);
    const bool consume = !discard && tail + 2 < length && (sink == SetLocal || sink == Pop);
    const unsigned int flags = FVM_INVOKE_LOCAL | FVM_INVOKE_RECEIVER |
        (span ? FVM_INVOKE_SPAN : 0U) | (source_span ? FVM_INVOKE_SOURCE_SPAN : 0U);
    site.first = first;
    site.call = tail;
    site.exit = returned ? returned + 1 : tail + 1 + consume;
    site.branch = pc + 1;
    site.leaf = flags | static_cast<unsigned int>(tail + 1);
    site.pen = fvm_pen::None;
    return true;
}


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


/* EN: Preserve any compiled loop or branch entry reached inside the proposed region.
 * RU: Сохранить вход в скомпилированный цикл или ветвление внутри выбранного участка. */
static bool invoke_keeps_gates(const fvm_detail::vector<RegisterLoopGate> &gates, size_t first, size_t exit)
{
    if (!gates.empty())
    {
        for (size_t pc = first + 1; pc < exit; ++pc)
        {
            if (gates[pc].exit)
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
                                fvm_detail::vector<RegisterDirectSite> &sites, size_t &actions)
{
    fvm_detail::vector<RegisterDirectSite> longer;
    for (size_t pc = 2; pc + 2 < method.length && actions + 2 <= FVM_JIT_MAX_ACTIONS; ++pc)
    {
        RegisterDirectSite site;
        if (plan_receiver_call(movie, code, pc, method.length, site) &&
            invoke_keeps_gates(gates, site.first, site.exit) &&
            site.routes() <= FVM_JIT_MAX_ACTIONS - actions)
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
        std::sort(longer.begin(), longer.end(), starts_before);
        fvm_detail::vector<RegisterDirectSite> merged(longer.size() + sites.size());
        std::merge(longer.begin(), longer.end(), sites.begin(), sites.end(), merged.begin(), starts_before);
        sites.swap(merged);
    }
}
