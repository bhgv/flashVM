/* Copyright (c) 2027 bhgv
 * [GC:] EN: Link rooted local calls to consumers and numeric Graphics leaves.
 * RU: Связать вызовы из удерживаемых слотов с потребителями и числовыми вызовами Graphics.
 */


/* EN: Distinguish borrowed local slots from immutable ABC literals.
 * RU: Допускать удерживаемые локальные слоты и неизменяемые литералы ABC. */
static bool invoke_load(Opcode op)
{
    return op == GetLocal || number_literal(op) || op == PushString || op == PushUndefined ||
        op == PushTrue || op == PushFalse || op == PushNull || op == PushNaN;
}


/* EN: Validate the loads in [start, end). Report whether their values can be
 * borrowed as a single span. Scattered actuals fit the existing scratch area.
 * RU: Проверить загрузки в [start, end). Указать возможность заимствования
 * общего диапазона. Разрозненные аргументы должны помещаться во временный буфер. */
static bool invoke_actuals(const Instruction *code, size_t start, size_t end, bool &span)
{
    span = true;
    for (size_t i = start; i < end; ++i)
    {
        if (!invoke_load(code[i].opcode))
        {
            return false;
        }
        span = span && code[i].opcode == GetLocal && code[i].index == code[start].index + (i - start);
    }
    return span || end - start <= FVM_INVOKE_SCRATCH;
}


/* EN: Discover all actuals before the call at pc. Contiguous locals require
 * no scratch. Larger scattered lists retain their ordinary handlers.
 * RU: Найти аргументы перед вызовом в pc. Соседние слоты не требуют копии.
 * Для длинных разрозненных списков оставить обычные обработчики. */
static bool invoke_sources(const Instruction *code, size_t pc, size_t floor, size_t &first, bool &span)
{
    const Instruction &op = code[pc];
    const bool late = op.opcode == CallPublicLate || op.opcode == CallPublicLateVoid || op.opcode == GetPublicLate;
    const size_t count = op.opcode == GetProperty || op.opcode == GetPublicLate ? 0 : op.arguments;
    if (count + 1 + late > pc - floor || count + 2 + late > FVM_JIT_POLL_MASK)
    {
        return false;
    }
    const size_t start = pc - count;
    first = start - 1 - late;
    if (code[first].opcode != GetLocal || (late && !invoke_load(code[first + 1].opcode)))
    {
        return false;
    }
    return invoke_actuals(code, start, pc, span);
}


#include "register_invoke_scalar.inc"
#include "register_call_expression.inc"
#include "register_invoke_chain.inc"


/* EN: Enter with the returned Number in XMM0. Evaluate its expression and
 * the remaining arguments in order. Never call back during speculative work.
 * RU: Принять возвращённый Number в XMM0. По порядку вычислить выражение
 * с ним и остальные аргументы. До завершения проверок не вызывать скрипт. */
static bool emit_invoke_draw(const FVM_AVM2Movie &movie, const Method &method, register_x64::Bytes &bytes,
                             const Instruction *code, RegisterInvokeDraw &plan, const size_t *ends, size_t arg,
                             size_t &scan_left, RegisterInvokeNumeric &numeric, fvm_detail::vector<RegisterHome> &homes)
{
    using namespace register_x64;
    const unsigned char entry[] = {FVM_JIT_ENDBR_0, FVM_JIT_ENDBR_1, FVM_JIT_ENDBR_2, FVM_JIT_ENDBR_3};
    const unsigned char store[] = {0xf2, 0x0f, 0x11, 0x46}; /* movsd [rsi+disp8],xmm0 */
    const unsigned char done[] = {0xb8, 1, 0, 0, 0, FVM_JIT_RET}; /* mov eax,1, ret */
    append(bytes, entry);
    if (!plan.receiver)
    {
        plan.scalar = try_inline_result(movie, code, plan.producer, bytes);
        if (!plan.scalar && code[plan.producer].opcode == CallStatic)
        {
            bytes.resize(plan.entry);
            plan.scalar = try_bounded_call(movie, method, code, plan.producer, bytes, scan_left, numeric, homes);
            plan.entry = static_cast<unsigned int>(bytes.size());
            append(bytes, entry);
        }
    }
    RegisterDrawLeaf values = {};
    values.pen = plan.pen;
    DrawRegisters regs = {};
    size_t cursor = plan.producer + 1;
    unsigned int live = plan.receiver ? 0 : 1;
    for (; arg < code[plan.call].arguments; ++arg)
    {
        if (!draw_expression(bytes, code, cursor, ends[arg], regs, values, false, false, live))
        {
            return false;
        }
        append(bytes, store);
        bytes.push_back(static_cast<unsigned char>(arg * sizeof(double)));
        live = 0;
    }
    append(bytes, done);
    return cursor == plan.call;
}


/* EN: Link a computed receiver or an argument of a public Graphics call.
 * The alternate continuation begins immediately after the effectful producer.
 * RU: Связать вычисленного получателя либо аргумент открытого вызова Graphics.
 * Запасной выход начинается сразу за вызовом с побочными эффектами. */
static bool plan_invoke_draw(const FVM_AVM2Movie &movie, const Method &method, FVM_JitCode &parent,
                             FVM_JitCode *&group, register_x64::Bytes &bytes, const Instruction *code,
                             size_t pc, size_t end, size_t floor, bool span, RegisterDirectSite &site, size_t &scan_left)
{
    size_t call = pc + 1;
    while (call < end && call - pc < FVM_JIT_POLL_MASK)
    {
        const Opcode op = code[call].opcode;
        if (op == CallProperty || op == CallPropVoid)
        {
            break;
        }
        if (op != GetLocal && !number_literal(op) && op != Add && op != Subtract && op != Multiply &&
            op != Divide && op != Negate && !(op == Coerce && code[call].index == NumberType))
        {
            return false;
        }
        ++call;
    }
    if (call >= end || (code[call].opcode != CallProperty && code[call].opcode != CallPropVoid))
    {
        return false;
    }
    const Instruction &ins = code[call];
    const Property &binding = movie.properties[ins.index];
    const fvm_pen::Operation pen = graphics_operation(binding.member, ins.arguments, movie.swf_version);
    const bool consume = ins.opcode == CallProperty;
    if (pen == fvm_pen::None || !register_public_binding(movie, binding) || ins.arguments > FVM_GRAPHICS_NUMERIC_SLOTS ||
        (consume && (call + 1 >= end || (code[call + 1].opcode != SetLocal && code[call + 1].opcode != Pop))))
    {
        return false;
    }
    size_t ends[FVM_GRAPHICS_NUMERIC_SLOTS];
    size_t cursor = call, arg = ins.arguments;
    while (arg && cursor > pc)
    {
        ends[--arg] = cursor;
        if (!draw_operand_start(code, call, pen, cursor, pc))
        {
            return false;
        }
    }
    const bool receiver = cursor == pc + 1;
    if (!receiver && cursor != pc)
    {
        return false;
    }
    size_t first = site.first;
    if (!receiver)
    {
        if (first - floor < arg + 1)
        {
            return false;
        }
        first -= arg + 1;
        if (code[first].opcode != GetLocal)
        {
            return false;
        }
        for (size_t i = first + 1; i < site.first; ++i)
        {
            if (!draw_source(code[i], pen))
            {
                return false;
            }
        }
    }
    const size_t exit = call + 1 + consume;
    if (exit - first > FVM_JIT_POLL_MASK)
    {
        return false;
    }
    const size_t start = bytes.size();
    RegisterInvokeDraw plan = {static_cast<unsigned int>(first), static_cast<unsigned int>(pc),
        static_cast<unsigned int>(call), static_cast<unsigned int>(start),
        static_cast<unsigned int>(pen), receiver, span, false, 0, false};
    RegisterInvokeNumeric numeric = {};
    fvm_detail::vector<RegisterHome> homes;
    if (!emit_invoke_draw(movie, method, bytes, code, plan, ends, arg, scan_left, numeric, homes) ||
        bytes.size() > FVM_JIT_MAX_CODE_BYTES)
    {
        bytes.resize(start);
        return false;
    }
    site.first = first;
    site.exit = exit;
    site.branch = plan.scalar ? 0 : pc + 1;
    record_invoke(parent, group, plan, site, numeric, homes);
    return true;
}


/* EN: Fill gaps without displacing typed calls, loop successors or labels.
 * An ordinary entry remains available for jumps into every optimized span.
 * RU: Заполнить промежутки без вытеснения типизированных вызовов, продолжений
 * циклов и меток. Сохранить вход в каждую исходную инструкцию участка. */
static void fill_invoke_gaps(const FVM_AVM2Movie &movie, const Method &method, FVM_JitCode &parent,
                             FVM_JitCode *&group, register_x64::Bytes &bytes, const Instruction *code,
                             fvm_detail::vector<RegisterDirectSite> &sites, size_t &actions)
{
    fvm_detail::vector<RegisterDirectSite> result;
    size_t floor = 1;
    const size_t length = method.length;
    size_t scan_left = FVM_JIT_MAX_ACTIONS;
    for (size_t i = 0; i <= sites.size(); ++i)
    {
        const size_t end = i < sites.size() ? sites[i].first : length;
        for (size_t pc = floor + 1; pc < end && actions < FVM_JIT_MAX_ACTIONS; ++pc)
        {
            const Opcode op = code[pc].opcode;
            const bool read = op == GetProperty || op == GetPublicLate;
            const bool discard = op == CallPropVoid || op == CallPublicLateVoid || op == CallSuperVoid;
            if (!read && !discard && op != CallStatic && op != CallProperty && op != CallPublicLate &&
                op != CallSuper && op != CallPropLex)
            {
                continue;
            }
            size_t first = 0;
            bool span = false;
            if (!invoke_sources(code, pc, floor, first, span))
            {
                continue;
            }
            RegisterDirectSite site(first, pc, pc + 1, 0,
                FVM_INVOKE_LOCAL | (span ? FVM_INVOKE_SPAN : 0U), fvm_pen::None);
            if (!discard)
            {
                if (pc + 1 >= end || actions + 2 > FVM_JIT_MAX_ACTIONS)
                {
                    continue;
                }
                const Instruction &sink = code[pc + 1];
                const size_t returned = end == length && op != GetPublicLate ? call_return_pc(code, pc + 1, length) : 0;
                if (register_typed_store(code, pc + 1, end))
                {
                    site.branch = pc + 1;
                    site.exit = pc + 3;
                    site.leaf |= FVM_INVOKE_TYPED;
                }
                else if (sink.opcode == SetLocal || sink.opcode == Pop || returned ||
                    ((sink.opcode == IfTrue || sink.opcode == IfFalse) && sink.index > pc + 1 && sink.index < length))
                {
                    site.branch = pc + 1;
                    site.exit = returned ? returned + 1 : pc + 2;
                    if (sink.opcode == IfTrue || sink.opcode == IfFalse)
                    {
                        site.leaf |= FVM_INVOKE_TEST | static_cast<unsigned int>(sink.index);
                    }
                    if (op == CallStatic && !returned)
                    {
                        plan_inline_result(movie, method, parent, group, bytes, code, site, scan_left);
                    }
                }
                else if (!plan_invoke_draw(movie, method, parent, group, bytes, code, pc, end, floor, span, site, scan_left))
                {
                    continue;
                }
            }
            if (site.exit == length && code[length - 1].opcode != ReturnValue)
            {
                continue;
            }
            if (site.routes() <= FVM_JIT_MAX_ACTIONS - actions)
            {
                actions += site.routes();
                result.push_back(site);
                floor = site.exit;
                pc = floor - 1;
            }
        }
        if (i < sites.size())
        {
            result.push_back(sites[i]);
            if (floor < sites[i].exit)
            {
                floor = sites[i].exit;
            }
        }
    }
    sites.swap(result);
}
