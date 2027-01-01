/* Copyright (c) 2027 bhgv
 * EN: Select closed forward caller graphs with scalar calls and joined locals.
 * RU: Выбирать замкнутые прямые графы со скалярными вызовами и слияниями локальных.
 */

#include "register_call_expression.inc"


/* EN: Recognize possible scalar graph instructions before verifying bindings and types.
 * RU: Распознать возможные команды скалярного графа до проверки привязок и типов. */
bool forward_call_operand(Opcode opcode)
{
    switch (opcode)
    {
    case Nop: case Label: case GetLocal: case SetLocal: case Pop: case Dup: case Swap:
    case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
    case Coerce: case CoerceAny: case Add: case Subtract: case Multiply: case Divide:
    case AddInt: case SubtractInt: case MultiplyInt: case Negate: case NegateInt:
    case BitAnd: case BitOr: case BitXor: case BitNot: case ShiftLeft: case ShiftRight: case ShiftUnsigned:
    case Increment: case Decrement: case IncrementInt: case DecrementInt:
    case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
    case LessThan: case LessEqual: case GreaterThan: case GreaterEqual: case Equals: case StrictEquals:
    case CallStatic: case CallProperty: case CallPropVoid: case ReturnValue: case ReturnVoid:
        return true;
    default:
        return is_relative_branch(opcode);
    }
}


/* EN: Mark rooted receiver loads separately from numeric inputs. Each postfix
 * probe stays within its ABC poll interval.
 * RU: Заимствовать получателя точного вызова из кадра. Проверка чистого
 * постфиксного выражения использует обычный интервал опроса ABC. */
bool mark_forward_receivers(const Instruction *code, size_t first, size_t limit, unsigned char *receivers)
{
    for (size_t pc = first; pc < limit; ++pc)
    {
        if (code[pc].opcode == CallStatic)
        {
            size_t cursor = pc + 1;
            size_t calls = 0;
            const size_t floor = cursor - first > FVM_JIT_POLL_MASK ? cursor - FVM_JIT_POLL_MASK : first;
            if (!chain_expression(code, floor, cursor, receivers + (floor - first), calls))
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Lower a forward graph and account for work on each taken path. Short
 * graphs use one ABC poll interval. Long graphs publish at native checkpoints.
 * RU: Перевести прямой граф с точным учётом работы выбранного пути. Короткий
 * граф использует интервал ABC. Длинный публикует кадр на машинных точках. */
bool emit_forward_calls(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code, FVM_JitCode &parent,
                        RegisterLoopGate &gate, fvm_detail::vector<size_t> &by_local, size_t first, size_t limit,
                        size_t &scan_left, size_t &actions, size_t &bytes)
{
    const size_t length = limit - first;
    if (length > scan_left)
    {
        return false;
    }
    scan_left -= length;
    unsigned char local[FVM_JIT_POLL_MASK] = {};
    fvm_detail::vector<unsigned char> expanded(length > FVM_JIT_POLL_MASK ? length : 0);
    const bool sliced = !expanded.empty();
    unsigned char *receivers = sliced ? expanded.begin() : local;
    if (!mark_forward_receivers(code, first, limit, receivers))
    {
        return false;
    }
    RegisterLoop loop = RegisterLoop();
    loop.once = loop.binary64 = true;
    loop.sliced = sliced;
    loop.returns = code[limit - 1].opcode == ReturnValue || code[limit - 1].opcode == ReturnVoid;
    RegisterLowering state(movie, method, loop, by_local, scan_left);
    state.forward_receivers = receivers;
    state.forward_first = first;
    if (lower_register_flow(state, code, first, limit, true, true) && loop.calls.size() >= 2 &&
        loop.maximum_work.fixed <= FVM_AVM2_REGISTER_POLL_WORK && !loop.maximum_work.expression &&
        stable_register_inputs(state))
    {
        emit_register_region(state, parent, gate, first, limit, actions, bytes);
    }
    reset_register_locals(loop, by_local);
    return gate.exit != 0;
}


/* EN: A closed long window can start with a scalar or receiver load, or a
 * stack-neutral numeric update. A call at entry would require an operand
 * stack supplied by an earlier instruction and cannot seed this graph.
 * RU: Длинный замкнутый участок может начинаться загрузкой числа либо
 * получателя или числовым обновлением без стека. Вход на вызове требовал бы
 * операнды от предыдущей команды. */
bool forward_window_entry(Opcode opcode)
{
    switch (opcode)
    {
    case Nop: case Label: case GetLocal: case PushByte: case PushShort: case PushInt: case PushUInt: case PushDouble:
    case IncLocal: case DecLocal: case IncLocalInt: case DecLocalInt:
        return true;
    default:
        return false;
    }
}


/* EN: Select the longest window before a gate, back-edge destination or
 * unsupported operation. Separate scan budgets preserve short alternatives.
 * RU: Выбрать самый длинный участок до входа, цели обратного перехода или
 * неподдерживаемой команды. Раздельные бюджеты сохраняют короткие варианты. */
void select_forward_window(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                           FVM_JitCode &parent, fvm_detail::vector<RegisterLoopGate> &gates,
                           const fvm_detail::vector<unsigned char> &back_entries, fvm_detail::vector<size_t> &by_local,
                           size_t first, size_t width, size_t minimum,
                           size_t &scan_left, size_t &actions, size_t &bytes)
{
    const size_t last = std::min(method.length, first + width);
    fvm_detail::vector<size_t> ends;
    size_t calls = 0, target = first;
    bool branch = false;
    for (size_t pc = first; pc < last && scan_left && !gates[pc].exit; ++pc)
    {
        if (pc != first && back_entries[pc])
        {
            break;
        }
        --scan_left;
        const Instruction &ins = code[pc];
        const Opcode opcode = ins.opcode;
        if (!forward_call_operand(opcode))
        {
            break;
        }
        if (is_relative_branch(opcode))
        {
            if (ins.index <= pc || ins.index > last)
            {
                break;
            }
            target = std::max(target, ins.index);
            branch = branch || opcode != Jump;
        }
        calls += opcode == CallStatic || opcode == CallProperty || opcode == CallPropVoid;
        const bool returning = opcode == ReturnValue || opcode == ReturnVoid;
        if (branch && calls >= 2 && pc + 1 >= target && pc + 1 - first >= minimum &&
            (opcode == SetLocal || opcode == Pop || opcode == CallPropVoid || (returning && pc + 1 == method.length)))
        {
            ends.push_back(pc + 1);
        }
    }
    while (!ends.empty() && scan_left)
    {
        const size_t end = ends.back();
        ends.pop_back();
        if (emit_forward_calls(movie, method, code, parent, gates[first], by_local,
                first, end, scan_left, actions, bytes))
        {
            return;
        }
        if (minimum > FVM_JIT_POLL_MASK)
        {
            /* EN: A rejected long graph leaves its original short alternatives.
             * RU: При отказе длинного графа доступны исходные короткие варианты. */
            return;
        }
    }
}


/* EN: Find closed numeric windows with an internal conditional and at least
 * two calls. Bytecode labels and direct call entries accept ordinary exits.
 * RU: Найти замкнутые числовые участки с внутренним условием и несколькими
 * вызовами. Обычные выходы используют метки байткода и входы вызовов. */
void compile_forward_calls(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                           FVM_JitCode &parent, fvm_detail::vector<RegisterLoopGate> &gates,
                           const fvm_detail::vector<unsigned char> &back_entries, fvm_detail::vector<size_t> &by_local,
                           size_t &actions, size_t &bytes)
{
    size_t call_sites = 0;
    bool conditional = false;
    for (size_t pc = 0; pc < method.length && (call_sites < 2 || !conditional); ++pc)
    {
        const Opcode opcode = code[pc].opcode;
        call_sites += opcode == CallStatic || opcode == CallProperty || opcode == CallPropVoid;
        conditional = conditional || (is_relative_branch(opcode) && opcode != Jump && code[pc].index > pc);
    }
    if (call_sites < 2 || !conditional)
    {
        return;
    }
    size_t short_scan = FVM_JIT_MAX_ACTIONS, long_scan = FVM_JIT_MAX_ACTIONS;
    for (size_t first = 0; first + 1 < method.length && (short_scan || long_scan) && actions && bytes;)
    {
        if (gates[first].exit)
        {
            first = gates[first].exit;
            continue;
        }
        if (long_scan && method.length - first > FVM_JIT_POLL_MASK && forward_window_entry(code[first].opcode))
        {
            select_forward_window(movie, method, code, parent, gates, back_entries, by_local, first,
                FVM_AVM2_REGISTER_POLL_WORK, FVM_JIT_POLL_MASK + 1, long_scan, actions, bytes);
        }
        if (!gates[first].exit && short_scan)
        {
            select_forward_window(movie, method, code, parent, gates, back_entries, by_local, first,
                FVM_JIT_POLL_MASK, 1, short_scan, actions, bytes);
        }
        first = gates[first].exit ? gates[first].exit : first + 1;
    }
}
