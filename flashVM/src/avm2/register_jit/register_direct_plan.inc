/* Copyright (c) 2027 bhgv
 * EN: Lower local transfers and fixed public drawing calls without removing the original entry labels.
 * RU: Переводить пересылки и открытые вызовы рисования с сохранением исходных меток входа.
 */


/* EN: Recognize loads whose entire effect is a single operand push.
 * RU: Различить загрузки, единственный эффект которых состоит в помещении операнда в стек. */
static bool move_source(Opcode opcode)
{
    switch (opcode)
    {
    case PushTrue: case PushFalse: case PushNull:
    case GetLocal: case PushUndefined: case PushString:
    case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
        return true;
    default:
        return false;
    }
}


/* EN: Lower adjacent load/store pairs without competing with numeric regions.
 * Return the exclusive end. The final ordinary instruction remains addressable.
 * RU: Объединить пары чтения и записи, не перекрывая числовые участки.
 * Вернуть позицию за блоком. Последняя команда сохраняет отдельную метку. */
size_t transfer_end(const Instruction *code, size_t first, size_t length,
                    const fvm_detail::vector<RegisterLoopGate> &gates)
{
    size_t pc = first;
    while (pc + 2 < length && pc - first < 2 * FVM_AVM2_MOVE_MAX_PAIRS && code[pc + 1].opcode == SetLocal &&
           (gates.empty() || (!gates[pc].exit && !gates[pc + 1].exit)) && move_source(code[pc].opcode))
    {
        pc += 2;
    }
    return pc;
}


/* EN: Follow unconditional edges while recording the exact work of complete
 * local copies. Stop before existing register loop gates and repeated PCs.
 * RU: Следовать безусловным переходам и учесть полные пересылки. Остановиться
 * перед входом существующего регистрового цикла или повторной позицией. */
static bool move_trace(const Instruction *code, size_t length, const fvm_detail::vector<RegisterLoopGate> &gates,
                       RegisterDirectSite &site)
{
    size_t visited[FVM_AVM2_MOVE_TRACE_WORK];
    size_t steps = 0, pcs = 0, pc = site.first;
    bool jumped = false;
    while (steps < FVM_AVM2_MOVE_TRACE_WORK && pc < length && (gates.empty() || !gates[pc].exit) &&
           std::find(visited, visited + pcs, pc) == visited + pcs)
    {
        visited[pcs++] = pc;
        if (code[pc].opcode == Jump)
        {
            pc = code[pc].index;
            ++steps;
            jumped = true;
        }
        else if (steps + 2 <= FVM_AVM2_MOVE_TRACE_WORK && pc + 2 < length && move_source(code[pc].opcode) &&
                 code[pc + 1].opcode == SetLocal && (gates.empty() || !gates[pc + 1].exit))
        {
            pc += 2;
            steps += 2;
        }
        else
        {
            break;
        }
    }
    if (!jumped || steps < 3 || pc == site.first)
    {
        return false;
    }
    site.exit = pc;
    site.move_trace_work = static_cast<unsigned int>(steps);
    return true;
}


/* EN: Sort entry alternatives by the ABC boundary they can start from.
 * RU: Упорядочить варианты входа по исходной позиции ABC. */
static bool starts_before(const RegisterDirectSite &a, const RegisterDirectSite &b)
{
    return a.first < b.first;
}


/* EN: Give existing specialized entries priority over a trace at the same PC.
 * RU: При совпадении позиции дать приоритет существующему специализированному входу. */
static void fill_move_traces(const Instruction *code, size_t length, const fvm_detail::vector<RegisterLoopGate> &gates,
                             fvm_detail::vector<RegisterDirectSite> &sites, size_t &actions)
{
    fvm_detail::vector<RegisterDirectSite> traces;
    for (size_t pc = 1; pc + 1 < length && actions < FVM_JIT_MAX_ACTIONS; ++pc)
    {
        if (code[pc].opcode != Jump && code[pc + 1].opcode != SetLocal)
        {
            continue;
        }
        RegisterDirectSite site(pc);
        if (move_trace(code, length, gates, site))
        {
            traces.push_back(site);
            ++actions;
        }
    }
    if (!traces.empty())
    {
        fvm_detail::vector<RegisterDirectSite> ordered(sites.size() + traces.size());
        std::merge(sites.begin(), sites.end(), traces.begin(), traces.end(), ordered.begin(), starts_before);
        sites.swap(ordered);
    }
}


/* EN: Identify numeric constants with a decoded double payload.
 * RU: Выделить числовые константы с декодированным значением double. */
static bool number_literal(unsigned int op)
{
    return op == PushByte || op == PushShort || op == PushInt || op == PushUInt || op == PushDouble;
}


/* EN: Leaf operands are local reads or numeric constants.
 * RU: Листья выражений читают локальные переменные или числовые константы. */
static bool draw_source(const Instruction &load, fvm_pen::Operation pen)
{
    const unsigned int op = load.opcode;
    return op == GetLocal || (pen != fvm_pen::None && number_literal(op));
}


#include "register_test_plan.inc"
#include "register_draw_loop.inc"
#include "register_draw_x64.inc"
#include "register_draw_successor.inc"
#include "register_compare_x64.inc"
#include "register_assign_x64.inc"
#include "register_invoke_plan.inc"


#include "register_receiver_plan.inc"


/* EN: Select local operands or numeric constants and a consumer we can deliver to directly.
 * A branch into the middle still has all the ordinary instruction labels.
 * RU: Выбирать локальные операнды или числовые константы и прямого потребителя. При переходе
 * внутрь последовательности доступны все обычные метки команд. */
bool plan_direct_sites(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                       fvm_detail::vector<RegisterLoopGate> &gates,
                       fvm_detail::vector<RegisterDirectSite> &sites, size_t &actions, FVM_JitCode &parent)
{
    register_x64::Bytes bytes;
    FVM_JitCode *group = 0;
    for (size_t pc = 1; pc + 1 < method.length && actions < FVM_JIT_MAX_ACTIONS; ++pc)
    {
        RegisterDirectSite branch;
        if (actions + 1 < FVM_JIT_MAX_ACTIONS && plan_compare_leaf(parent, group, bytes, code, pc, method.length, branch))
        {
            sites.push_back(branch);
            actions += 2;
            pc = branch.exit - 1;
            continue;
        }
        if (actions + 1 < FVM_JIT_MAX_ACTIONS && plan_local_test(code, pc, method.length, branch))
        {
            sites.push_back(branch);
            actions += 2;
            pc = branch.exit - 1;
            continue;
        }
        if (actions + 1 < FVM_JIT_MAX_ACTIONS && plan_local_read(code, pc, method.length, branch) &&
            branch.routes() <= FVM_JIT_MAX_ACTIONS - actions)
        {
            sites.push_back(branch);
            actions += branch.routes();
            pc = branch.exit - 1;
            continue;
        }
        const size_t end = transfer_end(code, pc, method.length, gates);
        if (end - pc >= 2 * FVM_AVM2_MOVE_MIN_PAIRS)
        {
            const RegisterDirectSite run(pc, 0, end, 0, 0, fvm_pen::None);
            sites.push_back(run);
            ++actions;
            pc = end - 1;
            continue;
        }
        const Instruction &ins = code[pc];
        if ((ins.opcode != CallProperty && ins.opcode != CallPropVoid) || pc <= ins.arguments)
        {
            continue;
        }
        const Property &binding = movie.properties[ins.index];
        const FVM_Value &name = binding.member;
        const bool request = ins.arguments == FVM_PANE_OBJECT_ARGS &&
            (core_name(name, "repaintCameraPane") || core_name(name, "repaintRetainedPanes"));
        const bool stamp = ins.arguments == FVM_PANE_REVISION_ARGS &&
            (core_name(name, "stampProjectRows") || core_name(name, "stampSourceGutter"));
        const fvm_pen::Operation pen = request || stamp ? fvm_pen::None :
            graphics_operation(name, ins.arguments, movie.swf_version);
        if ((!request && !stamp && pen == fvm_pen::None) || !register_public_binding(movie, binding))
        {
            continue;
        }
        if (ins.arguments > FVM_GRAPHICS_NUMERIC_SLOTS)
        {
            continue;
        }
        size_t ends[FVM_GRAPHICS_NUMERIC_SLOTS];
        const size_t first = draw_arguments(movie, code, pc, pen, ends);
        if (first == pc)
        {
            continue;
        }
        RegisterDirectSite site(first, pc, pc + 1, 0, 0, pen);
        if (ins.opcode == CallProperty)
        {
            const Instruction &sink = code[pc + 1];
            if (sink.opcode == IfTrue || sink.opcode == IfFalse)
            {
                if (sink.index <= pc + 1 || actions + 1 >= FVM_JIT_MAX_ACTIONS)
                {
                    continue;
                }
                site.branch = sink.index;
            }
            else if (sink.opcode != SetLocal && sink.opcode != Pop)
            {
                continue;
            }
            ++site.exit;
        }
        if (site.exit < method.length)
        {
            const size_t cost = site.branch ? 2 : 1;
            if (pen != fvm_pen::None && actions + cost * 2 <= FVM_JIT_MAX_ACTIONS)
            {
                RegisterDirectSite fused = site;
                fused.first = draw_prefix(code, site, sites.empty() ? 1 : sites.back().exit);
                if (fused.first < first && record_draw_leaf(parent, group, bytes, code, fused, first, ends))
                {
                    sites.push_back(fused);
                    actions += cost;
                }
            }
            if (first + 1 + ins.arguments != pc && !record_draw_leaf(parent, group, bytes, code, site, first, ends))
            {
                continue;
            }
            sites.push_back(site);
            ++actions;
            if (site.branch)
            {
                ++actions;
            }
        }
    }
    if (!gates.empty() && !sites.empty() && actions < FVM_JIT_MAX_ACTIONS)
    {
        link_draw_successors(movie, method, code, gates, sites, actions, parent, group, bytes);
    }
    /* EN: Extended chains are tried first, with the original short sites
     * still available at the same or later PCs on a side exit.
     * RU: Сначала пробовать длинную цепочку. При отказе доступны короткие
     * участки в исходной и последующих позициях. */
    fvm_detail::vector<RegisterDirectSite> extended, expressions;
    fill_invoke_chains(movie, method, parent, group, bytes, code, sites, extended, actions, true);
    fill_invoke_chains(movie, method, parent, group, bytes, code, sites, expressions, actions, false);
    sites.swap(expressions);
    fill_invoke_gaps(movie, method, parent, group, bytes, code, sites, actions);
    fill_assignment_gaps(parent, group, bytes, code, method.length, gates, sites, actions);
    fill_receiver_calls(movie, method, code, gates, sites, actions, parent, group, bytes);
    if (!extended.empty())
    {
        fvm_detail::vector<RegisterDirectSite> ordered(extended.size() + sites.size());
        std::merge(extended.begin(), extended.end(), sites.begin(), sites.end(), ordered.begin(), starts_before);
        sites.swap(ordered);
    }
    fill_move_traces(code, method.length, gates, sites, actions);
    if (group)
    {
        group->bytes = bytes.size();
        return bytes.empty() ||
            fvm_port_code_create(bytes.begin(), group->bytes, &group->memory, &group->mapped) == FVM_OK;
    }
    return true;
}


/* EN: Emit the site at index in code. Target original labels only after
 * completing the run. A guard miss falls through to the first original load.
 * RU: Записать участок site в code с позиции index. Перейти к метке из
 * labels после выполнения. При отказе перейти к первой исходной загрузке. */
void emit_direct_site(const RegisterDirectSite &site, FVM_JitCode &code,
                      const fvm_detail::vector<size_t> &labels, size_t &index)
{
    FVM_JitAction &entry = code.actions[index];
    entry.offset = index++;
    if (site.arguments)
    {
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_arguments>, site.arguments - 1));
    }
    else if (site.computed_receiver())
    {
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_receiver>, receiver_operand(site)));
    }
    else if (site.call && (site.leaf & FVM_INVOKE_LOCAL))
    {
        const unsigned int plan = site.leaf & FVM_INVOKE_PLAN ? site.leaf :
            (site.leaf & ~(FVM_READ_PCS - 1U)) | static_cast<unsigned int>(site.call);
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_invoke>, plan));
    }
    else if (site.call)
    {
        const size_t descriptor = site.leaf ? site.leaf : site.call * fvm_pen::OperationCount + site.pen;
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_draw>, static_cast<unsigned int>(descriptor)));
    }
    else if (site.leaf & FVM_COMPARE_LEAF)
    {
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_compare>, site.leaf & ~FVM_COMPARE_LEAF));
    }
    else if (site.leaf & FVM_READ_LOCAL)
    {
        const unsigned int plan = static_cast<unsigned int>(site.first) | (site.leaf & ~(FVM_READ_PCS - 1U));
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_read>, plan));
    }
    else if (site.branch)
    {
        const unsigned int plan = static_cast<unsigned int>(site.first) + site.leaf * FVM_JIT_MAX_ACTIONS;
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_test>, plan));
    }
    else if (site.move_trace_work)
    {
        const size_t span = site.first * FVM_AVM2_MOVE_TRACE_WORK + site.move_trace_work - 1;
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_move_trace>, static_cast<unsigned int>(span)));
    }
    else
    {
        const size_t span = site.first * FVM_AVM2_MOVE_MAX_PAIRS + (site.exit - site.first) / 2 - 1;
        entry.calls.push_back(FVM_JitCall(fvm_jit_safe<enter_register_moves>, static_cast<unsigned int>(span)));
    }
    entry.branch = FVM_JIT_REGISTER_ROUTE;
    entry.target = site.exit == labels.size() ? FVM_JIT_EXIT_LABEL : labels[site.exit];
    entry.register_pc = static_cast<unsigned int>(site.exit);
    if (site.branch)
    {
        FVM_JitAction &taken = code.actions[index];
        taken.offset = index++;
        taken.branch = FVM_JIT_REGISTER_ROUTE;
        taken.target = labels[site.branch];
        taken.register_pc = static_cast<unsigned int>(site.branch);
        if (site.routes() - site.argument_stages - site.argument_guards - (site.argument_resume != 0) == 3)
        {
            FVM_JitAction &test = code.actions[index];
            test.offset = index++;
            test.branch = FVM_JIT_REGISTER_ROUTE;
            test.register_pc = site.leaf % FVM_READ_PCS;
            test.target = labels[test.register_pc];
        }
    }
    if (site.argument_resume)
    {
        FVM_JitAction &resume = code.actions[index];
        resume.offset = index++;
        resume.branch = FVM_JIT_REGISTER_ROUTE;
        resume.register_pc = site.argument_resume;
        resume.target = labels[site.argument_resume];
    }
    if (site.argument_stages)
    {
        const unsigned char *record = code.blocks.back().code->source.begin() + site.arguments - 1 +
            sizeof(RegisterCallArguments);
        for (size_t i = 0; i < site.argument_stages; ++i, record += sizeof(RegisterPropertyStage))
        {
            RegisterPropertyStage stage;
            std::memcpy(&stage, record, sizeof(stage));
            if (stage.operands >= FVM_CHAIN_NUMERIC_BASE)
            {
                FVM_JitAction &guard = code.actions[index];
                guard.offset = index++;
                guard.branch = FVM_JIT_REGISTER_ROUTE;
                guard.register_pc = stage.first;
                guard.target = labels[stage.first];
            }
            FVM_JitAction &resume = code.actions[index];
            resume.offset = index++;
            resume.branch = FVM_JIT_REGISTER_ROUTE;
            resume.register_pc = stage.call + 1;
            resume.target = labels[resume.register_pc];
        }
    }
}
