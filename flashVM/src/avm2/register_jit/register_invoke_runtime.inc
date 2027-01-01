/* Copyright (c) 2027 bhgv
 * [GC:] EN: Borrow arguments from published locals. Resume after an effectful
 * call without repeating it, including exits to the original operand stack.
 * RU: Заимствовать аргументы из опубликованных локальных слотов. Возобновлять
 * исполнение после вызова без повтора, включая выход на исходный стек.
 */


/* [GC:] EN: Decode the same immutable load as Activation::stack. References
 * are owned by the active frame or the current movie throughout the call.
 * RU: Прочитать неизменяемый операнд как в Activation::stack. Ссылки удерживает
 * текущий кадр либо фильм в течение всего вызова. */
static void invoke_operand(const Instruction &load, const FVM_Value *locals, FVM_Value &out)
{
    if (load.opcode == GetLocal)
    {
        out = locals[load.index];
    }
    else if (load.opcode == PushTrue || load.opcode == PushFalse)
    {
        fvm_value_boolean(&out, load.opcode == PushTrue);
    }
    else if (load.opcode == PushNull || load.opcode == PushNaN)
    {
        default_value(load.opcode == PushNull ? ObjectType : NumberType, out);
    }
    else
    {
        out = load.literal;
    }
}


/* EN: Charge an admitted interval ending at last, inclusive. Publish the
 * original PC before running code that may raise an exception.
 * RU: Учесть проверенный интервал до last включительно. Установить исходную
 * позицию перед выполнением кода, который может выдать исключение. */
static FVM_Result invoke_charge(Invocation &state, size_t last, FVM_ExecutionWorkScope &work)
{
    const size_t count = last + 1 - state.next;
    if (state.diagnostic)
    {
        state.diagnostic->locate(state.operations[last]);
    }
    state.next = last + 1;
    state.steps += count;
    return work.step(count);
}


/* EN: Test whether this property operation loads a result without arguments.
 * RU: Определить чтение свойства без аргументов вызова. */
static bool invoke_read(Opcode op)
{
    return op == GetProperty || op == GetPublicLate;
}


/* EN: Test whether the operation consumes a runtime key.
 * RU: Определить операцию с ключом времени исполнения. */
static bool invoke_late(Opcode op)
{
    return op == GetPublicLate || op == CallPublicLate || op == CallPublicLateVoid;
}


/* EN: Test whether the call discards its result.
 * RU: Определить вызов без передачи результата. */
static bool invoke_discards(Opcode op)
{
    return op == CallPropVoid || op == CallPublicLateVoid || op == CallSuperVoid;
}


/* [GC:] EN: Borrow count loads starting at first. Consecutive locals can be
 * passed by address. Otherwise copy into the caller's bounded scratch array.
 * RU: Заимствовать count загрузок от first. Соседние слоты передать по
 * адресу, иначе скопировать в ограниченный временный массив владельца. */
static const FVM_Value *invoke_arguments(const Instruction *first, const FVM_Value *locals, size_t count,
                                         bool span, FVM_Value *scratch)
{
    if (!count)
    {
        return 0;
    }
    if (span)
    {
        return locals + first->index;
    }
    for (size_t i = 0; i < count; ++i)
    {
        invoke_operand(first[i], locals, scratch[i]);
    }
    return scratch;
}


/* [GC:] EN: Consume the producer once. The receiver returned by user code
 * needs its own root through the native call. Numbers enter the leaf in XMM0.
 * A miss has no drawing effects and leaves state.next just after the producer.
 * RU: Использовать результат один раз. Удерживать возвращённого получателя
 * до конца нативного вызова. Число передать в XMM0. При отказе рисования нет,
 * state.next остаётся сразу за источником значения. */
static FVM_Result invoke_draw(Invocation &state, FVM_ExecutionWorkScope &work, const RegisterInvokeDraw &plan,
                              const FVM_Value *locals, const FVM_Value &value, RegisterDrawOutput &output)
{
    const Instruction *code = state.operations;
    const Instruction &call = code[plan.call];
    const bool consume = call.opcode == CallProperty;
    if (!direct_interval(state, plan.call - plan.producer + consume))
    {
        return FVM_OK;
    }
    const FVM_Value &receiver = plan.receiver ? value : locals[code[plan.first].index];
    double scalar = 0;
    if (receiver.type != FVM_VALUE_OBJECT || !receiver.object || receiver.metatable ||
        (!plan.receiver && !capture_number(value, scalar)))
    {
        return FVM_OK;
    }
    FVM_Object *clip = graphics_owner(state.context, receiver);
    if (!clip || clip->owner != state.context)
    {
        return FVM_OK;
    }
    typedef int (*Suffix)(const FVM_Value *, RegisterDrawOutput *, double);
    Suffix evaluate = 0;
    const FVM_JitCode &group = *state.code->blocks.back().code;
    const unsigned char *entry = static_cast<const unsigned char *>(group.memory) + plan.entry;
    std::memcpy(&evaluate, &entry, sizeof(evaluate));
    const fvm_pen::Operation pen = static_cast<fvm_pen::Operation>(plan.pen);
    double (&v)[FVM_GRAPHICS_NUMERIC_SLOTS] = output.arguments;
    if (!evaluate(locals, &output, scalar) || !prepare_graphics(*clip, pen, call.arguments, v))
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope root(plan.receiver ? state.context : 0, receiver.object);
    const FVM_Result started = begin_draw(state, plan.call, work);
    if (started != FVM_OK)
    {
        return started;
    }
    const FVM_Result status = numeric_graphics(*clip, pen, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
    return status == FVM_OK && consume ? finish_draw(state, FVM_PANE_VOID) : status;
}


#include "register_invoke_capture.inc"


/* EN: Evaluate a pure same-script method with its caller's original loads.
 * Failed guards leave all work and effects at the first instruction. The GC
 * and debugger must allow skipping the otherwise separate callee entry poll.
 * RU: Вычислить чистый метод текущего скрипта по входам вызывающего. При
 * отказе сохранить позицию и бюджет. Пропуск опроса на входе в метод должен
 * быть разрешён сборщиком и отладчиком. */
FVM_Result RegisterLoopFrame::scalar(Invocation &state, const RegisterInvokeDraw &plan,
                                     RegisterDrawOutput &output, const FVM_Value &receiver)
{
    Activation &activation = state.activation;
    FVM_Context *context = state.context;
    const FVM_AVM2Movie &movie = activation.script_.movie;
    const Instruction *code = state.operations;
    const Method &callee = movie.methods[code[plan.producer].index];
    const size_t last = plan.call ? plan.call : plan.producer + 1;
    const bool consume = plan.call && code[plan.call].opcode == CallProperty;
    const size_t count = last + 1 - plan.first;
    const size_t slots = callee.locals + callee.stack + callee.scopes;
    const size_t available = activation.available_;
    if (receiver.type == FVM_VALUE_NULL || receiver.type == FVM_VALUE_UNDEFINED || receiver.metatable ||
        callee.entry != activation.script_.index || activation.depth_ + 1 >= FVM_AVM1_MAX_SCRIPT_DEPTH ||
        movie.state_bytes > available || sizeof(Activation) > available - movie.state_bytes ||
        slots > (available - movie.state_bytes - sizeof(Activation)) / sizeof(FVM_Value) ||
        context->avm2_trace_level || fvm_sampler_active(*context) || !fvm_gc_background_slice_allowed(context) ||
        !direct_interval(state, count + consume))
    {
        return FVM_OK;
    }
    const FVM_Value *locals = activation.locals_.begin();
    FVM_Object *clip = 0;
    if (plan.call)
    {
        const FVM_Value &target = locals[code[plan.first].index];
        if (target.type != FVM_VALUE_OBJECT || !target.object || target.metatable ||
            !(clip = graphics_owner(context, target)) || clip->owner != context)
        {
            return FVM_OK;
        }
    }
    const FVM_JitCode &group = *state.code->blocks.back().code;
    const unsigned char *entry = static_cast<const unsigned char *>(group.memory) + plan.entry;
    double result = 0;
    unsigned long work = callee.length;
    const unsigned long caller_work = static_cast<unsigned long>(count + consume);
    const unsigned long remaining = register_work_left(*context) - caller_work;
    double (&v)[FVM_GRAPHICS_NUMERIC_SLOTS] = output.arguments;
    if (plan.numeric)
    {
        const unsigned long room = FVM_AVM2_REGISTER_POLL_WORK - caller_work;
        const RegisterInvokeResult checked = call_bounded_result(activation.script_, group, plan.numeric - 1, locals,
            available - movie.state_bytes, activation.depth_, std::min(room, remaining));
        if (!checked.work)
        {
            return FVM_OK;
        }
        work = checked.work;
        result = checked.value;
    }
    else if (work > remaining)
    {
        return FVM_OK;
    }
    if (clip || !plan.numeric)
    {
        typedef int (*Calculate)(const FVM_Value *, RegisterDrawOutput *, double);
        Calculate evaluate;
        std::memcpy(&evaluate, &entry, sizeof(evaluate));
        if (!evaluate(locals, &output, result))
        {
            return FVM_OK;
        }
    }
    else
    {
        v[0] = result;
    }
    const fvm_pen::Operation pen = static_cast<fvm_pen::Operation>(plan.pen);
    if (clip && !prepare_graphics(*clip, pen, code[last].arguments, v))
    {
        return FVM_OK;
    }
    return commit_scalar(state, plan, output, clip, work);
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::commit_scalar(Invocation &state, const RegisterInvokeDraw &plan,
                                            RegisterDrawOutput &output, FVM_Object *clip, unsigned long work,
                                            const RegisterInvokeStores *stores)
{
    const Instruction *code = state.operations;
    const size_t last = plan.call ? plan.call : plan.producer + 1;
    const size_t count = last + 1 - plan.first;
    const bool consume = plan.call && code[plan.call].opcode == CallProperty;
    Activation &activation = state.activation;
    FVM_Context *context = state.context;
    const fvm_pen::Operation pen = static_cast<fvm_pen::Operation>(plan.pen);
    const double (&v)[FVM_GRAPHICS_NUMERIC_SLOTS] = output.arguments;
    if (state.diagnostic)
    {
        state.diagnostic->locate(code[last]);
    }
    state.next = last + 1;
    state.steps += count;
    const FVM_Result charged = activation.script_.work.step(count + work);
    if (charged != FVM_OK)
    {
        return charged;
    }
    context->gc_background.frame = 0;
    ++context->execution_mode.stats.native_entries;
    ++context->execution_mode.abc_register_regions;
    for (size_t i = 0; stores && i < stores->count; ++i)
    {
        FVM_Value value;
        fvm_value_number(&value, stores->items[i].value);
        activation.store_local(stores->items[i].local, value);
    }
    if (clip)
    {
        const FVM_Result status = numeric_graphics(*clip, pen, v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
        return status == FVM_OK && consume ? finish_draw(state, FVM_PANE_VOID) : status;
    }
    const Instruction &sink = code[last];
    if (sink.opcode == SetLocal)
    {
        FVM_Value value;
        fvm_value_number(&value, v[0]);
        activation.store_local(sink.index, value);
    }
    else if (sink.opcode != Pop)
    {
        const bool truth = v[0] != 0 && v[0] == v[0];
        state.condition = plan.chain ? truth : truth == (sink.opcode == IfTrue);
        if (state.condition)
        {
            state.next = sink.index;
        }
    }
    return FVM_OK;
}



/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::chain(Invocation &state, const RegisterInvokeDraw &plan)
{
    state.next = plan.first;
    Activation &activation = state.activation;
    FVM_Context *context = state.context;
    Script &script = activation.script_;
    const Instruction *code = state.operations;
    const size_t last = plan.call ? plan.call : plan.producer + 1;
    const bool consume = plan.call && code[plan.call].opcode == CallProperty;
    const unsigned long count = static_cast<unsigned long>(last + 1 - plan.first + consume);
    if (!direct_interval(state, count) || script.index != activation.method_.entry ||
        script.movie.state_bytes > activation.available_ || context->avm2_trace_level ||
        fvm_sampler_active(*context) || !fvm_gc_background_slice_allowed(context))
    {
        return FVM_OK;
    }
    const FVM_Value *locals = activation.locals_.begin();
    FVM_Object *clip = 0;
    if (plan.call)
    {
        const FVM_Value &target = locals[code[plan.entry].index];
        if (target.type != FVM_VALUE_OBJECT || !target.object || target.metatable ||
            !(clip = graphics_owner(context, target)) || clip->owner != context)
        {
            return FVM_OK;
        }
    }
    const FVM_JitCode &group = *state.code->blocks.back().code;
    const unsigned long budget = std::min(FVM_AVM2_REGISTER_POLL_WORK, register_work_left(*context)) - count;
    RegisterDrawOutput output = {};
    RegisterInvokeStores stores;
    stores.count = 0;
    RegisterInvokeStores *const writes = plan.first != plan.entry ? &stores : 0;
    const RegisterInvokeResult checked = call_bounded_result(script, group, plan.numeric - 1, locals,
        activation.available_ - script.movie.state_bytes, activation.depth_, budget, &output, writes);
    const fvm_pen::Operation pen = static_cast<fvm_pen::Operation>(plan.pen);
    if (!checked.work || (clip && !prepare_graphics(*clip, pen, code[last].arguments, output.arguments)))
    {
        return FVM_OK;
    }
    return commit_scalar(state, plan, output, clip, checked.work, writes);
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::invoke_at(Invocation &state, size_t pc, const FVM_Value &receiver,
                                         const FVM_Value &key, const FVM_Value *args, FVM_Value &result)
{
    Activation &activation = state.activation;
    const Instruction &op = state.operations[pc];
    const FVM_Result charged = invoke_charge(state, pc, activation.script_.work);
    if (charged != FVM_OK)
    {
        return charged;
    }
    state.context->gc_background.frame = 0;
    fvm_value_undefined(&result);
    switch (op.opcode)
    {
    case GetProperty:
        return activation.read_property(receiver, activation.script_.movie.properties[op.index], result);
    case GetPublicLate:
        return activation.public_property(op, receiver, key, 0, result);
    case CallPublicLate: case CallPublicLateVoid:
        return activation.call_late_property(receiver, key, op.arguments, args, result);
    case CallStatic:
        return activation.call_script(op.index, receiver, op.arguments, args, result, true);
    default:
        return activation.call_property(op, receiver, args, result);
    }
}


/* EN/RU: See RegisterLoopFrame. / См. RegisterLoopFrame. */
FVM_Result RegisterLoopFrame::invoke(Invocation &state, unsigned int plan)
{
    const bool draw = (plan & FVM_INVOKE_PLAN) != 0;
    RegisterInvokeDraw suffix;
    if (draw)
    {
        const FVM_JitCode &group = *state.code->blocks.back().code;
        const size_t offset = plan & ~(FVM_INVOKE_LOCAL | FVM_INVOKE_PLAN);
        std::memcpy(&suffix, group.source.begin() + offset, sizeof(suffix));
        if (suffix.chain)
        {
            return chain(state, suffix);
        }
    }
    const size_t pc = draw ? suffix.producer : plan % FVM_READ_PCS;
    const Instruction *code = state.operations;
    const Instruction &op = code[pc];
    const bool late = invoke_late(op.opcode);
    const size_t count = invoke_read(op.opcode) ? 0 : op.arguments;
    const size_t start = pc - count;
    const size_t source = start - 1 - late;
    const size_t prefix = !draw && (plan & FVM_INVOKE_PREFIX) ? (plan / FVM_READ_PCS) & FVM_JIT_POLL_MASK : 0;
    const size_t first = draw ? suffix.first : source - prefix;
    state.next = first;
    if (!direct_interval(state, pc + 1 - first))
    {
        return FVM_OK;
    }
    if (prefix)
    {
        const FVM_Result moved = moves(state, first, prefix);
        if (moved != FVM_OK || state.next != source)
        {
            return moved;
        }
        ++state.context->execution_mode.stats.native_entries;
        ++state.context->execution_mode.abc_register_regions;
    }
    Activation &activation = state.activation;
    const FVM_Value *locals = activation.locals_.begin();
    RegisterDrawOutput output;
    if (draw)
    {
        std::memset(output.arguments, 0, sizeof(output.arguments));
        for (size_t i = first + 1; i < source; ++i)
        {
            const Instruction &load = code[i];
            if (!capture_number(load.opcode == GetLocal ? locals[load.index] : load.literal,
                                output.arguments[i - first - 1]))
            {
                return FVM_OK;
            }
        }
    }
    const FVM_Value &target = locals[code[source].index];
    if (draw && suffix.scalar)
    {
        return scalar(state, suffix, output, target);
    }
    FVM_Value scratch[FVM_INVOKE_SCRATCH], key, value;
    if (late)
    {
        invoke_operand(code[source + 1], locals, key);
    }
    const FVM_Value *args = invoke_arguments(code + start, locals, count,
        draw ? suffix.span : (plan & FVM_INVOKE_SPAN) != 0, scratch);
    FVM_ExecutionWorkScope &work = activation.script_.work;
    FVM_Result status = invoke_at(state, pc, target, key, args, value);
    if (status != FVM_OK || invoke_discards(op.opcode))
    {
        return status;
    }
    if (draw)
    {
        status = invoke_draw(state, work, suffix, locals, value, output);
        if (status != FVM_OK || state.next != pc + 1)
        {
            return status;
        }
        /* EN: Restore the earlier receiver and arguments, then the returned
         * value. All later operations execute from the original next PC.
         * RU: Восстановить получателя, ранние аргументы и результат. Следующие
         * операции выполнятся с исходной позиции за вызовом. */
        for (size_t i = first; i < source; ++i)
        {
            invoke_operand(code[i], locals, key);
            activation.stack_.push_back(key);
        }
    }
    else if (direct_interval(state, 1))
    {
        const Instruction &sink = code[pc + 1];
        const bool test = (plan & FVM_INVOKE_TEST) != 0;
        FVM_Value decision;
        if (test)
        {
            decision = value;
        }
        if (!test || (!decision.metatable && (decision.type == FVM_VALUE_BOOLEAN ||
            coerce(state.context, decision, BooleanType) == FVM_OK)))
        {
            status = invoke_charge(state, pc + 1, work);
            if (status == FVM_OK && test)
            {
                state.condition = (decision.boolean != 0) == (sink.opcode == IfTrue);
                if (state.condition)
                {
                    state.next = sink.index;
                }
            }
            else if (status == FVM_OK && sink.opcode == SetLocal)
            {
                activation.store_local(sink.index, value);
            }
            return status;
        }
    }
    activation.stack_.push_back(value);
    return FVM_OK;
}


/* EN/RU: See register_direct.hpp. / См. register_direct.hpp. */
FVM_Result enter_register_invoke(FVM_JitInvocation *frame, unsigned int plan)
{
    return RegisterLoopFrame::invoke(*static_cast<Invocation *>(frame), plan);
}
