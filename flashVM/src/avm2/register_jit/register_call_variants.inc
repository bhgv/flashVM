/* Copyright (c) 2027 bhgv
 * EN: Lower guarded call targets and join the selected inline paths.
 * RU: Переводить проверенные цели вызова и объединять выбранные встроенные пути.
 */

namespace
{

/* EN: An eligible wrapper has one possible guest call and preserves its
 * original scope receiver. Plain field stores do not enter a guest method.
 * RU: Допустимая обёртка имеет один возможный вызов и сохраняет исходного
 * получателя области. Обычная запись поля не входит в гостевой метод. */
bool single_wrapper_call(const Instruction *code, size_t first, size_t terminal)
{
    bool found = false;
    for (size_t pc = first; pc < terminal; ++pc)
    {
        const Instruction &ins = code[pc];
        if (ins.opcode == CallPropVoid || ins.opcode == CallProperty || ins.opcode == GetProperty)
        {
            if (found)
            {
                return false;
            }
            found = true;
        }
        else if (ins.opcode == CallStatic || (ins.opcode == SetLocal && !ins.index))
        {
            return false;
        }
    }
    return found;
}


/* EN: Inline one resolved target and charge its actual path. Routed straight
 * calls debit at their machine site instead of their containing block.
 * RU: Встроить разрешённый метод и списать исполненный путь. Условные прямые
 * вызовы списываются в точке машинного вызова вместо входа внешнего блока. */
bool lower_resolved_call(RegisterLowering &state, size_t target, size_t arguments,
                         bool discard, bool exact, bool routed)
{
    const size_t base = state.stack.size() - arguments - 1;
    const Method &callee = state.movie.methods[target];
    if (!callee.length || callee.length > state.scan_left || (exact && callee.length > FVM_AVM2_REGISTER_POLL_WORK))
    {
        return false;
    }
    for (const RegisterInlineFrame *frame = state.frame; frame; frame = frame->parent)
    {
        if (&frame->method == &callee || frame->depth + 1 >= FVM_AVM1_MAX_SCRIPT_DEPTH)
        {
            return false;
        }
    }
    if (&callee == &state.method)
    {
        return false;
    }
    state.scan_left -= callee.length;
    const Instruction *code = state.movie.instructions.begin() + callee.first;
    const Opcode terminal = code[callee.length - 1].opcode;
    bool branching = false;
    for (size_t i = 0; i + 1 < callee.length && !branching; ++i)
    {
        branching = is_relative_branch(code[i].opcode) || code[i].opcode == ReturnValue ||
            code[i].opcode == ReturnVoid;
    }
    if (!branching && terminal != ReturnValue && !(terminal == ReturnVoid && discard &&
        (callee.result == VoidType || callee.result == AnyType)))
    {
        return false;
    }
    const bool bounded = state.loop.bounded_calls;
    RegisterInlineFrame frame(callee, state.frame, bounded || branching || routed);
    frame.locals[0] = state.stack[base];
    for (size_t i = 0; i < arguments; ++i)
    {
        const Parameter &parameter = state.movie.parameters[callee.parameters + i];
        frame.locals[i + 1] = state.stack[base + 1 + i];
        if (!coerce_register_operand(state, frame.locals[i + 1], parameter.type, parameter.klass))
        {
            return false;
        }
    }
    state.stack.resize(base);
    fvm_detail::vector<RegisterOperand> outer;
    outer.swap(state.stack);
    frame.caller_operands = &outer;
    frame.discard_result = discard;
    state.frame = &frame;
    size_t start = 0;
    if (callee.length > 2 && code[0].opcode == GetLocal && !code[0].index && code[1].opcode == PushScope)
    {
        start = 2;
    }
    RegisterOperand result;
    bool accepted = true;
    const bool wrapper = (!frame.parent || frame.parent->call_pc != NoRegisterValue) && !bounded && start == 2 &&
        state.suspend_call != NoRegisterValue && callee.length <= FVM_AVM2_REGISTER_POLL_WORK &&
        single_wrapper_call(code, start, callee.length - 1);
    const size_t nested_before = state.loop.nested_exits.size();
    const size_t wrapper_debit = state.loop.instructions.size();
    if (wrapper && !branching)
    {
        frame.call_end = callee.length;
        register_inline_control(state.loop, RegisterInlineDebit, 0);
    }
    if (bounded && !branching)
    {
        register_inline_control(state.loop, RegisterInlineDebit, callee.length);
    }
    if (branching)
    {
        accepted = lower_inline_graph(state, code, start, outer, discard, wrapper, result);
    }
    else
    {
        for (size_t i = start; i + 1 < callee.length && accepted; ++i)
        {
            if (wrapper)
            {
                frame.call_pc = i;
            }
            accepted = lower_register_operation(state, code[i]);
        }
        accepted = accepted && (terminal == ReturnVoid ? state.stack.empty() : state.stack.size() == 1);
        if (accepted && terminal == ReturnValue)
        {
            result = state.stack.back();
            accepted = (discard && callee.result == VoidType) ||
                coerce_register_operand(state, result, callee.result, callee.result_class);
        }
    }
    state.frame = frame.parent;
    outer.swap(state.stack);
    if (accepted)
    {
        if (wrapper && !branching && state.loop.nested_exits.size() != nested_before)
        {
            state.loop.instructions[wrapper_debit].home = callee.length;
            const RegisterWork work = {callee.length, 0};
            if (!combine_register_work(state.loop, WorkAdd, state.loop.routed_work, work))
            {
                return false;
            }
        }
        else if (!branching && !bounded)
        {
            if (frame.routed)
            {
                register_inline_control(state.loop, RegisterInlineDebit, callee.length);
                const RegisterWork work = {callee.length, 0};
                if (!combine_register_work(state.loop, WorkAdd, state.loop.routed_work, work))
                {
                    return false;
                }
            }
            else
            {
                state.loop.inline_work += callee.length;
            }
        }
        state.loop.inline_bytes = std::max(state.loop.inline_bytes, frame.bytes);
        state.loop.inline_depth = std::max(state.loop.inline_depth, frame.depth);
        if (!discard)
        {
            state.stack.push_back(result);
        }
    }
    return accepted;
}


/* EN: Bind the ABC name independently for each declared receiver class.
 * RU: Разрешать имя ABC отдельно для каждого объявленного класса получателя. */
bool resolve_virtual_call(const RegisterLowering &state, const Instruction &ins, size_t root,
                          size_t arguments, bool discard, RegisterCall &call)
{
    const size_t klass = register_member_class(state, root);
    if (klass == FVM_AVM2_NO_CLASS || state.movie.classes[klass].base != NativeObject)
    {
        return false;
    }
    const size_t lexical = state.frame ? state.frame->method.lexical_class : state.method.lexical_class;
    const ClassMember *const member = register_public_member(state.movie, klass, lexical, ins.index, false);
    const bool getter = ins.opcode == GetProperty;
    if (!member || member->binding != (getter ? GetterBinding : MethodBinding) ||
        !leaf(state.movie.methods[member->target], state.method, arguments, discard))
    {
        return false;
    }
    const RegisterCall resolved = {root, klass, member->target, ins.index, lexical, getter};
    call = resolved;
    return true;
}


/* EN: Avoid revalidating the same virtual target at each site of the same region.
 * RU: Не повторять проверку той же виртуальной цели для нескольких обращений участка. */
void record_call(RegisterLowering &state, const RegisterCall &call)
{
    if (state.used_calls.find(call) == state.used_calls.end())
    {
        state.used_calls[call] = true;
        state.loop.calls.push_back(call);
    }
}


/* EN: Select one guarded inline target using a proved root ordinal. Reserve
 * the most expensive arm and join the scalar or rooted result after the chosen call.
 * RU: Выбрать встроенную цель по доказанному номеру корня. Резервировать
 * самую дорогую ветвь и объединить скалярный или удерживаемый результат. */
bool lower_call_variants(RegisterLowering &state, size_t arguments, bool discard,
                        const fvm_detail::vector<RegisterCall> &calls)
{
    RegisterLoop &loop = state.loop;
    const size_t base = state.stack.size() - arguments - 1;
    const size_t selector = state.stack[base].selector;
    const size_t done = loop.inline_labels++;
    size_t home = NoRegisterValue;
    RegisterOperand result;
    const RegisterWork prior = loop.routed_work;
    RegisterWork longest = RegisterWork();
    const fvm_detail::vector<RegisterOperand> inputs = state.stack;
    for (size_t i = 0; i < calls.size(); ++i)
    {
        const RegisterCall &call = calls[i];
        const bool last = i + 1 == calls.size();
        const size_t skip = last ? NoRegisterValue : loop.inline_labels++;
        if (!last)
        {
            register_inline_receiver_guard(loop, selector, call.receiver, skip);
        }
        loop.routed_work = RegisterWork();
        state.stack = inputs;
        state.stack[base].receiver = call.receiver;
        state.stack[base].selector = NoRegisterValue;
        if (!lower_resolved_call(state, call.callee, arguments, discard, false, true) ||
            (!discard && !join_register_result(state, state.stack.back(), home, result)) ||
            !combine_register_work(loop, WorkMaximum, longest, loop.routed_work))
        {
            return false;
        }
        if (!last)
        {
            register_inline_control(loop, RegisterInlineJump, done);
            register_inline_control(loop, RegisterInlineLabel, skip);
        }
    }
    register_inline_control(loop, RegisterInlineLabel, done);
    state.stack.resize(base);
    if (!discard)
    {
        read_register_result(state, home, result);
        state.stack.push_back(result);
    }
    loop.routed_work = prior;
    return combine_register_work(loop, WorkAdd, loop.routed_work, longest);
}


}


/* EN/RU: See register_lowering.hpp. / См. register_lowering.hpp. */
bool lower_register_call(RegisterLowering &state, const Instruction &ins)
{
    const bool discard = ins.opcode == CallPropVoid;
    const size_t arguments = ins.opcode == GetProperty ? 0 : ins.arguments;
    if (arguments >= state.stack.size())
    {
        return false;
    }
    const RegisterOperand receiver = state.stack[state.stack.size() - arguments - 1];
    if (ins.opcode == CallStatic)
    {
        /* EN: A pure nested call can reuse the checked receiver of its caller.
         * RU: Чистый вложенный вызов может использовать проверенный this вызывающего. */
        const Method &callee = state.movie.methods[ins.index];
        if ((!state.loop.bounded_calls && !state.forward_receivers) || receiver.receiver == NoRegisterValue ||
            receiver.selector != NoRegisterValue || (state.frame && receiver.receiver != state.frame->locals[0].receiver) ||
            callee.klass != FVM_AVM2_NO_CLASS || callee.entry != state.method.entry ||
            callee.outer || callee.outer_required || callee.handler_count || callee.rest || callee.arguments_object ||
            callee.sets_dxns || arguments != callee.parameter_count || (!numeric(callee.result) && callee.result != AnyType) ||
            !lower_resolved_call(state, ins.index, arguments, discard, true, false))
        {
            return false;
        }
        if (state.loop.result_count || state.forward_receivers)
        {
            const RegisterCall call = {receiver.receiver, FVM_AVM2_NO_CLASS, ins.index, ins.index, FVM_AVM2_NO_CLASS, false};
            record_call(state, call);
        }
        return true;
    }
    RegisterCall first;
    const fvm_detail::vector<size_t> *const roots = selected_roots(state, receiver);
    if (!resolve_virtual_call(state, ins, roots ? (*roots)[0] : receiver.receiver, arguments, discard, first))
    {
        return false;
    }
    if (!roots)
    {
        if (!lower_resolved_call(state, first.callee, arguments, discard, false, false))
        {
            return false;
        }
        record_call(state, first);
        return true;
    }
    if (roots->size() > state.scan_left)
    {
        return false;
    }
    state.scan_left -= roots->size();
    fvm_detail::vector<RegisterCall> calls(1);
    calls[0] = first;
    bool common = true;
    for (size_t i = 1; i < roots->size(); ++i)
    {
        RegisterCall call;
        if (!resolve_virtual_call(state, ins, (*roots)[i], arguments, discard, call))
        {
            return false;
        }
        common = common && call.callee == first.callee;
        calls.push_back(call);
    }
    const bool lowered = common ? lower_resolved_call(state, first.callee, arguments, discard, false, false) :
        lower_call_variants(state, arguments, discard, calls);
    if (!lowered)
    {
        return false;
    }
    for (size_t i = 0; i < calls.size(); ++i)
    {
        record_call(state, calls[i]);
    }
    return true;
}
