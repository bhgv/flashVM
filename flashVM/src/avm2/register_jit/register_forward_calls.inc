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


/* EN: Borrow each direct call's rooted receiver rather than treating an untyped
 * caller local as a Number. The pure postfix probe never changes the frame.
 * RU: Заимствовать получателя точного вызова из кадра. Проверка чистого
 * постфиксного выражения не изменяет локальные слоты. */
bool mark_forward_receivers(const Instruction *code, size_t first, size_t limit, unsigned char *receivers)
{
    for (size_t pc = first; pc < limit; ++pc)
    {
        if (code[pc].opcode == CallStatic)
        {
            size_t cursor = pc + 1;
            size_t calls = 0;
            if (!chain_expression(code, first, cursor, receivers, calls))
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Emit a complete forward passage with exact work on each taken path.
 * Admission, receiver bindings and the original ABC interval are checked
 * before local or return values become visible to the caller.
 * RU: Выпустить полный прямой проход с точным учётом команд выбранного пути.
 * Допуск, привязки и интервал ABC проверяются до публикации локальных и результата. */
bool emit_forward_calls(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code, FVM_JitCode &parent,
                        RegisterLoopGate &gate, fvm_detail::vector<size_t> &by_local, size_t first, size_t limit,
                        size_t &scan_left, size_t &actions, size_t &bytes)
{
    if (limit - first > scan_left)
    {
        return false;
    }
    scan_left -= limit - first;
    unsigned char receivers[FVM_JIT_POLL_MASK] = {};
    if (!mark_forward_receivers(code, first, limit, receivers))
    {
        return false;
    }
    RegisterLoop loop = RegisterLoop();
    loop.once = loop.binary64 = true;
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


/* EN: Find closed numeric windows with an internal conditional and at least
 * two calls. Bytecode labels and direct call entries accept ordinary exits.
 * RU: Найти замкнутые числовые участки с внутренним условием и несколькими
 * вызовами. Обычные выходы используют метки байткода и входы вызовов. */
void compile_forward_calls(const FVM_AVM2Movie &movie, const Method &method, const Instruction *code,
                           FVM_JitCode &parent, fvm_detail::vector<RegisterLoopGate> &gates,
                           fvm_detail::vector<size_t> &by_local, size_t &actions, size_t &bytes)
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
    size_t scan_left = FVM_JIT_MAX_ACTIONS;
    for (size_t first = 0; first + 1 < method.length && scan_left && actions && bytes;)
    {
        if (gates[first].exit)
        {
            first = gates[first].exit;
            continue;
        }
        const size_t last = std::min(method.length, first + FVM_JIT_POLL_MASK);
        size_t ends[FVM_JIT_POLL_MASK];
        size_t candidates = 0, calls = 0, target = first;
        bool branch = false;
        for (size_t pc = first; pc < last && scan_left && !gates[pc].exit; ++pc)
        {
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
            if (branch && calls >= 2 && pc + 1 >= target &&
                (opcode == SetLocal || opcode == Pop || opcode == CallPropVoid || (returning && pc + 1 == method.length)))
            {
                ends[candidates++] = pc + 1;
            }
        }
        while (candidates && !emit_forward_calls(movie, method, code, parent, gates[first], by_local,
                first, ends[--candidates], scan_left, actions, bytes))
        {
        }
        first = gates[first].exit ? gates[first].exit : first + 1;
    }
}
